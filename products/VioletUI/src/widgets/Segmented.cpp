#include "detail/Caption.h"
#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Segmented.h>
namespace violet_ui
{
namespace
{
meldra::layout::Node Layout(Context &ui, std::span<const SegmentedItem> items, float width,
                              const SegmentedOptions &options)
{
    const auto &theme = style::Get(ui);
    detail::ValidateSelectionItems(items);
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("Segmented width must be finite and nonnegative");
    using namespace meldra::layout;
    Node root;
    if (items.empty())
        return root;
    const float padding = theme.metrics.selectionPadding, gap = theme.metrics.selectionGap;
    float natural = 0, height = 0;
    for (const auto &item : items)
    {
        const auto size = MeasureButton(ui, item.label);
        const auto label = widgets::FirstLine(item.label);
        const float textWidth =
            label.empty()
                ? 0
                : ui.Scale().Lu(meldra::ui::flow::MeasureText(label.data(), label.data() + label.size()).x);
        natural = std::max(natural,
                           std::max(size.minimum.width, textWidth + 2 * theme.metrics.selectionItemPadding));
        height = std::max(height, size.preferred.height);
    }
    const bool vertical =
        options.vertical || natural * items.size() + gap * (items.size() - 1) + padding * 2 > width;
    root.kind = vertical ? Kind::Column : Kind::Row;
    root.spec.box.padding = {padding, padding, padding, padding};
    root.spec.gap = gap;
    const float inner = std::max(theme.metrics.buttonMinimumWidth, width - padding * 2);
    for (size_t i = 0; i < items.size(); ++i)
    {
        Node child;
        child.spec.width =
            Dimension::Fixed(vertical ? inner : (inner - gap * (items.size() - 1)) / items.size());
        child.spec.height = Dimension::Fixed(height);
        root.children.push_back(child);
    }
    Arrange(root, {0, 0, width, Measure(root, width).height});
    return root;
}
} // namespace
ControlSize MeasureSegmented(Context &ui, std::span<const SegmentedItem> items, float width,
                             const SegmentedOptions &options)
{
    const auto &theme = style::Get(ui);
    const auto root = Layout(ui, items, width, options);
    return {{items.empty() ? 0.f : theme.metrics.selectionMinimumWidth, root.box.border.height},
            {root.box.border.width, root.box.border.height}};
}
bool Segmented(Context &ui, const char *id, std::span<const SegmentedItem> items, int &selected, float width,
               const SegmentedOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("Segmented width must be finite and nonnegative");
    if (width == 0)
        width = std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x));
    auto root = Layout(ui, items, width, options);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    if (items.empty())
        return false;
    const auto origin = meldra::ui::flow::Cursor();
    const auto extent = ui.Scale().Px(width, root.box.border.height);
    meldra::ui::paint::Current()->AddRectFilled(origin, {origin.x + extent.x, origin.y + extent.y},
                                                  style::Color(theme.colors.shell),
                                                  ui.Scale().Px(theme.metrics.selectionRadius));
    bool changed = false;
    DrawLayout(ui, root, [&](size_t i, const meldra::layout::Rect &, meldra::Vec2 size) {
        const auto &item = items[i];
        detail::IdScope option(ui, item.id);
        detail::DisabledScope itemDisabled(item.disabled);
        if (widgets::Activate(size, "##segment") && selected != item.value)
        {
            selected = item.value;
            changed = true;
        }
        if (!meldra::ui::interaction::Visible())
            return;
        const auto feedback = widgets::LastFeedback(ui);
        const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
        const bool active = selected == item.value;
        auto color = style::Mix(active ? theme.colors.selected : theme.colors.shell,
                                active ? theme.colors.selectedHovered : theme.colors.hovered, feedback.hover);
        if (feedback.held)
            color = active ? theme.colors.selectedPressed : theme.colors.pressed;
        auto draw = meldra::ui::paint::Current();
        draw->AddRectFilled(min, max, style::Color(color), ui.Scale().Px(theme.metrics.selectionItemRadius));
        const float padding = ui.Scale().Px(theme.metrics.selectionItemPadding);
        widgets::Caption(item.label, {min.x + padding, min.y}, {max.x - padding, max.y},
                         active ? theme.colors.onPrimary : theme.colors.muted);
        if (feedback.focusVisible)
            widgets::FocusOutline(ui, min, max, ui.Scale().Px(theme.metrics.selectionItemRadius));
    });
    return changed;
}
} // namespace violet_ui
