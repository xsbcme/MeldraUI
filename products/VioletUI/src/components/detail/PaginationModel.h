#pragma once
#include <vector>
#include <violet_ui/components/Pagination.h>
namespace violet_ui::detail
{
enum class PagerKind
{
    Page,
    Backward,
    Forward
};
struct PagerItem
{
    PagerKind kind;
    int page; // Destination, including quick jumps.
};
// Pure bounded page-window construction; never iterates over the data set or total page count.
std::vector<PagerItem> BuildPager(int page, int pageCount, int pagerCount);
void ValidatePaginationOptions(const PaginationOptions &options, float width);
} // namespace violet_ui::detail
