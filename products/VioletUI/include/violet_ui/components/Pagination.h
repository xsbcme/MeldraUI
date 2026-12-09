#pragma once
#include <span>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct PaginationState
{
    int currentPage = 1; // One-based; caller owns both values.
    int pageSize = 10;
};
enum class PaginationPart
{
    Total,
    Sizes,
    Previous,
    Pager,
    Next,
    Jumper
};
inline constexpr PaginationPart DefaultPaginationLayout[]{PaginationPart::Previous, PaginationPart::Pager,
                                                          PaginationPart::Next};
inline constexpr int DefaultPaginationPageSizes[]{10, 20, 50, 100};
struct PaginationOptions
{
    std::span<const PaginationPart> layout = DefaultPaginationLayout;
    std::span<const int> pageSizes = DefaultPaginationPageSizes;
    int pagerCount = 7; // Odd, 5..21; includes the ellipsis buttons in the full presentation.
    float gap = -1;     // LU; -1 inherits Theme, 0 removes gaps.
    bool disabled = false;
    bool background = false;
    bool hideOnSinglePage = false;
    bool alignEnd = false; // Place the pagination controls at the trailing edge of the allocation.
};
struct PaginationInfo
{
    int currentPage = 1, pageCount = 1;
    int firstItem = 0, lastItem = 0; // One-based inclusive range; both zero for an empty data set.
};
struct PaginationResult
{
    bool currentPageChanged = false, pageSizeChanged = false;
    bool Changed() const
    {
        return currentPageChanged || pageSizeChanged;
    }
};
// Pure, no drawing session required. total >= 0, pageSize > 0; currentPage is clamped in the result only.
PaginationInfo GetPaginationInfo(int total, const PaginationState &state);
// Pure measurement inside StyleScope. width is an explicit available LU width (0 means zero space).
ControlSize MeasurePagination(Context &ui, int total, const PaginationState &state, float width,
                              const PaginationOptions &options = {});
// width=0 uses current available LU width. Normalizes an out-of-range page even when disabled/hidden.
// When the full row cannot fit, layouts containing Pager show current/total and requested prev/next only.
// Both presentations stay on one line; widening restores the full layout without changing values.
// Size selection resets to page 1. Jumper commits on Enter. Spans are borrowed only during this call.
PaginationResult Pagination(Context &ui, const char *id, int total, PaginationState &state, float width = 0,
                            const PaginationOptions &options = {});
} // namespace violet_ui
