#include "TableControls.h"
#include <array>
#include <span>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Input.h>
#include <violet_ui/widgets/Segmented.h>
#include <violet_ui/widgets/Tag.h>

namespace violet_ui::example
{
namespace
{
constexpr SegmentedItem selectionModes[]{{0, "none", "无选择"}, {1, "single", "单选"},
                                         {2, "multiple", "多选"}};
constexpr PaginationPart paginationLayout[]{PaginationPart::Total, PaginationPart::Sizes,
                                            PaginationPart::Previous, PaginationPart::Pager,
                                            PaginationPart::Next};
constexpr int pageSizes[]{25, 50, 100};
TextOptions SummaryOptions(float width)
{
    return {.tone = TextTone::Muted, .layout = TextLayout::Ellipsis,
            .width = width, .widthMode = TextWidthMode::Fixed};
}
} // namespace

TableControlsState::TableControlsState()
{
    constexpr std::string_view names[]{"运行环境", "客户工作空间", "发布资源", "数据快照", "服务节点", "审计记录"};
    constexpr std::string_view teams[]{"平台团队", "应用团队", "客户成功"};
    constexpr std::string_view regions[]{"上海", "新加坡", "法兰克福"};
    rows.reserve(360);
    for (int i = 0; i < 360; ++i)
        rows.push_back({"REC-" + std::to_string(10001 + i),
                        std::string(names[i % 6]) + " " + std::to_string(i + 1),
                        std::string(teams[i % 3]), std::string(regions[(i / 3) % 3]),
                        "2026-12-" + std::string(i % 3 == 0 ? "01" : "02"), i % 5 != 0});
}

void DrawTableControls(Context &ui, TableControlsState &state)
{
    // The caller creates one immutable page snapshot; slot edits affect the next frame's snapshot.
    std::vector<TableDemoRow> filtered;
    const std::string_view query(state.filter.data());
    for (const auto &row : state.rows)
        if (query.empty() || row.key.find(query) != std::string::npos ||
            row.name.find(query) != std::string::npos || row.team.find(query) != std::string::npos)
            filtered.push_back(row);
    const int total = static_cast<int>(filtered.size());
    const auto page = GetPaginationInfo(total, state.pagination);
    state.pagination.currentPage = page.currentPage;
    const auto pageRows = std::span<const TableDemoRow>(filtered).subspan(
        page.firstItem == 0 ? 0 : static_cast<std::size_t>(page.firstItem - 1),
        static_cast<std::size_t>(page.lastItem - page.firstItem + (page.firstItem == 0 ? 0 : 1)));

    std::array<TableColumn<TableDemoRow>, 7> columns;
    columns[0] = {.id = "key", .title = "稳定编号", .width = 116.f, .minWidth = 116.f,
                  .text = [](const auto &row) { return row.key; }};
    columns[1] = {.id = "name", .title = "资源名称 · 自动 2 份", .minWidth = 180.f,
                  .maxWidth = 440.f, .weight = 2.f, .text = [](const auto &row) { return row.name; }};
    columns[2] = {.id = "team", .title = "所属团队 · 自动 1 份", .minWidth = 140.f,
                  .maxWidth = 240.f, .text = [](const auto &row) { return row.team; }};
    columns[3] = {.id = "region", .title = "区域", .width = 110.f, .minWidth = 110.f,
                  .text = [](const auto &row) { return row.region; }};
    columns[4] = {.id = "status", .title = "状态", .width = 100.f, .minWidth = 100.f,
                  .cell = [&](const auto &row, const TableCellContext &) {
                      Tag(ui, "status", row.active ? "运行中" : "已归档",
                          {.tone = row.active ? TagTone::Success : TagTone::Neutral});
                  }};
    columns[5] = {.id = "updated", .title = "最近更新 · 自动限宽", .minWidth = 170.f,
                  .maxWidth = 240.f, .text = [](const auto &row) { return row.updated; }};
    columns[6] = {.id = "actions", .title = "操作", .width = 100.f, .minWidth = 100.f,
                  .cell = [&](const auto &row, const TableCellContext &cell) {
                      if (Button(ui, "inspect", "查看", cell.width))
                          state.inspectRequested = row.key;
                  }};

    TableSlots slots;
    const InputOptions filterOptions{.placeholder = "筛选编号、名称或团队；跨页选择保留", .clearable = true};
    slots.filters.content = [&](float width) {
        if (Input(ui, "filter", state.filter, width, filterOptions).changed)
            state.pagination.currentPage = 1;
    };
    slots.filters.measure = [&](float width) {
        return MeasureInput(ui, width, filterOptions).preferred.height;
    };
    slots.toolbar.content = [&](float width) {
        if (Segmented(ui, "selection-mode", selectionModes, state.selectionMode, width) &&
            state.selectionMode == 1 && state.selection.keys.size() > 1)
        {
            const std::string keep = state.selection.keys.front();
            state.selection.SelectOnly(keep);
        }
        if (Button(ui, "clear-selection", "清空跨页选择", 0))
            state.selection.Clear();
        if (state.inspectRequested)
            Text(ui, "查看 " + *state.inspectRequested, SummaryOptions(width));
        else if (!state.lastActivated.empty())
            Text(ui, "激活行 " + state.lastActivated, SummaryOptions(width));
    };
    slots.toolbar.measure = [&](float width) {
        const float gap = ui.GetTheme().components.control.itemGap.value_or(ui.GetTheme().spacing.xs);
        const float activityHeight = state.inspectRequested || !state.lastActivated.empty()
                                         ? MeasureText(ui, "状态", SummaryOptions(width)).preferred.height + gap
                                         : 0.f;
        return MeasureSegmented(ui, selectionModes, width).preferred.height +
               MeasureButton(ui, "清空跨页选择").preferred.height + gap + activityHeight;
    };
    slots.footer.content = [&](float width) {
        Pagination(ui, "pagination", total, state.pagination, width,
                   {.layout = paginationLayout, .pageSizes = pageSizes});
    };
    slots.footer.measure = [&](float width) {
        return MeasurePagination(ui, total, state.pagination, width,
                                 {.layout = paginationLayout, .pageSizes = pageSizes}).preferred.height;
    };
    const auto result = Table<TableDemoRow>(
        ui, "resource-table", {pageRows, [](const auto &row) -> std::string_view { return row.key; }},
        columns, state.selection, slots,
        {.height = 0.f, .selectionMode = static_cast<TableSelectionMode>(state.selectionMode), .striped = true});
    if (result.rowActivated)
        state.lastActivated = *result.rowActivated;
    // inspectRequested is only an observable intent. A real application consumes it outside drawing.
}
} // namespace violet_ui::example
