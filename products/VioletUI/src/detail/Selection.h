#pragma once
#include <algorithm>
#include <cmath>
#include <meldra/layout/Layout.h>
#include <span>
#include <stdexcept>
#include <string_view>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui::detail
{
// Only the concrete selection components use this value validation, never a model registry.
template <class Item> void ValidateSelectionItems(std::span<const Item> items)
{
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (!items[i].id || !*items[i].id)
            throw std::invalid_argument("Selection items need nonempty stable IDs");
        for (size_t j = 0; j < i; ++j)
            if (items[i].value == items[j].value || std::string_view(items[i].id) == items[j].id)
                throw std::invalid_argument("Selection item IDs and values must be unique");
    }
}
inline meldra::layout::Node ChoiceLayout(std::span<const ControlSize> sizes, float width, bool vertical,
                                           bool wrap, float gap)
{
    if (!std::isfinite(width) || width < 0 || !std::isfinite(gap) || gap < 0)
        throw std::invalid_argument("Choice layout requires finite nonnegative width and gap");
    using namespace meldra::layout;
    Node root;
    root.kind = vertical ? Kind::Column : Kind::Row;
    root.spec.wrap = !vertical && wrap;
    root.spec.gap = gap;
    root.spec.align = Align::Start;
    for (const auto &size : sizes)
    {
        Node child;
        child.spec.width =
            Dimension::Fixed(std::max(size.minimum.width, std::min(width, size.preferred.width)));
        child.spec.width.min = size.minimum.width;
        child.spec.height = Dimension::Fixed(size.preferred.height);
        root.children.push_back(child);
    }
    Arrange(root, {0, 0, width, Measure(root, width).height});
    return root;
}
} // namespace violet_ui::detail
