#pragma once
#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/components/Table.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Input.h>
#include <violet_ui/widgets/Tag.h>
#include <violet_ui/widgets/Text.h>
#include <violet_ui/widgets/Tooltip.h>

namespace violet_ui_examples
{
struct TableRecord
{
    std::string key, name, owner;
    bool active = true;
};
struct TableState
{
    std::vector<TableRecord> records = [] {
        std::vector<TableRecord> result;
        for (int i = 0; i < 128; ++i)
            result.push_back({"record-" + std::to_string(1001 + i), "Workspace " + std::to_string(i + 1),
                              i % 2 == 0 ? "Platform" : "Applications", i % 5 != 0});
        return result;
    }();
    std::array<char, 96> filter{};
    violet_ui::PaginationState page{1, 50};
    violet_ui::TableSelection selection;
    std::optional<std::string> inspectRequested;
};

// Call in a bounded, non-scrolling parent. Persist state, and consume/reset inspectRequested
// in the application outside drawing. This in-memory example slices a snapshot each frame.
inline void DrawTable(violet_ui::Context &ui, TableState &state)
{
    namespace v = violet_ui;
    std::vector<TableRecord> filtered;
    const std::string_view query(state.filter.data());
    for (const auto &record : state.records)
        if (query.empty() || record.key.find(query) != std::string::npos ||
            record.name.find(query) != std::string::npos || record.owner.find(query) != std::string::npos)
            filtered.push_back(record);
    const int total = static_cast<int>(filtered.size());
    const auto page = v::GetPaginationInfo(total, state.page);
    state.page.currentPage = page.currentPage;
    const auto rows = std::span<const TableRecord>(filtered).subspan(
        page.firstItem == 0 ? 0 : static_cast<std::size_t>(page.firstItem - 1),
        static_cast<std::size_t>(page.lastItem - page.firstItem + (page.firstItem == 0 ? 0 : 1)));

    std::array<v::TableColumn<TableRecord>, 5> columns;
    columns[0] = {.id = "key", .title = "ID", .width = 124.f, .minWidth = 124.f,
                  .pin = v::TableColumnPin::Left, .align = v::TextAlign::Center,
                  .text = [](const auto &record) { return record.key; }};
    columns[1] = {.id = "name", .title = "Name", .minWidth = 180.f, .maxWidth = 480.f, .weight = 2.f,
                  .cell = [&](const auto &record, const v::TableCellContext &cell) {
                      const v::TextOptions textOptions{.layout = v::TextLayout::Ellipsis,
                                                       .width = cell.width,
                                                       .widthMode = v::TextWidthMode::Fixed};
                      v::Text(ui, record.name, textOptions);
                      const bool truncated = v::MeasureText(ui, record.name).preferred.width > cell.width;
                      v::Tooltip(ui, "name-tooltip", record.name, {.disabled = !truncated});
                  }};
    columns[2] = {.id = "owner", .title = "Owner", .minWidth = 140.f, .maxWidth = 260.f,
                  .text = [](const auto &record) { return record.owner; }};
    columns[3] = {.id = "status", .title = "Status", .width = 112.f, .minWidth = 112.f,
                  .align = v::TextAlign::Center,
                  .cell = [&](const auto &record, const v::TableCellContext &) {
                      v::Tag(ui, "status", record.active ? "Active" : "Archived",
                             {.tone = record.active ? v::TagTone::Success : v::TagTone::Neutral});
                  }};
    // Keep the action column last so it stays at the table's right edge.
    columns[4] = {.id = "action", .title = "Action", .width = 100.f, .minWidth = 100.f,
                  .pin = v::TableColumnPin::Right, .align = v::TextAlign::Center,
                  .cell = [&](const auto &record, const v::TableCellContext &cell) {
                      if (v::Button(ui, "inspect", "Inspect", cell.width))
                          state.inspectRequested = record.key;
                  }};

    const std::string clearLabel = "Clear selection (" + std::to_string(state.selection.keys.size()) + ")";
    constexpr v::PaginationPart parts[]{v::PaginationPart::Total, v::PaginationPart::Sizes,
                                       v::PaginationPart::Previous, v::PaginationPart::Pager,
                                       v::PaginationPart::Next};
    v::TableSlots slots;
    const v::InputOptions filterOptions{.placeholder = "Filter ID, name or owner", .clearable = true};
    slots.filters.content = [&](float width) {
        if (v::Input(ui, "filter", state.filter, width, filterOptions).changed)
            state.page.currentPage = 1;
    };
    slots.filters.measure = [&](float width) {
        return v::MeasureInput(ui, width, filterOptions).preferred.height;
    };
    slots.toolbar.content = [&](float) {
        if (v::Button(ui, "clear", clearLabel, 0))
            state.selection.Clear();
    };
    slots.toolbar.height = v::MeasureButton(ui, clearLabel).preferred.height;
    slots.footer.content = [&](float width) {
        v::Pagination(ui, "pages", total, state.page, width, {.layout = parts});
    };
    slots.footer.measure = [&](float width) {
        return v::MeasurePagination(ui, total, state.page, width, {.layout = parts}).preferred.height;
    };
    // The backing vector and every borrowed key/view live until this synchronous Table call returns.
    // Current-page select-all preserves keys selected on other pages or hidden by this filter.
    v::Table<TableRecord>(ui, "records",
                          {rows, [](const TableRecord &record) -> std::string_view { return record.key; }},
                          columns, state.selection, slots,
                          {.height = 0.f, .selectionMode = v::TableSelectionMode::Multiple, .striped = true});
    // Filter/footer edits take effect in the next frame's snapshot. Table performs no data requests.
}
} // namespace violet_ui_examples
