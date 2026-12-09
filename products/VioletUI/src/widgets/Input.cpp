#include "detail/DisabledScope.h"
#include "detail/FieldStyle.h"
#include "detail/GroupScope.h"
#include "detail/IconDrawing.h"
#include "detail/IdScope.h"
#include "detail/TextBuffer.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include <meldra/detail/Ui.h>
#include <string>
#include <violet_ui/widgets/IconButton.h>
#include <violet_ui/widgets/Input.h>
namespace violet_ui
{
ControlSize MeasureInput(Context &ui, float width, const InputOptions &options)
{
    if (!std::isfinite(width) || width <= 0 || width > 100000)
        throw std::invalid_argument("Invalid Input width");
    style::FieldColor(ui, options.status);
    if (options.prefixIcon)
        widgets::ValidateIcon(*options.prefixIcon);
    const float clear = MeasureIconButton(ui).preferred.width, gap = style::Get(ui).metrics.itemGap;
    const float height = std::max(ui.Scale().Lu(meldra::ui::flow::FieldHeight()),
                                  options.clearable && width >= clear * 2 + gap ? clear : 0.f);
    return {{0, height}, {width, height}};
}
bool Input(Context &ui, const char *id, std::span<char> buffer, float width)
{
    return Input(ui, id, buffer, width, {}).changed;
}
InputResult Input(Context &ui, const char *id, std::span<char> buffer, float width,
                  const InputOptions &options)
{
    widgets::ValidateTextBuffer(buffer, width);
    MeasureInput(ui, width, options);
    style::FieldStateScope stateStyle(ui, options.status);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    const std::string before(buffer.data()), hint(options.placeholder);
    const float clearSize = MeasureIconButton(ui).preferred.width;
    const float gap = style::Get(ui).metrics.itemGap;
    // Reserve the clear action so typing does not move the field or its anchor.
    const bool clear = options.clearable && width >= clearSize * 2 + gap;
    bool submitted;
    {
        widgets::FieldStyleScope fieldStyle(ui);
        const float fieldWidth = clear ? width - clearSize - gap : width;
        const float iconSize = options.prefixIcon ? style::Get(ui).metrics.iconSize : 0.f;
        const float iconGap = options.prefixIcon ? style::Get(ui).metrics.itemGap : 0.f;
        if (options.prefixIcon)
        {
            auto padding = meldra::ui::appearance::Current().FramePadding;
            padding.x += ui.Scale().Px(iconSize + iconGap);
            meldra::ui::appearance::Push(meldra::ui::Metric::FramePadding, padding);
        }
        meldra::ui::flow::NextWidth(ui.Scale().Px(fieldWidth));
        const auto flags = meldra::ui::interaction::SubmitOnEnter |
                           (options.readOnly ? meldra::ui::interaction::ReadOnly : 0) |
                           (options.password ? meldra::ui::interaction::Password : 0);
        submitted =
            meldra::ui::interaction::EditHint("##field", hint.c_str(), buffer.data(), buffer.size(), flags);
        if (options.prefixIcon && meldra::ui::interaction::Visible())
        {
            const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
            const float inset =
                meldra::ui::appearance::Current().FramePadding.x - ui.Scale().Px(iconSize + iconGap);
            widgets::DrawIcon(ui, *options.prefixIcon,
                              {min.x + inset + ui.Scale().Px(iconSize) / 2, (min.y + max.y) / 2},
                              ui.Scale().Px(iconSize), style::Get(ui).colors.muted);
        }
        if (options.prefixIcon)
            meldra::ui::appearance::Pop(1);
        fieldStyle.DrawFocus();
    }
    bool cleared = false;
    if (clear)
    {
        meldra::ui::flow::Inline(0, ui.Scale().Px(gap));
        if (IconButton(ui, "clear", IconName::Close, {.disabled = options.readOnly || buffer[0] == '\0'}))
        {
            buffer[0] = '\0';
            cleared = true;
        }
    }
    return {before != buffer.data(), submitted && !options.readOnly, cleared};
}
} // namespace violet_ui
