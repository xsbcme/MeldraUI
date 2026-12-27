#include "components/detail/TableModel.h"
#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <meldra/detail/Grid.h>
#include <meldra/detail/Ui.h>
#include <meldra/layout/Layout.h>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <violet_ui/Layout.h>
#include <violet_ui/components/Empty.h>
#include <violet_ui/components/Loading.h>
#include <violet_ui/components/Table.h>
#include <violet_ui/widgets/Checkbox.h>
#include <violet_ui/widgets/Radio.h>

namespace violet_ui::detail
{
namespace
{
namespace flow = meldra::ui::flow;
namespace grid = meldra::ui::grid;
namespace l = meldra::layout;

class WindowPaddingScope
{
  public:
    WindowPaddingScope()
    {
        meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, meldra::Vec2{});
    }
    ~WindowPaddingScope()
    {
        meldra::ui::appearance::Pop();
    }
    WindowPaddingScope(const WindowPaddingScope &) = delete;
    WindowPaddingScope &operator=(const WindowPaddingScope &) = delete;
};
using GridScope = grid::Scope;
float Extent(float specified, float available, float minimum, std::optional<float> maximum)
{
    ValidateTableDimension(specified);
    ValidateTableDimension(minimum);
    if (maximum)
    {
        ValidateTableDimension(*maximum);
        if (*maximum < minimum)
            throw std::invalid_argument("Table maximum extent must be >= minimum extent");
    }
    return std::clamp(specified == 0 ? std::max(0.f, available) : specified, minimum,
                      maximum.value_or(100000.f));
}
void ValidateOptions(const TableOptions &options)
{
    if (options.selectionMode != TableSelectionMode::None &&
        options.selectionMode != TableSelectionMode::Single &&
        options.selectionMode != TableSelectionMode::Multiple)
        throw std::invalid_argument("Unknown Table selection mode");
    for (auto height : {options.rowHeight, options.headerHeight})
        if (height)
        {
            ValidateTableDimension(*height);
            if (*height == 0)
                throw std::invalid_argument("Table row and header heights must be positive");
        }
}
bool VisibleSize(Context &ui, const l::Rect &rect)
{
    return ui.Scale().Px(rect.width) >= 4 && ui.Scale().Px(rect.height) >= 4;
}
void Position(Context &ui, meldra::Vec2 origin, const l::Rect &rect)
{
    flow::Cursor({origin.x + ui.Scale().Px(rect.x), origin.y + ui.Scale().Px(rect.y)});
}
void DrawCenteredContent(Context &ui, float width, float height, float contentHeight,
                         const std::function<void()> &content)
{
    l::Node root;
    root.kind = l::Kind::Column;
    root.spec.justify = l::Justify::Center;
    l::Node child;
    child.preferred = {width, std::clamp(contentHeight, 0.f, height)};
    root.children.push_back(std::move(child));
    l::Arrange(root, {0, 0, width, height});
    DrawLayout(ui, root, [&](std::size_t, const l::Rect &, meldra::Vec2) { content(); });
}
void DrawSlot(Context &ui, const char *id, const TableSlot &slot, const l::Rect &rect, meldra::Vec2 origin,
              float &measured)
{
    if (!slot.content || !VisibleSize(ui, rect))
        return;
    Position(ui, origin, rect);
    flow::NextScroll({0, 0});
    meldra::containers::ChildContainer area(UiAccess::Containers(ui), id, {rect.width, rect.height},
                                            ui.Scale(), {false, false, false, false});
    if (!area)
        return;
    {
        GroupScope group;
        slot.content(rect.width);
    }
    measured = std::max(0.f, ui.Scale().Lu(flow::ItemSize().y));
}
template <class Content> void Cell(Context &ui, float width, float height, Content &&content)
{
    const auto &m = style::Get(ui).metrics;
    const auto origin = flow::Cursor();
    const float inset = std::min(m.tablePaddingX, width / 2);
    const float contentWidth = std::max(0.f, width - 2 * inset);
    const float contentHeight = std::max(0.f, height - 2 * m.tablePaddingY);
    flow::Cursor({origin.x + ui.Scale().Px(inset), origin.y + ui.Scale().Px(m.tablePaddingY)});
    // Auto-sized controls must see the same content box as the explicit callback arguments.
    flow::AllocationScope allocation(ui.Scale().Px(contentWidth, contentHeight));
    content(contentWidth, contentHeight);
}
float VerticalOffset(float height, float contentHeight, TableVerticalAlign align)
{
    const float remaining = std::max(0.f, height - contentHeight);
    return align == TableVerticalAlign::Bottom   ? remaining
           : align == TableVerticalAlign::Center ? remaining / 2
                                                 : 0.f;
}
void AlignedContent(Context &ui, float width, float height, TableVerticalAlign align,
                    const std::function<float()> &measure, const std::function<void()> &content)
{
    const auto key = flow::Id("##TableContentHeight");
    const auto &s = ui.Scale();
    float naturalHeight = height;
    if (measure)
    {
        naturalHeight = measure();
        ValidateTableDimension(naturalHeight);
    }
    else
    {
        const auto &cache = UiAccess::Get(ui).tableCellHeights_;
        const auto found = cache.find(key);
        if (found != cache.end() && found->second.width == width && found->second.scale == s.Factor())
            naturalHeight = found->second.height;
    }
    const auto origin = flow::Cursor();
    flow::Cursor({origin.x, origin.y + s.Px(VerticalOffset(height, naturalHeight, align))});
    {
        GroupScope group;
        content();
    }
    const float actualHeight = std::max(0.f, s.Lu(flow::ItemSize().y));
    // Callbacks may submit nested tables and rehash the cache. Retain no references across them.
    UiAccess::RememberTableCellHeight(ui, key, actualHeight, width, s.Factor(),
                                      meldra::ui::session::FrameIndex());
}
void BodyCell(Context &ui, const TableColumnView &column, const TableCellContext &cell,
              std::optional<float> measured = {})
{
    if (!column.customCell)
    {
        column.cell(cell);
        return;
    }
    AlignedContent(ui, cell.width, cell.height, column.verticalAlign,
                   measured             ? std::function<float()>([&] { return *measured; })
                   : column.cellMeasure ? std::function<float()>([&] { return column.cellMeasure(cell); })
                                        : std::function<float()>{},
                   [&] { column.cell(cell); });
}
void HeadingCell(Context &ui, const TableColumnView &column, float width, float height)
{
    if (column.header)
        AlignedContent(ui, width, height, column.verticalAlign,
                       column.headerMeasure
                           ? std::function<float()>([&] { return column.headerMeasure(width); })
                           : std::function<float()>{},
                       [&] { column.header(width, height); });
    else
        DrawTableText(ui, column.title, width, height, TextTone::Muted, column.align, TextSize::Small,
                      column.verticalAlign);
}
struct Columns
{
    std::vector<float> widths, native;
    std::vector<std::size_t> visible, leftPinned, rightPinned;
    float selection = 0, total = 0, leftPinnedWidth = 0, rightPinnedWidth = 0;
    bool pinsEnabled = false;
};
Columns Allocate(Context &ui, std::span<const TableColumnView> columns, float width,
                 TableSelectionMode selection)
{
    Columns result;
    const auto &m = style::Get(ui).metrics;
    result.selection = selection != TableSelectionMode::None ? m.choiceBox + 2 * m.tablePaddingX : 0;
    result.widths = ResolveTableColumns(columns, std::max(0.f, width - result.selection));
    if (result.selection > 0)
        result.native.push_back(ui.Scale().Px(result.selection));
    for (std::size_t i = 0; i < result.widths.size(); ++i)
        if (ui.Scale().Px(result.widths[i]) >= 1)
        {
            result.visible.push_back(i);
            result.native.push_back(ui.Scale().Px(result.widths[i]));
            if (columns[i].pin == TableColumnPin::Left)
            {
                result.leftPinned.push_back(i);
                result.leftPinnedWidth += result.widths[i];
            }
            else if (columns[i].pin == TableColumnPin::Right)
            {
                result.rightPinned.push_back(i);
                result.rightPinnedWidth += result.widths[i];
            }
        }
    // A pin that covers the entire center makes the covered columns impossible to reach.
    // Fall back to the original scrollable order until the viewport can fit both edges.
    result.pinsEnabled = result.selection + result.leftPinnedWidth + result.rightPinnedWidth < width;
    if (!result.pinsEnabled)
    {
        result.leftPinned.clear();
        result.rightPinned.clear();
        result.leftPinnedWidth = result.rightPinnedWidth = 0;
    }
    result.total = result.selection + std::accumulate(result.widths.begin(), result.widths.end(), 0.f);
    return result;
}
void ChangeSelection(TableSelection &selection, std::string_view key, const TableOptions &options)
{
    if (options.selectionMode == TableSelectionMode::Single)
    {
        if (options.allowDeselect && selection.Contains(key))
            selection.Clear();
        else
            selection.SelectOnly(key);
    }
    else if (options.selectionMode == TableSelectionMode::Multiple)
        selection.SetSelected(key, !selection.Contains(key));
}

// The index borrows only from the reserved owning keys, whose addresses survive a move.
// Keep row validation separate from the rendering scope and its larger callback captures.
struct RowData
{
    std::vector<std::string> keys;
    std::vector<bool> eligibility;
    std::unordered_map<std::string_view, std::size_t> index;
    RowData() = default;
    RowData(const RowData &) = delete;
    RowData(RowData &&) = default;
};
RowData ReadRows(std::size_t count, const std::function<std::string_view(std::size_t)> &rowKey,
                 const std::function<bool(std::size_t)> &selectable)
{
    RowData rows;
    rows.index.reserve(count);
    rows.keys.reserve(count);
    rows.eligibility.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        rows.keys.emplace_back(rowKey(i));
        if (rows.keys.back().empty() || !rows.index.emplace(rows.keys.back(), i).second)
            throw std::invalid_argument("Table row keys must be nonempty and unique");
        rows.eligibility.push_back(selectable(i));
    }
    return rows;
}
// One invocation owns its presentation snapshot. Callback writes remain caller state and
// become visible on the next invocation; table-owned interactions explicitly refresh it.
class SelectionQuery
{
  public:
    SelectionQuery(TableSelection &selection, std::size_t count,
                   const std::unordered_map<std::string_view, std::size_t> &rows)
        : selection_(selection), rows_(rows), selected_(count)
    {
        Refresh();
    }
    void Refresh()
    {
        std::fill(selected_.begin(), selected_.end(), false);
        if (selected_.empty())
            return;
        for (const auto &key : selection_.keys)
            if (const auto found = rows_.find(key); found != rows_.end())
                selected_[found->second] = true;
    }
    bool Contains(std::size_t row) const
    {
        return selected_[row];
    }
    std::size_t CountEligible(const std::vector<bool> &selectable) const
    {
        std::size_t chosen = 0;
        for (std::size_t row = 0; row < selected_.size(); ++row)
            chosen += selected_[row] && selectable[row];
        return chosen;
    }

  private:
    TableSelection &selection_;
    const std::unordered_map<std::string_view, std::size_t> &rows_;
    std::vector<bool> selected_;
};
struct RowGeometry
{
    bool exact = true;
    std::vector<float> heights, offsets;
    std::vector<std::vector<float>> cells;
    float Height(std::size_t row, float minimum) const
    {
        return heights.empty() ? minimum : heights[row];
    }
    std::optional<float> CellHeight(std::size_t row, std::size_t column) const
    {
        return cells.empty() || cells[column].empty() ? std::nullopt : std::optional{cells[column][row]};
    }
    void Visit(std::size_t count, float minimumPx, const std::function<void(std::size_t)> &draw) const
    {
        if (offsets.empty())
            grid::VisitRows(count, exact ? minimumPx : 0, draw);
        else
            grid::VisitRows(offsets, draw);
    }
};
RowGeometry MeasureRows(Context &ui, std::span<const TableColumnView> columns, const Columns &allocated,
                        std::span<const std::string> keys, float minimum, TableSelectionMode selectionMode,
                        const SelectionQuery &selection)
{
    RowGeometry result;
    bool custom = false;
    for (auto i : allocated.visible)
        if (columns[i].customCell)
        {
            custom = true;
            if (!columns[i].cellMeasure)
            {
                result.exact = false;
                return result;
            }
        }
    if (!custom || keys.empty())
        return result;
    const auto &m = style::Get(ui).metrics;
    result.heights.assign(keys.size(), minimum);
    result.cells.resize(columns.size());
    for (auto i : allocated.visible)
    {
        const auto &column = columns[i];
        if (!column.customCell)
            continue;
        auto &measures = result.cells[i];
        measures.reserve(keys.size());
        const float width =
            std::max(0.f, allocated.widths[i] - 2 * std::min(m.tablePaddingX, allocated.widths[i] / 2));
        for (std::size_t row = 0; row < keys.size(); ++row)
        {
            const float height =
                column.cellMeasure({row, keys[row], width, std::max(0.f, minimum - 2 * m.tablePaddingY),
                                    selectionMode != TableSelectionMode::None && selection.Contains(row)});
            ValidateTableDimension(height);
            measures.push_back(height);
            result.heights[row] = std::max(result.heights[row], height + 2 * m.tablePaddingY);
        }
    }
    result.offsets.reserve(keys.size() + 1);
    result.offsets.push_back(0);
    double total = 0;
    for (float height : result.heights)
    {
        total += ui.Scale().Px(height);
        const float offset = static_cast<float>(total);
        if (!std::isfinite(offset) || offset <= result.offsets.back())
            throw std::invalid_argument("Table measured rows exceed finite pixel geometry");
        result.offsets.push_back(offset);
    }
    return result;
}

void Rows(Context &ui, std::span<const TableColumnView> columns, const Columns &allocated,
          std::span<const std::string> keys, const std::vector<bool> &selectable, TableSelection &selection,
          const TableOptions &options, TableResult &result, float minimum, SelectionQuery &query,
          const RowGeometry &geometry)
{
    const auto &s = ui.Scale();
    const auto &theme = style::Get(ui);
    GridScope table("rows", s.Px(allocated.total), allocated.native);
    if (!table)
        return;
    geometry.Visit(keys.size(), s.Px(minimum), [&](std::size_t row) {
        const float height = geometry.Height(row, minimum);
        grid::NextRow(s.Px(height));
        grid::Column(0);
        const auto rowOrigin = flow::Cursor();
        IdScope rowId(ui, keys[row].c_str());
        const bool selectionEnabled = options.selectionMode != TableSelectionMode::None;
        const bool selected = selectionEnabled && query.Contains(row);
        bool hovered = false, focus = false;
        if (options.selectOnRowClick)
        {
            DisabledScope policy(!selectable[row]);
            const bool activated = grid::SelectRow("##row", selected, s.Px(height));
            hovered = meldra::ui::interaction::Hovered();
            focus = meldra::ui::interaction::FocusVisible(ui.Runtime());
            if (activated)
            {
                result.rowActivated = keys[row];
                ChangeSelection(selection, keys[row], options);
                query.Refresh();
            }
            flow::Cursor(rowOrigin);
        }
        const bool nowSelected = selectionEnabled && query.Contains(row);
        auto background = nowSelected ? theme.colors.selected : theme.colors.card;
        if (!nowSelected && options.striped && row % 2)
            background = style::Mix(theme.colors.card, theme.colors.element, .5f);
        if (hovered)
            background = nowSelected ? theme.colors.selectedHovered : theme.colors.hovered;
        grid::RowBackground(style::Color(background));
        int index = 0;
        if (allocated.selection > 0)
        {
            grid::Column(index++);
            Cell(ui, allocated.selection, height, [&](float width, float) {
                const bool selected = query.Contains(row);
                if (options.selectionMode == TableSelectionMode::Single)
                {
                    if (Radio(ui, "selection", "", selected, {.disabled = !selectable[row], .width = width}))
                    {
                        selection.SelectOnly(keys[row]);
                        query.Refresh();
                    }
                }
                else
                {
                    bool checked = selected;
                    if (Checkbox(ui, "selection", "", checked,
                                 {.disabled = !selectable[row], .width = width}))
                    {
                        selection.SetSelected(keys[row], checked);
                        query.Refresh();
                    }
                }
            });
        }
        for (auto i : allocated.visible)
        {
            if (!grid::Column(index++))
                continue;
            const auto &column = columns[i];
            if (allocated.pinsEnabled && column.pin != TableColumnPin::None)
                continue;
            IdScope columnId(ui, column.id);
            Cell(ui, allocated.widths[i], height, [&](float width, float contentHeight) {
                BodyCell(ui, column,
                         {row, keys[row], width, contentHeight, selectionEnabled && query.Contains(row)},
                         geometry.CellHeight(row, i));
            });
        }
        if (focus || theme.metrics.borderWidth > 0)
        {
            const auto rect = grid::RowBounds();
            grid::PaintRow(ui.Runtime(), [&](meldra::graphics::Canvas &draw) {
                if (theme.metrics.borderWidth > 0)
                    draw.AddLine({rect.x, rect.y + rect.height}, {rect.x + rect.width, rect.y + rect.height},
                                 style::Color(theme.colors.border), s.Px(theme.metrics.borderWidth));
                if (focus)
                    widgets::FocusOutline(ui, {rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height},
                                          0);
            });
        }
    });
}
void Header(Context &ui, std::span<const TableColumnView> columns, const Columns &allocated,
            std::span<const std::string> keys, const std::vector<bool> &selectable, TableSelection &selection,
            TableSelectionMode selectionMode, float height, float horizontalOffset, SelectionQuery &query)
{
    const auto &s = ui.Scale();
    const auto &t = style::Get(ui);
    const auto origin = flow::Cursor();
    flow::Cursor({origin.x - s.Px(horizontalOffset), origin.y});
    GridScope header("headings", s.Px(allocated.total), allocated.native);
    if (!header)
        return;
    grid::NextRow(s.Px(height));
    grid::RowBackground(style::Color(t.colors.element));
    int index = 0;
    if (allocated.selection > 0)
    {
        grid::Column(index++);
        if (selectionMode == TableSelectionMode::Multiple)
        {
            const auto eligible =
                static_cast<std::size_t>(std::count(selectable.begin(), selectable.end(), true));
            const auto chosen = query.CountEligible(selectable);
            Cell(ui, allocated.selection, height, [&](float width, float) {
                bool all = eligible > 0 && chosen == eligible;
                if (Checkbox(
                        ui, "select-all", "", all,
                        {.disabled = eligible == 0, .indeterminate = chosen > 0 && !all, .width = width}))
                {
                    SetTableSelection(selection, keys, selectable, all);
                    query.Refresh();
                }
            });
        }
    }
    for (auto i : allocated.visible)
    {
        if (!grid::Column(index++))
            continue;
        const auto &column = columns[i];
        if (allocated.pinsEnabled && column.pin != TableColumnPin::None)
            continue;
        IdScope columnId(ui, column.id);
        Cell(ui, allocated.widths[i], height,
             [&](float width, float contentHeight) { HeadingCell(ui, column, width, contentHeight); });
    }
}
void PinnedHeader(Context &ui, std::span<const TableColumnView> columns, const Columns &allocated,
                  std::span<const std::size_t> pinned, float x, float y, float height, const char *id)
{
    if (pinned.empty())
        return;
    const auto &s = ui.Scale();
    const float width =
        pinned.empty() ? 0.f
                       : std::accumulate(pinned.begin(), pinned.end(), 0.f, [&](float total, std::size_t i) {
                             return total + allocated.widths[i];
                         });
    flow::Cursor({x, y});
    meldra::containers::ChildContainer area(UiAccess::Containers(ui), id, {width, height}, s,
                                            {false, false, false, false});
    if (!area)
        return;
    std::vector<float> native;
    native.reserve(pinned.size());
    for (auto i : pinned)
        native.push_back(s.Px(allocated.widths[i]));
    GridScope grid(id, s.Px(width), native);
    if (!grid)
        return;
    grid::NextRow(s.Px(height));
    grid::RowBackground(style::Color(style::Get(ui).colors.element));
    for (std::size_t columnIndex = 0; columnIndex < pinned.size(); ++columnIndex)
    {
        const auto i = pinned[columnIndex];
        if (!grid::Column(static_cast<int>(columnIndex)))
            continue;
        const auto &column = columns[i];
        IdScope columnId(ui, column.id);
        Cell(ui, allocated.widths[i], height,
             [&](float cellWidth, float cellHeight) { HeadingCell(ui, column, cellWidth, cellHeight); });
    }
}

void PinnedRows(Context &ui, std::span<const TableColumnView> columns, const Columns &allocated,
                std::span<const std::size_t> pinned, std::span<const std::string> keys,
                const TableOptions &options, float x, float y, float width, float height, float rowHeight,
                float contentY, const char *id, SelectionQuery &query, const RowGeometry &geometry)
{
    if (pinned.empty() || keys.empty())
        return;
    const auto &s = ui.Scale();
    const auto &theme = style::Get(ui);
    // Keep the clip stationary. Only the grid inside follows the body's scrolled origin.
    flow::Cursor({x, y});
    flow::NextScroll({0, 0});
    meldra::containers::ChildContainer area(UiAccess::Containers(ui), id, {width, height}, s,
                                            {false, false, false, false});
    if (!area)
        return;
    std::vector<float> native;
    native.reserve(pinned.size());
    for (auto i : pinned)
        native.push_back(s.Px(allocated.widths[i]));
    flow::Cursor({flow::Cursor().x, contentY});
    GridScope table(id, s.Px(width), native);
    if (!table)
        return;
    geometry.Visit(keys.size(), s.Px(rowHeight), [&](std::size_t row) {
        const float height = geometry.Height(row, rowHeight);
        grid::NextRow(s.Px(height));
        const bool selected = options.selectionMode != TableSelectionMode::None && query.Contains(row);
        auto background = selected ? theme.colors.selected : theme.colors.card;
        if (!selected && options.striped && row % 2)
            background = style::Mix(theme.colors.card, theme.colors.element, .5f);
        grid::RowBackground(style::Color(background));
        for (std::size_t columnIndex = 0; columnIndex < pinned.size(); ++columnIndex)
        {
            if (!grid::Column(static_cast<int>(columnIndex)))
                continue;
            const auto i = pinned[columnIndex];
            const auto &column = columns[i];
            IdScope rowId(ui, keys[row].c_str());
            IdScope columnId(ui, column.id);
            Cell(ui, allocated.widths[i], height, [&](float cellWidth, float cellHeight) {
                BodyCell(ui, column, {row, keys[row], cellWidth, cellHeight, selected},
                         geometry.CellHeight(row, i));
            });
        }
        if (theme.metrics.borderWidth > 0)
        {
            const auto bounds = grid::RowBounds();
            grid::PaintRow(ui.Runtime(), [&](meldra::graphics::Canvas &draw) {
                draw.AddLine({bounds.x, bounds.y + bounds.height},
                             {bounds.x + bounds.width, bounds.y + bounds.height},
                             style::Color(theme.colors.border), s.Px(theme.metrics.borderWidth));
            });
        }
    });
}

} // namespace

void DrawTableText(Context &ui, std::string_view text, float width, float height, TextTone tone,
                   TextAlign align, TextSize size, TableVerticalAlign verticalAlign)
{
    const TextOptions options{.tone = tone,
                              .layout = TextLayout::Ellipsis,
                              .width = width,
                              .widthMode = TextWidthMode::Fixed,
                              .size = size,
                              .align = align};
    // Ellipsis is always one line. Alignment only needs its font height, not a second truncation.
    const auto lineHeight = MeasureText(ui, {}, {.size = size}).minimum.height;
    const auto origin = flow::Cursor();
    flow::Cursor({origin.x, origin.y + ui.Scale().Px(VerticalOffset(height, lineHeight, verticalAlign))});
    Text(ui, text, options);
}

TableResult DrawTable(Context &ui, const char *id, std::span<const TableColumnView> columns,
                      std::size_t rowCount, const std::function<std::string_view(std::size_t)> &rowKey,
                      const std::function<bool(std::size_t)> &selectable, TableSelection &selection,
                      const TableSlots &slots, const TableOptions &options)
{
    ValidateOptions(options);
    if (columns.empty() || columns.size() + (options.selectionMode != TableSelectionMode::None) > 511)
        throw std::invalid_argument("Table requires 1..511 columns including the selection column");
    const auto &s = ui.Scale();
    const auto &t = style::Get(ui);
    const auto available = flow::Available();
    const float width = Extent(options.width, s.Lu(available.x), options.minWidth, options.maxWidth);
    const float height = Extent(options.height, s.Lu(available.y), options.minHeight, options.maxHeight);
    const auto rows = ReadRows(rowCount, rowKey, selectable);
    const auto &keys = rows.keys;
    const auto &eligibility = rows.eligibility;
    const auto &unique = rows.index;
    const float padding = t.metrics.cardPadding;
    const float contentWidth = std::max(0.f, width - 2 * padding);
    auto allocated = Allocate(ui, columns, contentWidth, options.selectionMode);
    const float minimumContent =
        std::max({t.metrics.buttonHeight, MeasureCheckbox(ui, "").preferred.height, s.Lu(flow::TextHeight()),
                  MeasureText(ui, "M", {.size = TextSize::Body}).preferred.height});
    const float rowHeight = std::max(options.rowHeight.value_or(t.metrics.tableRowHeight),
                                     minimumContent + 2 * t.metrics.tablePaddingY);
    const float headerHeight = std::max(options.headerHeight.value_or(t.metrics.tableHeaderHeight),
                                        minimumContent + 2 * t.metrics.tablePaddingY);
    IdScope identity(ui, id);
    const auto stateId = flow::Id("regions");
    auto state = UiAccess::Get(ui).tableRegions_[stateId];
    if (state.scale != s.Factor())
        state.heights = {};
    const bool splitFooter =
        static_cast<bool>(slots.footerStart.content) || static_cast<bool>(slots.footerEnd.content);
    if (splitFooter && slots.footer.content)
        throw std::invalid_argument("Table full-width footer cannot be combined with split footer slots");
    if (options.footerStartWidth)
        ValidateTableDimension(*options.footerStartWidth);
    const float startWidth =
        slots.footerStart.content ? std::min(options.footerStartWidth.value_or(160.f), contentWidth) : 0.f;
    const std::array<float, 5> slotWidths{contentWidth, contentWidth, contentWidth, startWidth,
                                          contentWidth - startWidth};
    const std::array<const TableSlot *, 5> slotList{&slots.filters, &slots.toolbar, &slots.footer,
                                                    &slots.footerStart, &slots.footerEnd};
    std::array<float, 5> slotHeights{};
    for (std::size_t i = 0; i < slotList.size(); ++i)
    {
        const auto &slot = *slotList[i];
        if (slot.height)
            ValidateTableDimension(*slot.height);
        if (slot.content && slotWidths[i] > 0)
        {
            slotHeights[i] = slot.height    ? *slot.height
                             : slot.measure ? slot.measure(slotWidths[i])
                                            : std::max(state.heights[i], t.metrics.control);
            ValidateTableDimension(slotHeights[i]);
        }
    }
    TableResult result;
    if (s.Px(width) < 4 || s.Px(height) < 4)
    {
        flow::Reserve(s.Px(width, height));
        return result;
    }
    const auto previousSelection = selection.keys;
    SelectionQuery query(selection, options.selectionMode == TableSelectionMode::None ? 0 : keys.size(),
                         unique);
    DisabledScope disabled(options.disabled);
    // Layout owns the outer insets. Keep the caller's item spacing for every nested slot.
    WindowPaddingScope windowPadding;
    flow::NextScroll({0, 0});
    meldra::containers::ChildContainer shell(UiAccess::Containers(ui), "table", {width, height}, s,
                                             {false, false, false, false});
    style::DrawSurface(ui, shell.Snapshot(), t.colors.card, s.Px(t.metrics.cardRadius));
    if (!shell)
        return result;
    const auto point = shell.Snapshot().geometry.localToScreen.origin;
    const meldra::Vec2 origin{point.x, point.y};
    l::Node root;
    root.kind = l::Kind::Column;
    root.spec.box.padding = l::Insets::Uniform(padding);
    root.spec.gap = t.metrics.tableSectionGap;
    root.children.resize(4);
    for (std::size_t i = 0; i < 2; ++i)
    {
        root.children[i].visible = static_cast<bool>(slotList[i]->content) && slotHeights[i] > 0;
        root.children[i].spec.height = l::Dimension::Fixed(slotHeights[i]);
    }
    root.children[3].visible =
        slots.footer.content ? slotHeights[2] > 0 : (slotHeights[3] > 0 || slotHeights[4] > 0);
    auto &footerNode = root.children[3];
    footerNode.spec.height =
        l::Dimension::Fixed(slots.footer.content ? slotHeights[2] : std::max(slotHeights[3], slotHeights[4]));
    if (splitFooter)
    {
        footerNode.kind = l::Kind::Row;
        footerNode.children.resize(2);
        footerNode.children[0].visible = static_cast<bool>(slots.footerStart.content);
        footerNode.children[0].spec.width = l::Dimension::Fixed(startWidth);
        footerNode.children[0].spec.height = l::Dimension::Fill(1, 0);
        footerNode.children[1].visible = static_cast<bool>(slots.footerEnd.content);
        footerNode.children[1].spec.width = l::Dimension::Fill(1, 0);
        footerNode.children[1].spec.height = l::Dimension::Fill(1, 0);
    }
    auto &gridNode = root.children[2];
    gridNode.kind = l::Kind::Column;
    gridNode.spec.height = l::Dimension::Fill(1, 0);
    gridNode.children.resize(2);
    gridNode.children[0].visible = options.showHeader;
    gridNode.children[0].spec.height = l::Dimension::Fixed(headerHeight);
    gridNode.children[1].spec.height = l::Dimension::Fill(1, 0);
    l::Arrange(root, {0, 0, width, height});
    DrawSlot(ui, "filters", slots.filters, root.children[0].box.border, origin, state.heights[0]);
    DrawSlot(ui, "toolbar", slots.toolbar, root.children[1].box.border, origin, state.heights[1]);
    const auto body = gridNode.children[1].box.border;
    if (VisibleSize(ui, body))
    {
        Position(ui, origin, body);
        result.scroll =
            Scrollbar(
                ui, "body", {body.width, body.height},
                [&] {
                    const auto available = flow::Available();
                    const float viewportWidth = std::max(0.f, s.Lu(available.x));
                    const float viewportHeight = std::max(0.f, s.Lu(available.y));
                    allocated = Allocate(ui, columns, viewportWidth, options.selectionMode);
                    if (options.loading || keys.empty())
                    {
                        const auto &custom = options.loading ? slots.loading : slots.empty;
                        const auto &measure = options.loading ? slots.loadingMeasure : slots.emptyMeasure;
                        const float contentHeight =
                            measure ? std::max(0.f, measure(viewportWidth))
                            : !custom && !options.loading
                                ? MeasureEmpty(ui, viewportWidth,
                                               {.description = options.emptyText, .width = viewportWidth})
                                      .preferred.height
                                : viewportHeight;
                        DrawCenteredContent(ui, viewportWidth, viewportHeight, contentHeight, [&] {
                            if (custom)
                                custom({viewportWidth, viewportHeight});
                            else if (options.loading)
                                Loading(ui, "loading", {viewportWidth, viewportHeight}, true, [] {},
                                        {.text = options.loadingText});
                            else
                                Empty(ui, "empty",
                                      {.description = options.emptyText, .width = viewportWidth});
                        });
                    }
                    else if (!allocated.native.empty())
                    {
                        const auto content = flow::Cursor();
                        const auto viewport = flow::SurfaceOrigin();
                        const auto geometry = MeasureRows(ui, columns, allocated, keys, rowHeight,
                                                          options.selectionMode, query);
                        Rows(ui, columns, allocated, keys, eligibility, selection, options, result, rowHeight,
                             query, geometry);
                        if (allocated.leftPinned.empty() && allocated.rightPinned.empty())
                            return;
                        // Pins share the body's wheel routing and clip, but not its measured extent.
                        flow::OverlayExtentScope overlay;
                        const float leftX = std::max(viewport.x, content.x + s.Px(allocated.selection));
                        const float rightX = viewport.x + s.Px(viewportWidth - allocated.rightPinnedWidth);
                        if (!allocated.leftPinned.empty())
                            PinnedRows(ui, columns, allocated, allocated.leftPinned, keys, options, leftX,
                                       viewport.y, allocated.leftPinnedWidth, viewportHeight, rowHeight,
                                       content.y, "left-pinned-rows", query, geometry);
                        if (!allocated.rightPinned.empty())
                            PinnedRows(ui, columns, allocated, allocated.rightPinned, keys, options, rightX,
                                       viewport.y, allocated.rightPinnedWidth, viewportHeight, rowHeight,
                                       content.y, "right-pinned-rows", query, geometry);
                    }
                },
                {.horizontal = true})
                .metrics;
    }
    auto header = gridNode.children[0].box.border;
    if (VisibleSize(ui, body))
        header.width = result.scroll.viewport.width;
    if (options.showHeader && VisibleSize(ui, header) && !allocated.native.empty())
    {
        Position(ui, origin, header);
        flow::NextScroll({0, 0});
        meldra::containers::ChildContainer area(UiAccess::Containers(ui), "header",
                                                {header.width, header.height}, s,
                                                {false, false, false, false});
        if (area)
        {
            style::DrawSurface(ui, area.Snapshot(), t.colors.element, 0);
            DisabledScope loading(options.loading);
            Header(ui, columns, allocated, keys, eligibility, selection, options.selectionMode, headerHeight,
                   result.scroll.offset.x, query);
        }
        const float headerX = origin.x + s.Px(header.x);
        const float headerY = origin.y + s.Px(header.y);
        const float leftX = headerX + s.Px(std::max(0.f, allocated.selection - result.scroll.offset.x));
        const float rightX = headerX + s.Px(header.width - allocated.rightPinnedWidth);
        if (!allocated.leftPinned.empty())
            PinnedHeader(ui, columns, allocated, allocated.leftPinned, leftX, headerY, header.height,
                         "left-pinned-header");
        if (!allocated.rightPinned.empty())
            PinnedHeader(ui, columns, allocated, allocated.rightPinned, rightX, headerY, header.height,
                         "right-pinned-header");
    }
    if (slots.footer.content)
        DrawSlot(ui, "footer", slots.footer, footerNode.box.border, origin, state.heights[2]);
    else if (splitFooter)
    {
        DrawSlot(ui, "footer-start", slots.footerStart, footerNode.children[0].box.border, origin,
                 state.heights[3]);
        DrawSlot(ui, "footer-end", slots.footerEnd, footerNode.children[1].box.border, origin,
                 state.heights[4]);
    }
    state.scale = s.Factor();
    state.lastFrame = meldra::ui::session::FrameIndex();
    // Nested tables can rehash the instance cache during any content callback.
    UiAccess::Get(ui).tableRegions_.insert_or_assign(stateId, state);
    result.selectionChanged = previousSelection != selection.keys;
    flow::Cursor(origin);
    flow::Reserve(s.Px(width, height));
    return result;
}
} // namespace violet_ui::detail
