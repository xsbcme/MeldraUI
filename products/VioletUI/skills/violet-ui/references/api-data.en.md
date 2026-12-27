# VioletUI 0.16.0 · Data presentation and tables

[中文](api-data.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Table<Entry> borrows typed rows and columns. rowKey returns a nonempty, unique stable view of a stored record key, never a page index or temporary string.
- height=0 fills a bounded parent: Menu.pageScroll=false or Card.bodyScroll=false. Inside bounded Tabs also set Tabs.bodyScroll=false. Only body rows scroll vertically; the header follows horizontal scrolling while filters, toolbar and footer stay fixed.
- Automatic columns with unset width share remaining width by positive weight, respecting minWidth/maxWidth. Keep at least one column with minWidth. Insufficient space adds horizontal scrolling rather than violating minima.
- Fixed-width columns default to centered text and can override align. TableColumnPin::Left/Right pins explicitly sized columns. Pin an action column to the right. Combine ellipsis text with Tooltip and enable it when the content overflows.
- Callers own stable keys in TableSelection. None/Single/Multiple control interaction; header select-all modifies selectable rows in the supplied span only, preserving keys on other pages and hidden by filtering.
- cell overrides text and can compose Tag/Button using allocated content width/height. Row activation and cell actions are separate; consume business requests outside drawing.
- filters/toolbar/footerStart/footerEnd prefer explicit height, otherwise pure measure. With neither, natural height may converge one frame later. Slots run at most once per frame without replay for measurement or business work.
- Applications filter and slice records; Table does not sort or fetch. Built-in text, or pure cellMeasure on every custom column, provides known row geometry shared by the body and pins; only viewport and native navigation rows are submitted. Each custom row/column is measured once at its allocated width. Row height is the maximum natural content height plus padding and the rowHeight minimum; underestimates are rejected. Any unmeasured custom column retains complete layout and may grow rows. All keys and eligibility are checked; text/cell must not perform offscreen business work.
- Default header labels use TextSize::Small and default body text uses TextSize::Body; every column defaults to vertical center, including custom header/cell content. Set verticalAlign to Top/Center/Bottom. Content is never replayed: alignment uses cached actual height after the first frame or a width change. Pure cellMeasure/headerMeasure callbacks provide natural height for exact first-frame placement. Applications still arrange the internals of complex content.
- footerStart presents left-side information and footerEnd right-side Pagination; footerStartWidth optionally controls the left allocation. The original full-width footer is an exclusive alternative. Measure split slots independently at their allocated widths.
- Selection presentation uses the Table entry snapshot with constant-time membership after expected O(N+S) construction. Table row/checkbox/select-all interactions refresh it immediately. Direct keys edits or selection methods in user content callbacks are preserved and presented next invocation. selectionChanged compares entry and final vectors.

## violet_ui/components/Table.h

```cpp
#pragma once
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui
{
enum class TableSelectionMode
{
    None,
    Single,
    Multiple
};

enum class TableColumnPin
{
    None,
    Left,
    Right
};

enum class TableVerticalAlign
{
    Top,
    Center,
    Bottom
};

// Caller-owned, owning stable keys. Off-page keys are preserved by current-page select-all.
// Presentation reads one snapshot per Table call; table interactions refresh it immediately.
// Writes from user callbacks are preserved and displayed by the next Table invocation.
struct TableSelection
{
    std::vector<std::string> keys;
    bool Contains(std::string_view key) const;
    void SelectOnly(std::string_view key);
    void SetSelected(std::string_view key, bool selected);
    void Clear();
};

// Slots receive allocated LU width and run synchronously at most once per frame.
// height wins over measure. Without either, natural height settles from the previous frame;
// supply a pure measure for immediate wrapping/size changes. Never draw controls in measure.
// Table deducts outer padding once. Each slot measures and draws at its own content width
// (including split footers); the slot arranges its controls with caller spacing or explicit layout.
struct TableSlot
{
    std::function<void(float width)> content;
    std::optional<float> height;
    std::function<float(float width)> measure;
};
struct TableSlots
{
    TableSlot filters, toolbar, footer; // footer is full-width and mutually exclusive with split slots.
    // Optional overrides for the built-in Empty and Loading states. The body viewport is in LU.
    // Measurements are pure, return LU, and let the table vertically center custom content.
    std::function<void(meldra::geometry::Size)> empty, loading;
    std::function<float(float width)> emptyMeasure, loadingMeasure;
    TableSlot footerStart, footerEnd;
};
struct TableCellContext
{
    std::size_t rowIndex = 0;
    std::string_view rowKey;
    float width = 0, height = 0; // Allocated content LU, excluding cell padding.
    bool selected = false;
};

template <class Entry> struct TableColumn
{
    const char *id = nullptr;
    std::string_view title;
    std::optional<float> width; // Unset distributes remaining width with other automatic columns.
    float minWidth = 64;
    std::optional<float> maxWidth;
    float weight = 1;                          // Positive automatic-column allocation weight.
    TableColumnPin pin = TableColumnPin::None; // Pinned columns require an explicit width.
    std::optional<TextAlign> align; // Defaults to Center for fixed widths and Left for automatic widths.
    TextTone tone = TextTone::Normal;
    // Display only. With exclusively built-in text cells, offscreen rows may be skipped.
    // Stable keys and eligibility are still checked across all rows; no data is fetched here.
    std::function<std::string(const Entry &)> text;
    // cell/header replace the default label, not the surrounding cell. Both receive content LU
    // after padding and inherit caller item spacing. Arrange controls within that allocation.
    // With pure cellMeasure on every custom column, offscreen cells may be skipped.
    // A supplied measure must cover the drawn natural height at the allocated width.
    std::function<void(const Entry &, const TableCellContext &)> cell;
    std::function<void(float width, float height)> header;
    // Applies to text, custom cells and headings. Custom content runs once; without a pure
    // measure, alignment uses its previous-frame natural height after the first/changed-width frame.
    TableVerticalAlign verticalAlign = TableVerticalAlign::Center;
    std::function<float(const Entry &, float width)> cellMeasure; // Natural content height in LU.
    std::function<float(float width)> headerMeasure;              // Natural content height in LU.
};
template <class Entry> struct TableData
{
    std::span<const Entry> rows;
    // Must return a nonempty, unique stable key borrowed from a row, not its current index.
    std::function<std::string_view(const Entry &)> rowKey;
    std::function<bool(const Entry &)> selectable; // Unset permits selection for every row.
};

struct TableOptions
{
    // Border-box LU. Zero fills the corresponding available parent dimension.
    float width = 0, height = 0;
    float minWidth = 0, minHeight = 0;
    std::optional<float> maxWidth, maxHeight;
    TableSelectionMode selectionMode = TableSelectionMode::None;
    bool disabled = false, loading = false;
    std::string_view emptyText = "No data", loadingText = "Loading…";
    bool striped = false, showHeader = true;
    bool selectOnRowClick = true, allowDeselect = true;
    std::optional<float> rowHeight, headerHeight; // Minimum row / header LU; inherit Theme if unset.
    std::optional<float> footerStartWidth;        // LU; defaults to 160, remaining width goes to footerEnd.
};
struct TableResult
{
    bool selectionChanged = false;
    std::optional<std::string>
        rowActivated; // Row click/keyboard activation; cell controls do not trigger it.
    meldra::containers::ScrollMetrics scroll;
};

namespace detail
{
// Synchronous typed-to-index adapter only; no row objects, callbacks or views are retained.
struct TableColumnView
{
    const char *id;
    std::string_view title;
    std::optional<float> width;
    float minWidth;
    std::optional<float> maxWidth;
    float weight;
    TableColumnPin pin;
    TextAlign align;
    std::function<void(float, float)> header;
    std::function<void(const TableCellContext &)> cell;
    TextTone tone;
    TableVerticalAlign verticalAlign;
    bool customCell;
    std::function<float(const TableCellContext &)> cellMeasure;
    std::function<float(float)> headerMeasure;
};
void DrawTableText(Context &ui, std::string_view text, float width, float height, TextTone tone,
                   TextAlign align, TextSize size, TableVerticalAlign verticalAlign);
TableResult DrawTable(Context &ui, const char *id, std::span<const TableColumnView> columns,
                      std::size_t rowCount, const std::function<std::string_view(std::size_t)> &rowKey,
                      const std::function<bool(std::size_t)> &selectable, TableSelection &selection,
                      const TableSlots &slots, const TableOptions &options);
} // namespace detail

// Fill a bounded, non-scrolling parent (e.g. Menu.pageScroll=false / Tabs' fixed pane).
// Only rows scroll vertically; header follows horizontal scroll, other regions stay stationary.
// Table never queries, sorts, pages or executes business commands. All arguments are borrowed.
template <class Entry>
TableResult Table(Context &ui, const char *id, const TableData<Entry> &data,
                  std::span<const TableColumn<Entry>> columns, TableSelection &selection,
                  const TableSlots &slots = {}, const TableOptions &options = {})
{
    std::vector<detail::TableColumnView> views;
    views.reserve(columns.size());
    for (const auto &column : columns)
    {
        const auto *source = &column;
        views.push_back(
            {column.id, column.title, column.width, column.minWidth, column.maxWidth, column.weight,
             column.pin, column.align.value_or(column.width ? TextAlign::Center : TextAlign::Left),
             column.header,
             [&, source](const TableCellContext &cell) {
                 const auto &entry = data.rows[cell.rowIndex];
                 if (source->cell)
                     source->cell(entry, cell);
                 else if (source->text)
                     detail::DrawTableText(
                         ui, source->text(entry), cell.width, cell.height, source->tone,
                         source->align.value_or(source->width ? TextAlign::Center : TextAlign::Left),
                         TextSize::Body, source->verticalAlign);
             },
             column.tone, column.verticalAlign, static_cast<bool>(column.cell),
             source->cellMeasure
                 ? std::function<float(const TableCellContext &)>([&, source](const TableCellContext &cell) {
                       return source->cellMeasure(data.rows[cell.rowIndex], cell.width);
                   })
                 : std::function<float(const TableCellContext &)>{},
             column.headerMeasure});
    }
    return detail::DrawTable(
        ui, id, views, data.rows.size(),
        [&](std::size_t i) { return data.rowKey ? data.rowKey(data.rows[i]) : std::string_view{}; },
        [&](std::size_t i) { return !data.selectable || data.selectable(data.rows[i]); }, selection, slots,
        options);
}
} // namespace violet_ui
```
