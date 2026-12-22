# VioletUI 0.14.0 · 数据展示与表格

**中文** | [English](api-data.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- Table<Entry> 借用类型化行与列；rowKey 返回记录中非空、唯一、稳定的键视图，不使用页内下标或临时字符串。
- height=0 填满有界父区域；Menu.pageScroll=false、Card.bodyScroll=false；嵌入有界 Tabs 时另设 Tabs.bodyScroll=false。只有正文纵向滚动，表头横向同步，筛选、工具栏和页脚固定。
- 未设 width 的自动列按正 weight 分配剩余宽度并遵守 minWidth/maxWidth；至少保留一列设置 minWidth，空间不足时横向滚动且不压低最小宽度。
- 固定宽度列默认居中，可显式覆盖 align；TableColumnPin::Left/Right 固定显式宽度列，操作列通常固定在右侧。省略文本与 Tooltip 组合后按溢出状态显示完整值。
- 调用方持有 TableSelection 稳定键；None/Single/Multiple 分别表示无选择、单选、多选；表头全选仅修改当前行跨度内可选行，保留其他页及被筛选隐藏的键。
- cell 覆盖 text，可组合 Tag、Button；使用分配的内容宽高。行激活与单元格操作分开，业务请求在绘制外消费。
- filters/toolbar/footerStart/footerEnd 的 height 优先，否则用纯 measure 返回高度；两者均省略时自然高度允许一帧收敛。插槽每帧最多一次，不为测量回放，不执行业务。
- 应用负责筛选和分页切片，Pagination 仅修改页码和条数；Table 不负责排序、虚拟化或自动取数。
- 默认表头使用 TextSize::Small、正文使用 TextSize::Body，所有列默认垂直居中；verticalAlign 可选 Top/Center/Bottom，含自定义 header/cell。自定义内容不重放：首帧/宽度变化后用实际高度缓存对齐；cellMeasure/headerMeasure 可纯测量自然高度以确保首帧定位。复杂内容内部组合仍由项目排布。
- footerStart 放左侧附加信息，footerEnd 放右侧 Pagination；footerStartWidth 可覆盖左侧分配。原 footer 是全宽互斥替代方案，不能混用；左右插槽按各自分配宽度独立测量。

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
    std::function<std::string(const Entry &)> text;
    // cell/header replace the default label, not the surrounding cell. Both receive content LU
    // after padding and inherit caller item spacing. Arrange controls within that allocation.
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
