#include "detail/Caption.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/Button.h>
namespace violet_ui
{
ControlSize MeasureButton(Context &ui, std::string_view text)
{
    const auto &theme = style::Get(ui);
    text = widgets::FirstLine(text);
    const float textWidth =
        text.empty()
            ? 0
            : ui.Scale().Lu(meldra::ui::flow::MeasureText(text.data(), text.data() + text.size()).x);
    const float height = std::max(theme.metrics.buttonHeight, ui.Scale().Lu(meldra::ui::flow::FontSize()) +
                                                                  2 * theme.metrics.buttonPaddingY);
    return {
        {theme.metrics.buttonMinimumWidth, height},
        {std::max(theme.metrics.buttonPreferredWidth, textWidth + 2 * theme.metrics.buttonPaddingX), height}};
}
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(options.width) || options.width < 0)
        throw std::invalid_argument("Button width must be finite and nonnegative");
    const auto size = MeasureButton(ui, text);
    const float width =
        options.width == 0 ? size.preferred.width : std::max(options.width, size.minimum.width);
    detail::IdScope scope(ui, id);
    const bool pressed = widgets::Activate(ui.Scale().Px(width, size.preferred.height), "##button");
    if (!meldra::ui::interaction::Visible())
        return pressed;
    const auto feedback = widgets::LastFeedback(ui);
    const bool primary = options.variant == ButtonVariant::Primary;
    auto color = style::Mix(primary ? theme.colors.primary : theme.colors.element,
                            primary ? theme.colors.primaryHovered : theme.colors.hovered, feedback.hover);
    if (feedback.held)
        color = primary ? theme.colors.primaryPressed : theme.colors.pressed;
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const auto &s = ui.Scale();
    auto draw = meldra::ui::paint::Current();
    draw->AddRectFilled(min, max, style::Color(color), s.Px(theme.metrics.buttonRadius));
    if (theme.metrics.borderWidth > 0)
        draw->AddRect(
            {min.x + s.Px(theme.metrics.borderWidth / 2), min.y + s.Px(theme.metrics.borderWidth / 2)},
            {max.x - s.Px(theme.metrics.borderWidth / 2), max.y - s.Px(theme.metrics.borderWidth / 2)},
            style::Color(options.selected ? theme.colors.selectedBorder : theme.colors.border),
            s.Px(theme.metrics.buttonRadius), s.Px(theme.metrics.borderWidth));
    const float padding = s.Px(theme.metrics.buttonPaddingX);
    widgets::Caption(text, {min.x + padding, min.y}, {max.x - padding, max.y},
                     primary ? theme.colors.onPrimary : theme.colors.text);
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, s.Px(theme.metrics.buttonRadius));
    return pressed;
}
bool Button(Context &ui, const char *id, std::string_view text, float width, bool primary)
{
    return Button(ui, id, text,
                  ButtonOptions{width, primary ? ButtonVariant::Primary : ButtonVariant::Secondary});
}
} // namespace violet_ui
