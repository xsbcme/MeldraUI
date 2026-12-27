#include "LayoutOperation.h"
#include <algorithm>
#include <cmath>
#include <meldra/layout/Grid.h>
#include <stdexcept>

namespace meldra::layout
{
GridLayout Grid(std::vector<Node> items, float availableWidth, const GridOptions &options)
{
    if (!std::isfinite(availableWidth) || availableWidth < 0 || !std::isfinite(options.minimumColumnWidth) ||
        options.minimumColumnWidth <= 0 || !std::isfinite(options.gap) || options.gap < 0 ||
        (options.mode != GridMode::Rows && options.mode != GridMode::Masonry))
        throw std::invalid_argument(
            "Grid needs a finite nonnegative width/gap and positive minimum column width");
    Validate(options.box);
    const auto content = ResolveBox({0, 0, availableWidth, 0}, options.box).content;
    const auto count = static_cast<std::size_t>(
        std::count_if(items.begin(), items.end(), [](const Node &item) { return item.visible; }));
    GridLayout result;
    result.root = Column(
        {}, {.width = Dimension::Fixed(std::max(0.f, availableWidth - options.box.margin.Horizontal())),
             .box = options.box,
             .gap = options.gap});
    detail::MeasurementContext context{result.root};
    if (count != 0)
    {
        // Bound by the item count before converting to an integer, including extreme finite widths.
        const double fitting = std::floor((double(content.width) + options.gap) /
                                          (double(options.minimumColumnWidth) + options.gap));
        result.columns = static_cast<std::size_t>(std::clamp(fitting, 1.0, double(count)));
        if (options.maximumColumns)
            result.columns = std::min(result.columns, options.maximumColumns);
        const float width = std::max(
            0.f, static_cast<float>((double(content.width) - double(options.gap) * (result.columns - 1)) /
                                    result.columns));
        if (options.mode == GridMode::Masonry)
        {
            result.root.kind = Kind::Row;
            result.root.spec.align = Align::Start;
            result.root.children.resize(result.columns);
            result.indices.resize(result.columns);
            for (auto &column : result.root.children)
            {
                column = Column({}, {.width = Dimension::Fixed(width), .gap = options.gap});
                column.spec.width.shrink = 0;
            }
        }
        std::vector<double> heights(result.columns);
        std::size_t visible = 0;
        for (std::size_t index = 0; index < items.size(); ++index)
        {
            auto &item = items[index];
            if (!item.visible)
                continue;
            item.spec.width.sizing = Sizing::Fixed;
            item.spec.width.value = std::max(0.f, width - item.spec.box.margin.Horizontal());
            item.spec.width.shrink = 0;
            item.spec.height.shrink = 0;
            std::size_t group = visible / result.columns;
            if (options.mode == GridMode::Masonry)
            {
                group = static_cast<std::size_t>(std::min_element(heights.begin(), heights.end()) -
                                                 heights.begin());
                heights[group] += (result.indices[group].empty() ? 0 : options.gap) +
                                  detail::Measure(item, width, context).height;
            }
            else if (visible % result.columns == 0)
            {
                auto row = Row({}, {.width = Dimension::Fixed(content.width), .gap = options.gap});
                row.spec.height.shrink = 0;
                result.root.children.push_back(std::move(row));
                result.indices.emplace_back();
            }
            result.indices[group].push_back(index);
            ++visible;
        }
    }
    // Assign once after grouping: exact reservations keep every measured node identity stable.
    for (std::size_t group = 0; group < result.indices.size(); ++group)
    {
        auto &children = result.root.children[group].children;
        children.reserve(result.indices[group].size());
        for (auto index : result.indices[group])
        {
            children.push_back(std::move(items[index]));
            detail::RelocateFixedRoot(items[index], children.back(), context);
        }
    }
    detail::ArrangeNaturalHeight(result.root, availableWidth, context);
    return result;
}
} // namespace meldra::layout
