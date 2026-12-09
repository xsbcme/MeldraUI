#include <NativeFrame.h>
#include <imgui_impl_dx9.h>
#include <meldra/renderers/Dx9.h>
namespace meldra::renderers
{
struct Dx9::Impl
{
    integration::detail::NativeFrame frame;
    bool initialized = false;
    ~Impl()
    {
        integration::detail::NativeScope scope(frame.Context());
        if (initialized)
        {
            frame.Reset(ImGui_ImplDX9_UpdateTexture);
            ImGui_ImplDX9_Shutdown();
        }
    }
};
Dx9::Dx9(IDirect3DDevice9 *device) : impl_(std::make_unique<Impl>())
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->initialized = ImGui_ImplDX9_Init(device);
    if (!impl_->initialized)
        throw std::runtime_error("Cannot initialize Dx9 renderer");
}
Dx9::~Dx9() = default;
void Dx9::Render(const graphics::RenderFrame &frame)
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    ImGui_ImplDX9_NewFrame();
    auto *data = impl_->frame.Prepare(frame, ImGui_ImplDX9_UpdateTexture);
    ImGui_ImplDX9_RenderDrawData(data);
}
void Dx9::ResetResources()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX9_UpdateTexture);
}
void Dx9::Invalidate()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    impl_->frame.Reset(ImGui_ImplDX9_UpdateTexture);
    ImGui_ImplDX9_InvalidateDeviceObjects();
}
void Dx9::Recreate()
{
    integration::detail::NativeScope scope(impl_->frame.Context());
    if (!ImGui_ImplDX9_CreateDeviceObjects())
        throw std::runtime_error("Cannot recreate DX9 resources");
}
} // namespace meldra::renderers
