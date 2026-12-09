#pragma once
#include <violet_ui/components/Pagination.h>
namespace violet_ui::example
{
struct PaginationControlsState
{
    PaginationState basic;
    PaginationState full{12, 20};
    PaginationState compact{50, 10};
    PaginationState empty;
    PaginationState single;
    int total = 1250, changes = 0, pagerCount = 7;
    bool disabled = false, background = true, hideSingle = false;
};
void DrawPaginationControls(Context &ui, PaginationControlsState &state);
} // namespace violet_ui::example
