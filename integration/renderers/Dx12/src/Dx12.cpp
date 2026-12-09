#include "../shaders/generated/Shaders.h"
#include <NativeFrame.h>
#include <ShaderBackend.h>
#include <ShaderStorage.h>
#include <imgui_impl_dx12.h>
#include <meldra/renderers/Dx12.h>
#include <sstream>
#include <wrl/client.h>
namespace meldra::renderers
{
struct Dx12::Impl
{
    integration::detail::NativeFrame frame;
    detail::ShaderStorage shaders;
    Dx12Options options;
    bool initialized = false;
    bool ready = false;
    explicit Impl(Dx12Shaders programs) : shaders(programs, Dx12::BuiltinShaders(), 0x50)
    {
    }
    void Create()
    {
        ready = ImGui_ImplDX12_CreateDeviceObjects();
        if (ready)
            return;
        std::ostringstream message;
        message << "DX12 " << Meldra_Dx12_LastStage() << " failed, HRESULT 0x" << std::hex
                << static_cast<unsigned long>(Meldra_Dx12_LastError());
        ImGui_ImplDX12_InvalidateDeviceObjects();
        throw std::runtime_error(message.str());
    }
    ~Impl()
    {
        integration::detail::NativeScope scope(frame.Context());
        if (initialized)
        {
            frame.Reset(ImGui_ImplDX12_UpdateTexture);
            ImGui_ImplDX12_Shutdown();
        }
    }
};
Dx12Shaders Dx12::BuiltinShaders()
{
    return {1, std::as_bytes(std::span(detail::Dx12Vertex)), std::as_bytes(std::span(detail::Dx12Pixel))};
}
Dx12::Dx12(Dx12Options options) : impl_(std::make_unique<Impl>(options.shaders))
{
    if (!options.device || !options.queue || !options.srvHeap || !options.allocate || !options.release ||
        options.framesInFlight <= 0 || options.queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT)
        throw std::invalid_argument("Invalid DX12 renderer configuration");
    const D3D_FEATURE_LEVEL levels[]{MinimumFeatureLevel};
    D3D12_FEATURE_DATA_FEATURE_LEVELS supported{1, levels, {}};
    if (FAILED(options.device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &supported,
                                                   sizeof(supported))) ||
        supported.MaxSupportedFeatureLevel < MinimumFeatureLevel)
        throw std::invalid_argument("DX12 UI requires feature level 11_0 or later (vs_5_0/ps_5_0)");
    const auto heap = options.srvHeap->GetDesc();
    if (heap.Type != D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ||
        !(heap.Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE))
        throw std::invalid_argument("DX12 requires a shader-visible SRV descriptor heap");
    Microsoft::WRL::ComPtr<ID3D12Device> queueDevice, heapDevice;
    if (FAILED(options.queue->GetDevice(IID_PPV_ARGS(&queueDevice))) ||
        FAILED(options.srvHeap->GetDevice(IID_PPV_ARGS(&heapDevice))) ||
        queueDevice.Get() != options.device || heapDevice.Get() != options.device)
        throw std::invalid_argument("DX12 queue or descriptor heap belongs to a different device");
    impl_->options = std::move(options);
    integration::detail::NativeScope scope(impl_->frame.Context());
    const auto &o = impl_->options;
    ImGui_ImplDX12_InitInfo info{};
    info.Device = o.device;
    info.CommandQueue = o.queue;
    info.SrvDescriptorHeap = o.srvHeap;
    info.NumFramesInFlight = o.framesInFlight;
    info.RTVFormat = o.targetFormat;
    info.UserData = impl_.get();
    info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo *i, D3D12_CPU_DESCRIPTOR_HANDLE *cpu,
                                   D3D12_GPU_DESCRIPTOR_HANDLE *gpu) {
        static_cast<Impl *>(i->UserData)->options.allocate(*cpu, *gpu);
    };
    info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo *i, D3D12_CPU_DESCRIPTOR_HANDLE cpu,
                                  D3D12_GPU_DESCRIPTOR_HANDLE gpu) {
        static_cast<Impl *>(i->UserData)->options.release(cpu, gpu);
    };
    impl_->initialized = ImGui_ImplDX12_Init(&info);
    if (!impl_->initialized)
        throw std::runtime_error("Cannot initialize DX12 renderer");
    const auto &shaders = impl_->shaders;
    Meldra_Dx12_SetShaders(shaders.vertex.data(), shaders.vertex.size(), shaders.pixel.data(),
                           shaders.pixel.size());
    impl_->Create();
}
Dx12::~Dx12() = default;
void Dx12::Render(const graphics::RenderFrame &frame, ID3D12GraphicsCommandList *commands)
{
    if (!commands || commands->GetType() != D3D12_COMMAND_LIST_TYPE_DIRECT)
        throw std::invalid_argument("DX12 requires a direct command list");
    integration::detail::NativeScope scope(impl_->frame.Context());
    if (!impl_->ready)
        throw std::runtime_error("DX12 resources require successful Recreate before rendering");
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplDX12_RenderDrawData(impl_->frame.Prepare(frame, ImGui_ImplDX12_UpdateTexture), commands);
}
void Dx12::ResetResources()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX12_UpdateTexture);
}
void Dx12::Recreate()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX12_UpdateTexture);
    ImGui_ImplDX12_InvalidateDeviceObjects();
    impl_->ready = false;
    impl_->Create();
}
} // namespace meldra::renderers
