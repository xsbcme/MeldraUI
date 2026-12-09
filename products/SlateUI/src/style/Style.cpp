#include "Style.h"
#include "ContextState.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <slate_ui/Style.h>
namespace slate_ui
{
Context::Context(meldra::Runtime &runtime, meldra::FontHandle font)
{
    meldra::detail::RuntimeAccess::Activate(runtime);
    if (!runtime.Valid(font))
        throw std::invalid_argument("Invalid SlateUI font");
    impl_ = std::make_unique<Impl>(runtime);
    impl_->font_ = font;
    impl_->runtime_ = &runtime;
    SetTheme(impl_->theme_);
}
Context::~Context() = default;
const Theme &Context::GetTheme() const
{
    return impl_->theme_;
}
const meldra::display::ScaleContext &Context::Scale() const
{
    return impl_->scale_;
}
meldra::Runtime &Context::Runtime() const
{
    return *impl_->runtime_;
}
struct StyleScope::Impl
{
    meldra::ui::Style previous;
    meldra::display::ScaleContext previousScale;
};
void Context::SetTheme(const Theme &theme)
{
    (void)Runtime().Identity();
    if (impl_->depth_)
        throw std::logic_error("Set SlateUI Theme outside its StyleScope");
    for (float value :
         {theme.fontSize, theme.controlHeight, theme.menuWidth, theme.menuHeight, theme.railWidth})
        if (!std::isfinite(value) || value <= 0 || value > 100000)
            throw std::invalid_argument("Invalid SlateUI size");
    for (float value : {theme.gap, theme.padding, theme.radius, theme.borderWidth})
        if (!std::isfinite(value) || value < 0 || value > 100000)
            throw std::invalid_argument("Invalid SlateUI metric");
    impl_->theme_ = theme;
}
StyleScope::StyleScope(Context &ui, const meldra::display::DisplayMetrics &display)
    : ui_(ui), impl_(std::make_unique<Impl>(meldra::ui::appearance::Capture(ui.Runtime()), ui.Scale()))
{
    if (!meldra::detail::RuntimeAccess::IsCurrent(ui.Runtime()))
        throw std::logic_error("SlateUI context mismatch");
    const auto scale = meldra::display::ScaleContext(display.dpi);
    ui.impl_->scale_ = scale;
    auto style = meldra::ui::appearance::Defaults(false);
    style.ScaleSizes(scale.Factor());
    const auto &t = ui.GetTheme();
    style.WindowPadding = {0, 0};
    style.ChildBorderSize = 0;
    style.WindowBorderSize = 0;
    style.FrameRounding = scale.Px(t.radius);
    style.ChildRounding = scale.Px(t.radius);
    style.PopupRounding = scale.Px(t.radius);
    style.FrameBorderSize = scale.Px(t.borderWidth);
    style.FramePadding = scale.Px(t.gap, std::max(0.f, (t.controlHeight - t.fontSize) / 2));
    style.ItemSpacing = scale.Px(t.gap, t.gap);
    style.Alpha = impl_->previous.Alpha;
    const auto mix = [&](float weight) {
        auto a = meldra::ui::Unpack(t.palette.field);
        auto b = meldra::ui::Unpack(t.palette.accent);
        return meldra::ui::Pack({a.x + (b.x - a.x) * weight, a.y + (b.y - a.y) * weight,
                                   a.z + (b.z - a.z) * weight, a.w + (b.w - a.w) * weight});
    };
    const auto color = [&](meldra::ui::ColorRole role, meldra::Color value) {
        style.Colors[role] = meldra::ui::Unpack(value);
    };
    color(meldra::ui::ColorRole::WindowBg, t.palette.background);
    color(meldra::ui::ColorRole::ChildBg, t.palette.surface);
    color(meldra::ui::ColorRole::PopupBg, t.palette.surface);
    color(meldra::ui::ColorRole::Text, t.palette.text);
    color(meldra::ui::ColorRole::TextDisabled, t.palette.muted);
    color(meldra::ui::ColorRole::Border, t.palette.border);
    color(meldra::ui::ColorRole::FrameBg, t.palette.field);
    color(meldra::ui::ColorRole::Button, t.palette.field);
    color(meldra::ui::ColorRole::ButtonHovered, t.hovered.value_or(mix(.15f)));
    color(meldra::ui::ColorRole::ButtonActive, t.pressed.value_or(mix(.3f)));
    color(meldra::ui::ColorRole::Header, t.selected.value_or(mix(.22f)));
    color(meldra::ui::ColorRole::HeaderHovered, t.hovered.value_or(mix(.15f)));
    color(meldra::ui::ColorRole::NavCursor, t.palette.accent);
    color(meldra::ui::ColorRole::CheckMark, t.palette.accent);
    meldra::ui::appearance::Apply(style);
    meldra::ui::appearance::PushFont(ui.Runtime(), detail::UiAccess::Font(ui), scale.Px(t.fontSize));
    ++ui.impl_->depth_;
}
StyleScope::~StyleScope()
{
    meldra::ui::appearance::PopFont();
    meldra::ui::appearance::Apply(impl_->previous);
    // Preserve the frame's display snapshot, but never leak a nested scope's DPI.
    if (--ui_.impl_->depth_ > 0)
        ui_.impl_->scale_ = impl_->previousScale;
}
} // namespace slate_ui
