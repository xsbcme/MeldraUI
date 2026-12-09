# Pagination

[中文](Pagination.md) | **English**

The product composition lives in violet_ui/components/Pagination.h. VioletUI owns visuals; Layout arranges geometry. UiCore owns no page/data policy. Composition follows familiar Total/Sizes/Previous/Pager/Next/Jumper roles, without claiming third-party API compatibility or copying implementation.

## Basic use

```cpp
#include <violet_ui/components/Pagination.h>

violet_ui::PaginationState pagination; // Persist across frames.
const auto result = violet_ui::Pagination(ui, "records", total, pagination);
if (result.Changed()) {
    // Caller refreshes its data or starts its own request.
}
const auto range = violet_ui::GetPaginationInfo(total, pagination);
```

currentPage is one-based, pageSize positive and total ranges from zero to INT_MAX. GetPaginationInfo is pure: it returns normalized page, page count and one-based inclusive firstItem/lastItem without modifying input. Empty data has pageCount=1 and item bounds zero; navigation/jump is disabled.

Drawing normalizes out-of-range currentPage before interaction, including while disabled or hidden for one page, and reports actual normalization once. Invalid total/pageSize/options/ID are rejected before modifying caller values. A smaller total clamps to the final valid page.

Results distinguish currentPageChanged/pageSizeChanged; Changed is their union. There are no callbacks, duplicate page state, async requests or registries. External page-size changes normalize the current page; choosing a size interactively returns to page one. A current size not in the choices still displays unchanged.

## Parts and interactions

```cpp
constexpr violet_ui::PaginationPart layout[]{
    violet_ui::PaginationPart::Total,
    violet_ui::PaginationPart::Sizes,
    violet_ui::PaginationPart::Previous,
    violet_ui::PaginationPart::Pager,
    violet_ui::PaginationPart::Next,
    violet_ui::PaginationPart::Jumper
};
constexpr int sizes[]{10, 20, 50, 100};
violet_ui::Pagination(ui, "records", total, pagination, 0,
    {.layout = layout, .pageSizes = sizes, .pagerCount = 7, .background = true});
```

layout is a borrowed ordered list with each part at most once. Default is Previous/Pager/Next; empty layout submits no control or space. Total displays the count. Sizes composes Popover/Button; candidates default to 10/20/50/100 and must be positive/unique/nonempty when enabled. The popup constrains and scrolls long choices.

Previous/Next disable at boundaries. Pager preserves current/first/last pages and uses ellipses for long ranges. Hover or keyboard focus on an ellipsis reveals a double arrow; activating it jumps by the current capacity minus two, clamped to valid pages. pagerCount is odd 5..21 and counts ellipsis buttons as well as numbers. Work is bounded by capacity, not total page count.

Jumper composes Text/InputNumber and commits a complete integer on Enter. Valid out-of-range input clamps; invalid/overflowing text leaves the page unchanged. Escape or leaving without Enter does not navigate. Native editing owns the temporary draft.

disabled affects all interaction and ancestor disabling wins. Keyboard/pointer/focus reuse engine ownership. background controls ordinary page/navigation surfaces; current page uses selected semantics. hideOnSinglePage hides the whole component without an allocation for empty/single-page data.

## Responsive layout and theme

Drawing width is LU; zero uses available width. MeasurePagination requires explicit width, where zero means zero available width. It reads no cursor, submits no controls and modifies no data. Measurement/drawing share the same no-wrap Row layout and natural widths from current font/theme/parts.

If the full row does not fit and Pager exists, switch directly to one-line Previous · current/total · Next, hiding Total/Sizes/Jumper. Do not progressively collapse numbers or wrap. Restore the full composition when width returns. Preserve configured navigation part order and do not add absent buttons. A layout without Pager keeps its parts on one line. Width changes do not modify data or report a change.

At widths too narrow even for simple mode, preserve readable text/hit dimensions and let the parent clip/scroll. Do not compress fonts to force a fit.

Theme.components.pagination provides itemSize/gap/radius/paddingX/jumperWidth, defaulting to button.height, spacing.xs, control.radius, control.paddingX and 64 LU. itemSize/jumperWidth are positive; actual height accommodates text. Options.gap=-1 inherits and zero removes the gap. Colors use selected/hover/press, text/onPrimary and focus. Disabled and host alpha apply once; system DPI converts once. Size-choice Popover/Button retain their themes.

Instances are isolated by Context and stable ID. Text/count/page changes do not alter navigation identity. The component depends on no Menu, renderer, platform, list, image or icon font. Page 10 demonstrates list linkage, full layout, disabled/empty/single-page cases, capacity and automatic simple-mode restoration.
