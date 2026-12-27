#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "style/FieldState.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/ColorPainting.h"
#include "widgets/detail/ColorValue.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/Popover.h>
#include <violet_ui/widgets/CloseButton.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui
{
ControlSize MeasureColorField(Context &ui, float width, const ColorFieldOptions &options)
{
    const auto &m = style::Get(ui).metrics;
    widgets::ValidateColorLanguage(options.language);
    style::FieldColor(ui, options.status);
    if (!std::isfinite(width) || width < 0 || width > 100000 || !std::isfinite(options.popupWidth) ||
        options.popupWidth <= 2 * m.popoverPadding || options.popupWidth > 100000 ||
        !std::isfinite(options.popupMaxHeight) || options.popupMaxHeight <= 2 * m.popoverPadding ||
        options.popupMaxHeight > 100000)
        throw std::invalid_argument("Invalid ColorField dimensions");
    const float height = std::max(ui.Scale().Lu(meldra::ui::flow::FieldHeight()), m.iconButtonSize);
    const float opacity = MeasureText(ui, "100%").preferred.width;
    const float minimum = 4 * m.horizontalPadding + height + opacity + m.iconSize;
    return {{minimum, height}, {std::max(minimum, width == 0 ? 220.f : width), height}};
}
bool ColorField(Context &ui, const char *id, ColorRgba &value, float width, const ColorFieldOptions &o)
{
    widgets::ValidateColor(value);
    const auto measured = MeasureColorField(ui, width, o);
    const auto size =
        width == 0
            ? MeasureColorField(
                  ui, std::max(measured.minimum.width, ui.Scale().Lu(meldra::ui::flow::Available().x)), o)
                  .preferred
            : measured.preferred;
    const auto before = value;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(o.disabled);
    detail::GroupScope group;
    Popover(ui, "popup",
            {.reference =
                 [&] {
                     style::FieldStateScope status(ui, o.status);
                     const bool activated = widgets::Activate(s.Px(size.width, size.height), "##trigger");
                     if (!meldra::ui::interaction::Visible())
                         return activated;
                     const auto feedback = widgets::LastFeedback(ui);
                     const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
                     auto draw = ui.Runtime().Painter();
                     const float radius = s.Px(t.metrics.elementRadius);
                     const auto bg = meldra::ui::appearance::GetColor(
                         feedback.held        ? meldra::ui::ColorRole::FrameBgActive
                         : feedback.hover > 0 ? meldra::ui::ColorRole::FrameBgHovered
                                              : meldra::ui::ColorRole::FrameBg);
                     draw->AddRectFilled(a, b, meldra::ui::appearance::ColorWithAlpha(bg), radius);
                     if (t.metrics.borderWidth > 0)
                         draw->AddRect(a, b,
                                       meldra::ui::appearance::ColorWithAlpha(meldra::ui::ColorRole::Border),
                                       radius, s.Px(t.metrics.borderWidth));
                     const float pad = s.Px(t.metrics.horizontalPadding), glyph = s.Px(t.metrics.iconSize);
                     const float swatch = s.Px(size.height);
                     widgets::PaintColorSwatch(ui, value, {a.x + pad, a.y + pad / 2},
                                               {a.x + pad + swatch, b.y - pad / 2}, ColorSwatchMode::Split);
                     const auto opacity = widgets::ColorOpacity(value);
                     const float opacityWidth = meldra::ui::flow::MeasureText("100%").x;
                     const float right = b.x - pad - glyph - pad;
                     widgets::Caption(ui, opacity, {right - opacityWidth, a.y}, {right, b.y}, t.colors.text,
                                      false);
                     const float left = a.x + pad + swatch + pad;
                     const auto hex = widgets::ColorHex(value);
                     if (o.showHex &&
                         right - opacityWidth - pad - left >= meldra::ui::flow::MeasureText(hex.c_str()).x)
                         widgets::Caption(ui, hex, {left, a.y}, {right - opacityWidth - pad, b.y},
                                          t.colors.text, false);
                     widgets::DrawIcon(ui, IconName::ChevronDown, {b.x - pad - glyph / 2, (a.y + b.y) / 2},
                                       glyph, t.colors.muted);
                     if (feedback.focusVisible)
                         widgets::FocusOutline(ui, a, b, radius);
                     return activated;
                 },
             .content =
                 [&](PopoverContext &popup) {
                     const float close = MeasureCloseButton(ui).preferred.width;
                     const float contentWidth = popup.ContentWidth();
                     const bool chinese = o.language == ColorLanguage::Chinese;
                     Text(ui, o.label.empty() ? (chinese ? "选择颜色" : "Choose color") : o.label,
                          {.layout = TextLayout::Ellipsis,
                           .width = std::max(0.f, contentWidth - close - t.metrics.itemGap),
                           .widthMode = TextWidthMode::Fixed});
                     meldra::ui::flow::Inline(0, s.Px(t.metrics.itemGap));
                     if (CloseButton(ui, "close"))
                         popup.Close();
                     ColorPicker(ui, "picker", value, contentWidth,
                                 {.alpha = o.alpha, .readOnly = o.readOnly, .language = o.language});
                 }},
            {.width = o.popupWidth, .maxHeight = o.popupMaxHeight});
    return before != value;
}
} // namespace violet_ui
