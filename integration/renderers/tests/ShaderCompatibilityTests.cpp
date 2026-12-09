#include <cstring>
#include <dxgi1_4.h>
#include <fstream>
#include <iostream>
#include <meldra/renderers/Dx11.h>
#include <meldra/renderers/Dx12.h>
#include <stdexcept>
#include <vector>
#include <wrl/client.h>
using namespace meldra::renderers;
using Microsoft::WRL::ComPtr;
namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
template <class Function> void Rejected(Function function, const char *message)
{
    try
    {
        function();
    }
    catch (const std::invalid_argument &error)
    {
        Require(std::string(error.what()).find(message) != std::string::npos, error.what());
        return;
    }
    throw std::runtime_error("Incompatible shader/device was accepted");
}
std::vector<std::byte> Load(const std::string &name)
{
    std::ifstream file(std::string(MELDRA_SHADER_FIXTURE_DIR) + "/" + name + ".cso", std::ios::binary);
    Require(bool(file), "Compiled shader fixture is missing");
    std::vector<char> data((std::istreambuf_iterator<char>(file)), {});
    std::vector<std::byte> result(data.size());
    std::memcpy(result.data(), data.data(), data.size());
    return result;
}
std::uint32_t Word(const std::vector<std::byte> &data, std::size_t offset)
{
    std::uint32_t value;
    Require(offset <= data.size() && data.size() - offset >= 4, "Invalid DXBC mutation fixture");
    std::memcpy(&value, data.data() + offset, 4);
    return value;
}
void SetWord(std::vector<std::byte> &data, std::size_t offset, std::uint32_t value)
{
    Require(offset <= data.size() && data.size() - offset >= 4, "Invalid DXBC mutation offset");
    std::memcpy(data.data() + offset, &value, 4);
}
void MalformedContainers(ID3D11Device *device, ID3D11DeviceContext *commands,
                         const std::vector<std::byte> &vertex, const std::vector<std::byte> &pixel)
{
    auto reject = [&](const std::vector<std::byte> &bad) {
        Rejected([&] { Dx11 renderer({device, commands, {1, bad, pixel}}); }, "shader");
    };
    auto bad = vertex;
    bad.pop_back();
    reject(bad);
    bad = vertex;
    SetWord(bad, 32, 0xfffffffcu);
    reject(bad);
    bad = vertex;
    SetWord(bad, 36, Word(bad, 32)); // Duplicate chunk
    reject(bad);
    bad = vertex;
    SetWord(bad, Word(bad, 32) + 4, static_cast<std::uint32_t>(bad.size())); // Overlapping/out-of-range chunk
    reject(bad);
    for (std::size_t i = 0; i < Word(vertex, 28); ++i)
    {
        const auto offset = Word(vertex, 32 + i * 4), tag = Word(vertex, offset);
        if (tag == 0x46454452u) // RDEF: stripped reflection or invalid nested type offset
        {
            bad = vertex;
            SetWord(bad, offset, 0x56495250u); // PRIV cannot substitute for reflection
            reject(bad);
            bad = vertex;
            const auto variables = Word(bad, offset + 8 + Word(bad, offset + 12) + 8);
            SetWord(bad, offset + 8 + variables + 16, 0xfffffffcu);
            reject(bad);
        }
        if (tag == 0x52444853u || tag == 0x58454853u) // SHDR/SHEX
        {
            bad = vertex;
            SetWord(bad, offset + 16, 0x0100106au); // DCL_GLOBAL_FLAGS double precision
            reject(bad);
        }
    }
}
void Tests()
{
    for (auto level :
         {D3D_FEATURE_LEVEL_9_3, D3D_FEATURE_LEVEL_10_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_11_0})
    {
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> commands;
        Require(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1,
                                            D3D11_SDK_VERSION, &device, nullptr, &commands)),
                "Cannot create feature-level WARP fixture");
        std::cout << "DX11 WARP feature level=0x" << std::hex << device->GetFeatureLevel() << std::dec
                  << '\n';
        if (level < Dx11::MinimumFeatureLevel)
        {
            Rejected([&] { Dx11 renderer(device.Get(), commands.Get()); }, "feature level 10_0");
            continue;
        }
        auto vertex = Load("Dx11-vertex-0"), pixel = Load("Dx11-pixel-0");
        MalformedContainers(device.Get(), commands.Get(), vertex, pixel);
        {
            Dx11 renderer({device.Get(), commands.Get(), {1, vertex, pixel}});
            renderer.Recreate();
        }
        for (int kind = 1; kind <= 3; ++kind)
        {
            std::cout << "Reject DX11 vertex fixture " << kind << '\n';
            auto bad = Load("Dx11-vertex-" + std::to_string(kind));
            // The genuine compiled program is accepted by the device, but not by our layout contract.
            ComPtr<ID3D11VertexShader> shader;
            Require(SUCCEEDED(device->CreateVertexShader(bad.data(), bad.size(), nullptr, &shader)),
                    "Invalid interface fixture was not a real, valid shader");
            Rejected([&] { Dx11 renderer({device.Get(), commands.Get(), {1, bad, pixel}}); },
                     "interface mismatch");
        }
        for (int kind = 4; kind <= 5; ++kind)
        {
            std::cout << "Reject DX11 pixel fixture " << kind << '\n';
            auto bad = Load("Dx11-pixel-" + std::to_string(kind));
            ComPtr<ID3D11PixelShader> shader;
            Require(SUCCEEDED(device->CreatePixelShader(bad.data(), bad.size(), nullptr, &shader)),
                    "Invalid binding fixture was not a real, valid shader");
            Rejected([&] { Dx11 renderer({device.Get(), commands.Get(), {1, vertex, bad}}); },
                     "interface mismatch");
        }
        const auto wrongProfile = Dx12::BuiltinShaders();
        Rejected(
            [&] {
                Dx11 renderer({device.Get(), commands.Get(), {1, wrongProfile.vertex, wrongProfile.pixel}});
            },
            "stage/profile");
        Rejected([&] { Dx11 renderer({device.Get(), commands.Get(), {1, pixel, vertex}}); }, "stage/profile");
        {
            Dx11 recovered(device.Get(), commands.Get());
            recovered.Recreate();
        }
    }
    ComPtr<IDXGIFactory4> factory;
    ComPtr<IDXGIAdapter> warp;
    ComPtr<ID3D12Device> device;
    Require(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) &&
                SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp))) &&
                SUCCEEDED(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))),
            "Cannot create DX12 WARP");
    D3D12_COMMAND_QUEUE_DESC queueInfo{};
    ComPtr<ID3D12CommandQueue> queue;
    Require(SUCCEEDED(device->CreateCommandQueue(&queueInfo, IID_PPV_ARGS(&queue))), "Cannot create queue");
    D3D12_DESCRIPTOR_HEAP_DESC heapInfo{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 8,
                                        D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
    ComPtr<ID3D12DescriptorHeap> heap;
    Require(SUCCEEDED(device->CreateDescriptorHeap(&heapInfo, IID_PPV_ARGS(&heap))), "Cannot create heap");
    Dx12Options options;
    options.device = device.Get();
    options.queue = queue.Get();
    options.srvHeap = heap.Get();
    options.allocate = [&](auto &cpu, auto &gpu) {
        cpu = heap->GetCPUDescriptorHandleForHeapStart();
        gpu = heap->GetGPUDescriptorHandleForHeapStart();
    };
    options.release = [](auto, auto) {};
    auto vertex = Load("Dx12-vertex-0"), pixel = Load("Dx12-pixel-0");
    options.shaders = {1, vertex, pixel};
    {
        Dx12 renderer(options);
        renderer.Recreate();
    }
    for (int kind = 1; kind <= 5; ++kind)
    {
        const bool vertexStage = kind <= 3;
        auto bad = Load(std::string("Dx12-") + (vertexStage ? "vertex-" : "pixel-") + std::to_string(kind));
        auto invalid = options;
        invalid.shaders = vertexStage ? Dx12Shaders{1, bad, pixel} : Dx12Shaders{1, vertex, bad};
        Rejected([&] { Dx12 renderer(invalid); }, "interface mismatch");
    }
    auto invalid = options;
    auto wrongProfile = Dx11::BuiltinShaders();
    invalid.shaders = {1, wrongProfile.vertex, wrongProfile.pixel};
    Rejected([&] { Dx12 renderer(invalid); }, "stage/profile");
    {
        Dx12 recovered(options);
        recovered.Recreate();
    }
}
} // namespace
int main()
{
    try
    {
        Tests();
        std::cout << "Shader capability and compiled-interface compatibility passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
