#include "detail/DisabledScope.h"
#include "detail/FieldStyle.h"
#include "detail/IdScope.h"
#include "detail/TextBuffer.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include <meldra/detail/Ui.h>
#include <string>
#include <violet_ui/widgets/Textarea.h>
namespace violet_ui
{
ControlSize MeasureTextarea(Context &ui, float width, const TextareaOptions &options)
{
    if (!std::isfinite(width) || width <= 0 || width > 100000 || !std::isfinite(options.height) ||
        options.height <= 0 || options.height > 100000)
        throw std::invalid_argument("Invalid Textarea dimensions");
    style::FieldColor(ui, options.status);
    return {{0, options.height}, {width, options.height}};
}
bool Textarea(Context &ui, const char *id, std::span<char> buffer, float width,
              const TextareaOptions &options)
{
    widgets::ValidateTextBuffer(buffer, width);
    MeasureTextarea(ui, width, options);
    style::FieldStateScope stateStyle(ui, options.status);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    widgets::FieldStyleScope fieldStyle(ui);
    const std::string before(buffer.data());
    meldra::ui::interaction::EditMultiline("##field", buffer.data(), buffer.size(),
                                             ui.Scale().Px(width, options.height),
                                             options.readOnly ? meldra::ui::interaction::ReadOnly : 0);
    fieldStyle.DrawFocus();
    return before != buffer.data();
}
} // namespace violet_ui
