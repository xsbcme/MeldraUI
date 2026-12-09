#include "../shaders/generated/Shaders.h"
#include <NativeFrame.h>
#include <ShaderBackend.h>
#include <ShaderStorage.h>
#include <imgui_impl_dx11.h>
#include <meldra/renderers/Dx11.h>
#include <sstream>
#include <wrl/client.h>
namespace meldra::renderers
{
struct Dx11::Impl
{
    integration::detail::NativeFrame frame;
    detail::ShaderStorage shaders;
    bool initialized = false;
    bool ready = false;
    explicit Impl(Dx11Shaders programs) : shaders(programs, Dx11::BuiltinShaders(), 0x40)
    {
    }
    void Create()
    {
        ready = ImGui_ImplDX11_CreateDeviceObjects();
        if (ready)
            return;
        std::ostringstream message;
        message << "DX11 " << Meldra_Dx11_LastStage() << " failed, HRESULT 0x" << std::hex
                << static_cast<unsigned long>(Meldra_Dx11_LastError());
        ImGui_ImplDX11_InvalidateDeviceObjects();
        throw std::runtime_error(message.str());
    }
    ~Impl()
    {
        integration::detail::NativeScope scope(frame.Context());
        if (initialized)
        {
            frame.Reset(ImGui_ImplDX11_UpdateTexture);
            ImGui_ImplDX11_Shutdown();
        }
    }
};
Dx11Shaders Dx11::BuiltinShaders()
{
    return {1, std::as_bytes(std::span(detail::Dx11Vertex)), std::as_bytes(std::span(detail::Dx11Pixel))};
}
Dx11::Dx11(ID3D11Device *device, ID3D11DeviceContext *commands) : Dx11(Dx11Options{device, commands})
{
}
Dx11::Dx11(Dx11Options options) : impl_(std::make_unique<Impl>(options.shaders))
{
    if (!options.device || !options.commands || options.commands->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        throw std::invalid_argument("DX11 requires a device and its immediate context");
    if (options.device->GetFeatureLevel() < MinimumFeatureLevel)
        throw std::invalid_argument("DX11 UI requires feature level 10_0 or later (vs_4_0/ps_4_0)");
    Microsoft::WRL::ComPtr<ID3D11Device> contextDevice;
    options.commands->GetDevice(&contextDevice);
    if (contextDevice.Get() != options.device)
        throw std::invalid_argument("DX11 context belongs to a different device");
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->initialized = ImGui_ImplDX11_Init(options.device, options.commands);
    if (!impl_->initialized)
        throw std::runtime_error("Cannot initialize DX11 renderer");
    const auto &shaders = impl_->shaders;
    Meldra_Dx11_SetShaders(shaders.vertex.data(), shaders.vertex.size(), shaders.pixel.data(),
                           shaders.pixel.size());
    impl_->Create();
}
Dx11::~Dx11() = default;
void Dx11::Render(const graphics::RenderFrame &frame)
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    if (!impl_->ready)
        throw std::runtime_error("DX11 resources require successful Recreate before rendering");
    ImGui_ImplDX11_NewFrame();
    auto *data = impl_->frame.Prepare(frame, ImGui_ImplDX11_UpdateTexture);
    ImGui_ImplDX11_RenderDrawData(data);
}
void Dx11::ResetResources()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX11_UpdateTexture);
}
void Dx11::Recreate()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX11_UpdateTexture);
    ImGui_ImplDX11_InvalidateDeviceObjects();
    impl_->ready = false;
    impl_->Create();
}
} // namespace meldra::renderers
