#include "ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Context.h>
namespace violet_ui
{
Context::Impl::Impl(meldra::Runtime &runtime)
    : runtime_(&runtime), containers_(runtime), floating_(runtime), dialogs_(runtime), messages_(runtime)
{
}
Context::Impl::~Impl()
{
    meldra::detail::RuntimeAccess::Get(*runtime_).ReleaseBindingCapture(captureOwner_);
}
Context::Context(meldra::Runtime &runtime, meldra::FontHandle font)
{
    auto &engine = meldra::detail::RuntimeAccess::Get(runtime);
    if (!runtime.Valid(font))
        throw std::invalid_argument("Font belongs to another Runtime");
    engine.Activate();
    impl_ = std::make_unique<Impl>(runtime);
    impl_->font_ = font;
    impl_->runtime_ = &runtime;
    impl_->captureOwner_ = this;
    SetTheme(impl_->theme_);
}
Context::~Context() = default;
void Context::SetTheme(const Theme &theme)
{
    auto &s = *impl_;
    (void)s.runtime_->Identity();
    if (s.styleDepth_ != 0)
        throw std::logic_error("Change the theme before entering this Context's StyleScope");
    auto resolved = std::make_unique<const style::ResolvedTheme>(style::Resolve(theme));
    s.theme_ = theme;
    s.style_ = std::move(resolved);
    // Slot heights depend on typography, padding and line spacing, not only DPI.
    s.cardFooterHeights_.clear();
    s.tableRegions_.clear();
    s.tableCellHeights_.clear();
}
void detail::UiAccess::BeginFrame(Context &ui, const meldra::display::DisplayMetrics &metrics)
{
    auto &s = Get(ui);
    if (!meldra::detail::RuntimeAccess::IsCurrent(*s.runtime_))
        throw std::logic_error("VioletUI context mismatch");
    s.scale_ = meldra::display::ScaleContext(metrics.dpi);
    const int frame = meldra::ui::session::FrameIndex();
    if (frame - s.lastPrune_ > 120)
    {
        std::erase_if(s.animations_, [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.cardFooterHeights_,
                      [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.colorEditors_, [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.colorDrafts_, [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.tabStrips_, [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.tableRegions_, [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        std::erase_if(s.tableCellHeights_,
                      [frame](const auto &p) { return frame - p.second.lastFrame > 300; });
        s.lastPrune_ = frame;
    }
}
float detail::UiAccess::Animate(Context &ui, meldra::ControlId id, float target)
{
    auto &s = Get(ui);
    const int frame = meldra::ui::session::FrameIndex();
    auto [it, added] = s.animations_.try_emplace(id, Context::Impl::Animation{target, frame});
    if (style::Get(ui).metrics.animationRate == 0)
        it->second.value = target;
    else if (!added && it->second.lastFrame != frame)
        it->second.value +=
            (target - it->second.value) *
            (1 - std::exp(-style::Get(ui).metrics.animationRate * meldra::ui::session::State().DeltaTime));
    it->second.lastFrame = frame;
    return it->second.value;
}
const meldra::display::ScaleContext &Context::Scale() const
{
    return impl_->scale_;
}
MessageService &Context::Messages()
{
    return impl_->messages_;
}
bool Context::HasMenuSurface() const
{
    return impl_->menuSurfaceActive_;
}
meldra::geometry::Rect Context::MenuBounds() const
{
    return impl_->menuBounds_;
}
const Theme &Context::GetTheme() const
{
    return impl_->theme_;
}
meldra::Runtime &Context::Runtime() const
{
    return *impl_->runtime_;
}
} // namespace violet_ui
