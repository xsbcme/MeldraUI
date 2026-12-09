#pragma once
#include <array>
#include <optional>
#include <string>
#include <vector>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/components/Table.h>

namespace violet_ui::example
{
struct TableDemoRow
{
    std::string key, name, team, region, updated;
    bool active = true;
};
struct TableControlsState
{
    TableControlsState();
    std::vector<TableDemoRow> rows;
    std::array<char, 96> filter{};
    int selectionMode = 2;
    PaginationState pagination{1, 100};
    TableSelection selection;
    std::optional<std::string> inspectRequested;
    std::string lastActivated;
};
void DrawTableControls(Context &ui, TableControlsState &state);
} // namespace violet_ui::example
