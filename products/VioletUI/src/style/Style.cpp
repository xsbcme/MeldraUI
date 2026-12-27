#include "Style.h"
#include "state/ContextState.h"
#include <algorithm>
#include <meldra/containers/Scrollbar.h>
#include <meldra/detail/Ui.h>
#include <violet_ui/Style.h>
namespace violet_ui
{
struct StyleScope::Impl
{
    meldra::ui::Style previous;
    meldra::display::ScaleContext previousScale;
};
StyleScope::StyleScope(Context &ui, const meldra::display::DisplayMetrics &display)
    : ui_(ui), impl_(std::make_unique<Impl>(meldra::ui::appearance::Capture(ui.Runtime()), ui.Scale()))
{
    const auto &theme = style::Get(ui);
    detail::UiAccess::BeginFrame(ui, display);
    auto current = style::EngineStyle(theme, ui.Scale());
    current.Alpha = impl_->previous.Alpha;
    meldra::ui::appearance::Apply(current);
    meldra::ui::appearance::PushFont(ui.Runtime(), detail::UiAccess::Font(ui),
                                     ui.Scale().Px(theme.metrics.font));
    // ImGui rounds some font sizes. Keep native field height consistent with our logical geometry.
    current.FramePadding.y = std::max(
        ui.GetTheme().components.control.paddingY ? ui.Scale().Px(theme.metrics.verticalPadding) : 0.f,
        (ui.Scale().Px(theme.metrics.control) - meldra::ui::flow::FontSize()) / 2);
    meldra::ui::appearance::Apply(current);
    ++ui_.impl_->styleDepth_;
}
StyleScope::~StyleScope()
{
    meldra::ui::appearance::PopFont();
    meldra::ui::appearance::Apply(impl_->previous);
    // The outermost scope leaves the latest display snapshot available between frames.
    if (--ui_.impl_->styleDepth_ > 0)
        ui_.impl_->scale_ = impl_->previousScale;
}
} // namespace violet_ui
namespace violet_ui::style
{
meldra::Color Mix(meldra::Color from, meldra::Color to, float amount)
{
    const auto a = meldra::ui::Unpack(from), b = meldra::ui::Unpack(to);
    const float t = std::clamp(amount, 0.f, 1.f);
    return meldra::ui::Pack(
        {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
}
void DrawSurface(Context &ui, const meldra::containers::ContainerSnapshot &container, meldra::Color color,
                 float radiusPx)
{
    const auto origin = container.geometry.localToScreen.origin;
    const float scale = container.geometry.localToScreen.scale;
    const auto size = container.geometry.size;
    const auto clip = container.geometry.visibleScreen;
    auto draw = ui.Runtime().Painter();
    draw->PushClipRect({clip.x, clip.y}, {clip.x + clip.width, clip.y + clip.height}, false);
    draw->AddRectFilled({origin.x, origin.y}, {origin.x + size.width * scale, origin.y + size.height * scale},
                        Color(color), radiusPx);
    draw->PopClipRect();
}
meldra::ui::Style EngineStyle(const ResolvedTheme &theme, const meldra::display::ScaleContext &scale)
{
    const auto &m = theme.metrics;
    const auto &colors = theme.colors;
    auto s = meldra::ui::appearance::Defaults(true);
    s.ScaleSizes(scale.Factor());
    const auto c = [](meldra::Color value) { return meldra::ui::Unpack(value); };
    s.WindowPadding = {0, 0};
    s.WindowBorderSize = 0;
    s.ChildBorderSize = 0;
    // Token values use the same conversion as custom drawing. ScaleAllSizes truncates fractional
    // values, which would otherwise give native and custom controls different sizes at 125/150% DPI.
    s.WindowRounding = scale.Px(m.shellRadius);
    s.ChildRounding = scale.Px(m.cardRadius);
    s.FrameRounding = scale.Px(m.elementRadius);
    s.PopupRounding = scale.Px(m.popoverRadius);
    s.PopupBorderSize = scale.Px(m.borderWidth);
    s.FrameBorderSize = scale.Px(m.borderWidth);
    s.FramePadding = scale.Px(m.horizontalPadding, std::max(m.verticalPadding, (m.control - m.font) / 2));
    s.ItemSpacing = scale.Px(m.horizontalPadding, m.itemGap);
    s.ItemInnerSpacing = scale.Px(m.horizontalPadding, m.itemGap);
    // Native fallback (e.g. overflowing Popover) uses the same visible 4 LU width as UiCore Scrollbar.
    s.ScrollbarSize = scale.Px(meldra::containers::ScrollbarOptions{}.thickness);
    s.DisabledAlpha = m.disabledAlpha;
    s.Colors[meldra::ui::ColorRole::WindowBg] = c(colors.shell);
    s.Colors[meldra::ui::ColorRole::ChildBg] = c(colors.body);
    s.Colors[meldra::ui::ColorRole::PopupBg] = c(colors.popoverSurface);
    s.Colors[meldra::ui::ColorRole::Text] = c(colors.text);
    s.Colors[meldra::ui::ColorRole::TextDisabled] = c(colors.muted);
    s.Colors[meldra::ui::ColorRole::Border] = c(colors.border);
    s.Colors[meldra::ui::ColorRole::FrameBg] = c(colors.element);
    s.Colors[meldra::ui::ColorRole::FrameBgHovered] = c(colors.frameHovered);
    s.Colors[meldra::ui::ColorRole::FrameBgActive] = c(colors.frameActive);
    s.Colors[meldra::ui::ColorRole::Button] = c(colors.element);
    s.Colors[meldra::ui::ColorRole::ButtonHovered] = c(colors.hovered);
    s.Colors[meldra::ui::ColorRole::ButtonActive] = c(colors.pressed);
    s.Colors[meldra::ui::ColorRole::SliderGrab] = c(colors.accent);
    s.Colors[meldra::ui::ColorRole::SliderGrabActive] = c(colors.togglePressed);
    s.Colors[meldra::ui::ColorRole::CheckMark] = c(colors.accent);
    s.Colors[meldra::ui::ColorRole::NavCursor] = c(colors.focus);
    s.Colors[meldra::ui::ColorRole::Separator] = c(colors.border);
    s.Colors[meldra::ui::ColorRole::SeparatorHovered] = c(colors.hovered);
    s.Colors[meldra::ui::ColorRole::SeparatorActive] = c(colors.pressed);
    s.Colors[meldra::ui::ColorRole::Header] = c(colors.selected);
    s.Colors[meldra::ui::ColorRole::HeaderHovered] = c(colors.hovered);
    s.Colors[meldra::ui::ColorRole::HeaderActive] = c(colors.pressed);
    s.Colors[meldra::ui::ColorRole::TextSelectedBg] = c(colors.textSelection);
    s.Colors[meldra::ui::ColorRole::ScrollbarGrab] = c(colors.scrollbarThumb);
    s.Colors[meldra::ui::ColorRole::ScrollbarGrabHovered] = c(colors.scrollbarHovered);
    s.Colors[meldra::ui::ColorRole::ScrollbarGrabActive] = c(colors.scrollbarActive);
    s.Colors[meldra::ui::ColorRole::ScrollbarBg] = {0, 0, 0, 0};
    return s;
}
} // namespace violet_ui::style
