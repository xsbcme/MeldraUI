#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <vector>
#include <violet_ui/Layout.h>
#include <violet_ui/components/CheckboxGroup.h>
namespace violet_ui
{
namespace
{
meldra::layout::Node Layout(Context &ui, std::span<const CheckboxOption> items, float width,
                              const CheckboxGroupOptions &options)
{
    const auto &theme = style::Get(ui);
    detail::ValidateSelectionItems(items);
    std::vector<ControlSize> sizes;
    for (const auto &item : items)
        sizes.push_back(MeasureCheckbox(ui, item.label));
    return detail::ChoiceLayout(sizes, width, options.vertical, options.wrap,
                                options.gap == -1 ? theme.metrics.choiceGroupGap : options.gap);
}
} // namespace
ControlSize MeasureCheckboxGroup(Context &ui, std::span<const CheckboxOption> items, float width,
                                 const CheckboxGroupOptions &options)
{
    const auto root = Layout(ui, items, width, options);
    return {{items.empty() ? 0.f : MeasureCheckbox(ui, "").minimum.width, root.box.border.height},
            {root.box.border.width, root.box.border.height}};
}
bool CheckboxGroup(Context &ui, const char *id, std::span<const CheckboxOption> items,
                   std::vector<int> &selected, const CheckboxGroupOptions &options)
{
    auto root = Layout(ui, items, std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x)), options);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    bool changed = false;
    DrawLayout(ui, root, [&](size_t i, const meldra::layout::Rect &, meldra::Vec2 size) {
        const auto &item = items[i];
        bool checked = std::find(selected.begin(), selected.end(), item.value) != selected.end();
        if (Checkbox(ui, item.id, item.label, checked, {item.disabled, false, ui.Scale().Lu(size.x)}))
        {
            if (checked)
                selected.push_back(item.value);
            else
                std::erase(selected, item.value);
            changed = true;
        }
    });
    return changed;
}
} // namespace violet_ui
