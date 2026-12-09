#include "detail/OptionRow.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "widgets/detail/IconDrawing.h"
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Dropdown.h>
#include <violet_ui/widgets/Divider.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
std::optional<int> Dropdown(Context &ui, const char *id, std::span<const DropdownItem> items,
                            const std::function<bool()> &reference, const DropdownOptions &options)
{
    detail::ValidateSelectionItems(items);
    for (const auto &item : items)
    {
        if (item.icon)
            widgets::ValidateIcon(*item.icon);
        widgets::ToneColor(ui, item.tone);
    }
    std::optional<int> result;
    Popover(ui, id,
            {.reference = reference,
             .content =
                 [&](PopoverContext &popover) {
                     if (items.empty())
                         Text(ui, "暂无操作", {.tone = TextTone::Muted});
                     bool first = true;
                     for (const auto &item : items)
                     {
                         if (item.divided)
                             Divider(ui);
                         if (detail::OptionRow(ui, item.id, item.label, false, item.disabled, item.icon,
                                               item.tone))
                         {
                             result = item.value;
                             popover.Close();
                         }
                         if (first && !item.disabled)
                         {
                             meldra::ui::interaction::DefaultFocus();
                             first = false;
                         }
                     }
                 }},
            {.side = options.side,
             .alignment = options.alignment,
             .width = options.width,
             .maxHeight = options.maxHeight,
             .disabled = options.disabled});
    return result;
}
} // namespace violet_ui
