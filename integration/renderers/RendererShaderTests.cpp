#include <array>
#include <dxgi1_4.h>
#include <exception>
#include <iostream>
#include <meldra/renderers/Dx11.h>
#include <meldra/renderers/Dx12.h>
#include <vector>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
using namespace meldra::renderers;

int main()
{
    try
    {
        ComPtr<ID3D11Device> device11;
        ComPtr<ID3D11DeviceContext> context11;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                                     &device11, nullptr, &context11)))
            throw std::runtime_error("Cannot create DX11 WARP device");
        {
            Dx11 renderer(device11.Get(), context11.Get());
            renderer.Recreate();
        }
        {
            const auto builtin = Dx11::BuiltinShaders();
            std::vector<std::byte> vertex(builtin.vertex.begin(), builtin.vertex.end());
            std::vector<std::byte> pixel(builtin.pixel.begin(), builtin.pixel.end());
            Dx11Options options{device11.Get(), context11.Get(), {1, vertex, pixel}};
            Dx11 renderer(options);
            vertex.clear();
            pixel.clear();
            renderer.Recreate();
        }
        {
            bool rejected = false;
            try
            {
                Dx11 renderer(Dx11Options{device11.Get(), context11.Get(), {2, {}, {}}});
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            if (!rejected)
                throw std::runtime_error("DX11 accepted invalid contract");
        }
        {
            std::array<std::byte, 4> fake{std::byte{'D'}, std::byte{'X'}, std::byte{'B'}, std::byte{'C'}};
            bool rejected = false;
            try
            {
                Dx11 renderer(Dx11Options{device11.Get(), context11.Get(), {1, fake, fake}});
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            if (!rejected)
                throw std::runtime_error("DX11 accepted invalid shader");
        }
        ComPtr<IDXGIFactory4> factory;
        ComPtr<IDXGIAdapter> warp;
        ComPtr<ID3D12Device> device12;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
            FAILED(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp))) ||
            FAILED(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device12))))
            throw std::runtime_error("Cannot create DX12 WARP device");
        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        ComPtr<ID3D12CommandQueue> queue;
        if (FAILED(device12->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
            throw std::runtime_error("Cannot create queue");
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heapDesc.NumDescriptors = 8;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        ComPtr<ID3D12DescriptorHeap> heap;
        if (FAILED(device12->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap))))
            throw std::runtime_error("Cannot create descriptor heap");
        Dx12Options options;
        options.device = device12.Get();
        options.queue = queue.Get();
        options.srvHeap = heap.Get();
        options.allocate = [heap](auto &cpu, auto &gpu) {
            cpu = heap->GetCPUDescriptorHandleForHeapStart();
            gpu = heap->GetGPUDescriptorHandleForHeapStart();
        };
        options.release = [](auto, auto) {};
        {
            Dx12 renderer(options);
            renderer.Recreate();
        }
        {
            auto builtin = Dx12::BuiltinShaders();
            std::vector<std::byte> vertex(builtin.vertex.begin(), builtin.vertex.end());
            std::vector<std::byte> pixel(builtin.pixel.begin(), builtin.pixel.end());
            options.shaders = {1, vertex, pixel};
            Dx12 renderer(options);
            vertex.clear();
            pixel.clear();
            renderer.Recreate();
        }
        {
            auto invalid = options;
            invalid.shaders = {2, {}, {}};
            bool rejected = false;
            try
            {
                Dx12 renderer(invalid);
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            if (!rejected)
                throw std::runtime_error("DX12 accepted an unsupported shader contract");
        }
        {
            std::array<std::byte, 4> fake{std::byte{'D'}, std::byte{'X'}, std::byte{'B'}, std::byte{'C'}};
            auto invalid = options;
            invalid.shaders = {1, fake, fake};
            bool rejected = false;
            try
            {
                Dx12 renderer(invalid);
            }
            catch (const std::invalid_argument &error)
            {
                const std::string message = error.what();
                rejected = message.find("DXBC") != std::string::npos;
            }
            if (!rejected)
                throw std::runtime_error("DX12 did not reject malformed bytecode before device creation");
        }
        options.shaders = {};
        {
            auto invalid = options;
            invalid.targetFormat = DXGI_FORMAT_D32_FLOAT;
            bool rejected = false;
            try
            {
                Dx12 renderer(invalid);
            }
            catch (const std::runtime_error &error)
            {
                const std::string message = error.what();
                rejected = message.find("CreateGraphicsPipelineState") != std::string::npos &&
                           message.find("HRESULT") != std::string::npos;
            }
            if (!rejected)
                throw std::runtime_error(
                    "DX12 did not report pipeline creation failure with stage and HRESULT");
        }
        // A failed constructor must clean partial backend state and leave the borrowed devices usable.
        {
            Dx12 recovered(options);
            recovered.Recreate();
            recovered.Recreate();
        }
        {
            Dx11 recovered(device11.Get(), context11.Get());
            recovered.Recreate();
        }
        std::cout << "DX11 and DX12 WARP shader paths passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
