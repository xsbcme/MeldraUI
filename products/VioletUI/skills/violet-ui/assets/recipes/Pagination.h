#pragma once
#include <string>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui_examples
{
struct PaginationState
{
    violet_ui::PaginationState page;
    int total = 237;
    bool refreshRequested = false;
};

inline void DrawPagination(violet_ui::Context &ui, PaginationState &state)
{
    namespace v = violet_ui;
    constexpr v::PaginationPart parts[]{v::PaginationPart::Total, v::PaginationPart::Sizes,
        v::PaginationPart::Previous, v::PaginationPart::Pager, v::PaginationPart::Next,
        v::PaginationPart::Jumper};
    const auto result = v::Pagination(ui, "results-pagination", state.total, state.page, 0, {.layout = parts});
    if (result.Changed())
        state.refreshRequested = true; // Fetch/slice records in the application, outside drawing.
    const auto info = v::GetPaginationInfo(state.total, state.page);
    v::Text(ui, "Items " + std::to_string(info.firstItem) + " - " + std::to_string(info.lastItem));
}
} // namespace violet_ui_examples
