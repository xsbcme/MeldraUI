#include "TableModel.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>

namespace violet_ui
{
bool TableSelection::Contains(std::string_view key) const
{
    return std::find(keys.begin(), keys.end(), key) != keys.end();
}
void TableSelection::SelectOnly(std::string_view key)
{
    // Copy first: key may refer to an existing element in keys.
    auto owned = std::string(key);
    keys.assign(1, std::move(owned));
}
void TableSelection::SetSelected(std::string_view key, bool selected)
{
    if (selected)
    {
        if (!Contains(key))
            keys.emplace_back(key);
    }
    else
    {
        const auto owned = std::string(key);
        std::erase(keys, owned);
    }
}
void TableSelection::Clear()
{
    keys.clear();
}

namespace detail
{
void SetTableSelection(TableSelection &selection, std::span<const std::string> keys,
                       const std::vector<bool> &selectable, bool selected)
{
    std::unordered_set<std::string_view> lookup;
    if (selected)
    {
        lookup.reserve(selection.keys.size() + keys.size());
        for (const auto &key : selection.keys)
            lookup.insert(key);
        std::vector<std::string> additions;
        for (std::size_t i = 0; i < keys.size(); ++i)
            if (selectable[i] && lookup.insert(keys[i]).second)
                additions.push_back(keys[i]);
        // All views into selection have been consumed before its storage can move.
        selection.keys.reserve(selection.keys.size() + additions.size());
        for (auto &key : additions)
            selection.keys.push_back(std::move(key));
    }
    else
    {
        lookup.reserve(keys.size());
        for (std::size_t i = 0; i < keys.size(); ++i)
            if (selectable[i])
                lookup.insert(keys[i]);
        std::erase_if(selection.keys, [&](const auto &key) { return lookup.contains(key); });
    }
}
void ValidateTableDimension(float value)
{
    if (!std::isfinite(value) || value < 0 || value > 100000)
        throw std::invalid_argument("Table dimensions must be finite and in 0..100000 LU");
}
std::vector<float> ResolveTableColumns(std::span<const TableColumnView> columns, float availableWidth)
{
    ValidateTableDimension(availableWidth);
    std::unordered_set<std::string_view> ids;
    std::vector<float> widths;
    std::vector<std::size_t> automatic;
    double occupied = 0;
    for (std::size_t i = 0; i < columns.size(); ++i)
    {
        const auto &column = columns[i];
        if (column.verticalAlign != TableVerticalAlign::Top &&
            column.verticalAlign != TableVerticalAlign::Center &&
            column.verticalAlign != TableVerticalAlign::Bottom)
            throw std::invalid_argument("Unknown Table vertical alignment");
        if (!column.id || !*column.id || !ids.insert(column.id).second)
            throw std::invalid_argument("Table column IDs must be nonempty and unique");
        ValidateTableDimension(column.minWidth);
        const float maximum = column.maxWidth.value_or(100000.f);
        ValidateTableDimension(maximum);
        if (maximum < column.minWidth || !std::isfinite(column.weight) || column.weight <= 0)
            throw std::invalid_argument("Table columns require maxWidth >= minWidth and positive weight");
        if (column.width)
            ValidateTableDimension(*column.width);
        if (column.pin != TableColumnPin::None && !column.width)
            throw std::invalid_argument("Pinned Table columns require an explicit width");
        if (column.pin != TableColumnPin::None && column.pin != TableColumnPin::Left &&
            column.pin != TableColumnPin::Right)
            throw std::invalid_argument("Unknown Table column pin position");
        widths.push_back(column.width ? std::clamp(*column.width, column.minWidth, maximum)
                                      : column.minWidth);
        occupied += widths.back();
        if (!column.width && widths.back() < maximum)
            automatic.push_back(i);
    }
    double remaining = std::max(0., static_cast<double>(availableWidth) - occupied);
    while (!automatic.empty() && remaining > .001)
    {
        double weights = 0;
        for (auto i : automatic)
            weights += columns[i].weight;
        double allocated = 0;
        for (auto i : automatic)
        {
            const double capacity = columns[i].maxWidth.value_or(100000.f) - widths[i];
            const float extra =
                static_cast<float>(std::min(capacity, remaining * columns[i].weight / weights));
            widths[i] += extra;
            allocated += extra;
        }
        remaining -= allocated;
        std::erase_if(automatic,
                      [&](auto i) { return widths[i] >= columns[i].maxWidth.value_or(100000.f) - .001f; });
        if (allocated < .001)
            break;
    }
    return widths;
}
} // namespace detail
} // namespace violet_ui
