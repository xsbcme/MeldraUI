#include "PaginationModel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
namespace violet_ui
{
PaginationInfo GetPaginationInfo(int total, const PaginationState &state)
{
    if (total < 0 || state.pageSize <= 0)
        throw std::invalid_argument("Pagination requires total >= 0 and pageSize > 0");
    const int count = std::max(1, total / state.pageSize + (total % state.pageSize != 0));
    const int page = std::clamp(state.currentPage, 1, count);
    const int offset = (page - 1) * state.pageSize;
    return {page, count, total == 0 ? 0 : offset + 1, offset + std::min(state.pageSize, total - offset)};
}
namespace detail
{
void ValidatePaginationOptions(const PaginationOptions &o, float width)
{
    if (!std::isfinite(width) || width < 0 || width > 100000 || !std::isfinite(o.gap) ||
        (o.gap != -1 && (o.gap < 0 || o.gap > 100000)) || o.pagerCount < 5 || o.pagerCount > 21 ||
        o.pagerCount % 2 == 0)
        throw std::invalid_argument("Invalid Pagination width/gap/pagerCount");
    std::array<bool, 6> seen{};
    for (auto part : o.layout)
    {
        const auto index = static_cast<unsigned>(part);
        if (index >= seen.size() || seen[index])
            throw std::invalid_argument("Pagination layout requires unique valid parts");
        seen[index] = true;
    }
    if (seen[static_cast<unsigned>(PaginationPart::Sizes)])
    {
        if (o.pageSizes.empty())
            throw std::invalid_argument("Pagination Sizes requires page-size options");
        for (std::size_t i = 0; i < o.pageSizes.size(); ++i)
            if (o.pageSizes[i] <= 0 || std::find(o.pageSizes.begin(), o.pageSizes.begin() + i,
                                                 o.pageSizes[i]) != o.pageSizes.begin() + i)
                throw std::invalid_argument("Pagination page sizes must be positive and unique");
    }
}
std::vector<PagerItem> BuildPager(int page, int count, int slots)
{
    if (count < 1 || page < 1 || page > count || slots < 5 || slots > 21 || slots % 2 == 0)
        throw std::invalid_argument("Invalid pager window");
    std::vector<PagerItem> items;
    const auto pages = [&](int first, int last) {
        // Terminate before incrementing last, which may be INT_MAX.
        for (int value = first;; ++value)
        {
            items.push_back({PagerKind::Page, value});
            if (value == last)
                break;
        }
    };
    if (count <= slots)
        pages(1, count);
    else if (page <= slots - 2)
    {
        pages(1, slots - 2);
        items.push_back({PagerKind::Forward, page + std::min(slots - 2, count - page)});
        pages(count, count);
    }
    else if (page >= count - (slots - 3))
    {
        pages(1, 1);
        items.push_back({PagerKind::Backward, std::max(1, page - (slots - 2))});
        pages(count - (slots - 3), count);
    }
    else
    {
        const int half = (slots - 4) / 2;
        pages(1, 1);
        items.push_back({PagerKind::Backward, std::max(1, page - (slots - 2))});
        pages(page - half, page + half);
        items.push_back({PagerKind::Forward, page + std::min(slots - 2, count - page)});
        pages(count, count);
    }
    return items;
}
} // namespace detail
} // namespace violet_ui
