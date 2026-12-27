#pragma once
#include <algorithm>
#include <cmath>
#include <meldra/layout/Layout.h>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>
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
    }
    // Tiny controls avoid allocation; larger lists validate each key in O(N log N).
    if (items.size() <= 16)
    {
        for (size_t i = 0; i < items.size(); ++i)
            for (size_t j = 0; j < i; ++j)
                if (items[i].value == items[j].value || std::string_view(items[i].id) == items[j].id)
                    throw std::invalid_argument("Selection item IDs and values must be unique");
        return;
    }
    std::vector<size_t> order(items.size());
    std::iota(order.begin(), order.end(), size_t{});
    const auto validate = [&](auto key) {
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return key(a) < key(b); });
        for (size_t i = 1; i < order.size(); ++i)
            if (key(order[i - 1]) == key(order[i]))
                throw std::invalid_argument("Selection item IDs and values must be unique");
    };
    validate([&](size_t i) { return items[i].value; });
    validate([&](size_t i) { return std::string_view(items[i].id); });
}
inline meldra::layout::Node ChoiceLayout(std::span<const ControlSize> sizes, float width, bool vertical,
                                         bool wrap, float gap,
                                         meldra::layout::Align align = meldra::layout::Align::Start)
{
    if (!std::isfinite(width) || width < 0 || !std::isfinite(gap) || gap < 0)
        throw std::invalid_argument("Choice layout requires finite nonnegative width and gap");
    using namespace meldra::layout;
    Node root;
    root.kind = vertical ? Kind::Column : Kind::Row;
    root.spec.wrap = !vertical && wrap;
    root.spec.gap = gap;
    root.spec.align = align;
    root.children.reserve(sizes.size());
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
