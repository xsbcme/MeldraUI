#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/PaginationModel.h"
#include "detail/PaginationView.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <string>
#include <violet_ui/Layout.h>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/components/Popover.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/InputNumber.h>
#include <violet_ui/widgets/Text.h>
#include <violet_ui/widgets/Tooltip.h>
namespace violet_ui
{
namespace
{
namespace l = meldra::layout;
using Part = PaginationPart;
using Glyph = detail::PaginationGlyph;
struct View
{
    l::Node root;
    std::vector<detail::PagerItem> pages;
    std::vector<Part> parts;
    bool simple = false;
    float gap, height, sizeWidth;
    std::string totalText, sizeText, pageText;
};
float TextWidth(Context &ui, std::string_view text)
{
    return MeasureText(ui, text).preferred.width;
}
l::Node Leaf(float width, float height)
{
    l::Node leaf;
    leaf.preferred = {width, height};
    leaf.spec.width.shrink = 0;
    leaf.spec.height.shrink = 0;
    return leaf;
}
l::Node Row(float gap)
{
    l::Node row;
    row.kind = l::Kind::Row;
    row.spec.align = l::Align::Center;
    row.spec.gap = gap;
    row.spec.width.shrink = 0;
    row.spec.height.shrink = 0;
    return row;
}
void Fit(l::Node &node, float width)
{
    node.spec.width = l::Dimension::Fixed(width);
    node.spec.width.shrink = 0;
    node.preferred = l::Measure(node, width);
    l::Arrange(node, {0, 0, width, node.preferred.height});
    node.preferred = {node.box.border.width, node.box.border.height};
}
View BuildView(Context &ui, int total, const PaginationState &state, float width, const PaginationOptions &o)
{
    detail::ValidatePaginationOptions(o, width);
    const auto info = GetPaginationInfo(total, state);
    const auto &m = style::Get(ui).metrics;
    const float textHeight = ui.Scale().Lu(meldra::ui::flow::TextHeight());
    View view{};
    view.gap = o.gap == -1 ? m.paginationGap : o.gap;
    view.height =
        std::max(m.paginationItem, ui.Scale().Lu(meldra::ui::flow::FontSize()) + m.buttonPaddingY * 2);
    view.totalText = "共 " + std::to_string(total) + " 条";
    view.sizeText = std::to_string(state.pageSize) + " 条/页";
    view.pageText = std::to_string(info.currentPage) + " / " + std::to_string(info.pageCount);
    view.sizeWidth = TextWidth(ui, view.sizeText);
    for (int size : o.pageSizes)
        if (size > 0)
            view.sizeWidth = std::max(view.sizeWidth, TextWidth(ui, std::to_string(size) + " 条/页"));
    view.sizeWidth = std::max({view.height, m.popoverPadding * 2 + std::max(1.f, m.buttonMinimumWidth),
                               view.sizeWidth + m.paginationPaddingX * 3 + m.font * .5f});
    view.root = Row(view.gap);
    if (o.alignEnd)
        view.root.spec.justify = l::Justify::End;
    if (o.hideOnSinglePage && info.pageCount == 1)
        return view;
    for (const auto part : o.layout)
    {
        auto node = Leaf(view.height, view.height);
        switch (part)
        {
        case Part::Total:
            node.preferred.width = TextWidth(ui, view.totalText);
            node.preferred.height = textHeight;
            break;
        case Part::Sizes:
            node.preferred.width = view.sizeWidth;
            break;
        case Part::Pager: {
            view.pages = detail::BuildPager(info.currentPage, info.pageCount, o.pagerCount);
            node = Row(view.gap);
            for (const auto &item : view.pages)
            {
                const float itemWidth = item.kind == detail::PagerKind::Page
                                            ? std::max(view.height, TextWidth(ui, std::to_string(item.page)) +
                                                                        m.paginationPaddingX * 2)
                                            : view.height;
                node.children.push_back(Leaf(itemWidth, view.height));
            }
            Fit(node, l::Measure(node, width).width);
            break;
        }
        case Part::Jumper: {
            node = Row(view.gap);
            const float inputHeight = ui.Scale().Lu(meldra::ui::flow::FontSize() +
                                                    meldra::ui::appearance::Current().FramePadding.y * 2);
            const float inputWidth =
                std::max(m.paginationJumperWidth,
                         TextWidth(ui, std::to_string(info.pageCount)) + m.horizontalPadding * 2);
            node.children = {Leaf(TextWidth(ui, "前往"), textHeight), Leaf(inputWidth, inputHeight),
                             Leaf(TextWidth(ui, "页"), textHeight)};
            const float natural = node.children[0].preferred.width + inputWidth +
                                  node.children[2].preferred.width + view.gap * 2;
            Fit(node, natural);
            break;
        }
        default:
            break;
        }
        view.parts.push_back(part);
        view.root.children.push_back(std::move(node));
    }
    // Decide from the complete natural row, including optional parts and current font metrics.
    // Layouts without a Pager keep their requested parts instead of inventing navigation controls.
    if (std::find(o.layout.begin(), o.layout.end(), Part::Pager) != o.layout.end() &&
        l::Measure(view.root, width).width > width)
    {
        view.simple = true;
        view.pages.clear();
        view.parts.clear();
        view.root.children.clear();
        for (const auto part : o.layout)
        {
            if (part != Part::Previous && part != Part::Pager && part != Part::Next)
                continue;
            view.parts.push_back(part);
            view.root.children.push_back(part == Part::Pager ? Leaf(TextWidth(ui, view.pageText), textHeight)
                                                             : Leaf(view.height, view.height));
        }
    }
    if (!view.root.children.empty())
        Fit(view.root, width);
    return view;
}
} // namespace
ControlSize MeasurePagination(Context &ui, int total, const PaginationState &state, float width,
                              const PaginationOptions &options)
{
    const auto view = BuildView(ui, total, state, width, options);
    return {{0, view.root.box.border.height}, {view.root.box.border.width, view.root.box.border.height}};
}
PaginationResult Pagination(Context &ui, const char *id, int total, PaginationState &state, float width,
                            const PaginationOptions &options)
{
    // Validate the explicit argument before interpreting zero as the current available width.
    detail::ValidatePaginationOptions(options, width);
    if (width == 0)
        width = std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x));
    auto view = BuildView(ui, total, state, width, options);
    auto info = GetPaginationInfo(total, state);
    detail::IdScope identity(ui, id);
    const auto before = state;
    state.currentPage = info.currentPage;
    if (view.root.children.empty())
        return {state.currentPage != before.currentPage, false};
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    auto next = state;
    const auto drawPart = [&](Part part, l::Node &node, const l::Rect &rect, meldra::Vec2 size) {
        switch (part)
        {
        case Part::Total:
            Text(ui, view.totalText,
                 {.tone = TextTone::Muted,
                  .layout = TextLayout::SingleLine,
                  .width = rect.width,
                  .widthMode = TextWidthMode::Fixed});
            break;
        case Part::Previous:
        case Part::Next: {
            const bool previous = part == Part::Previous;
            detail::DisabledScope boundary(
                total == 0 || (previous ? info.currentPage == 1 : info.currentPage == info.pageCount));
            if (detail::PaginationButton(ui, previous ? "previous" : "next", "",
                                         previous ? Glyph::Previous : Glyph::Next, false, options.background,
                                         size))
                next.currentPage = info.currentPage + (previous ? -1 : 1);
            break;
        }
        case Part::Pager: {
            if (view.simple)
            {
                Text(ui, view.pageText,
                     {.layout = TextLayout::SingleLine,
                      .width = rect.width,
                      .widthMode = TextWidthMode::Fixed});
                break;
            }
            detail::DisabledScope empty(total == 0);
            detail::IdScope pager(ui, "pager");
            DrawLayout(ui, node, [&](std::size_t index, const l::Rect &, meldra::Vec2 itemSize) {
                const auto &item = view.pages[index];
                const bool numbered = item.kind == detail::PagerKind::Page;
                const auto label = numbered ? std::to_string(item.page) : "";
                const auto key = numbered                                   ? label
                                 : item.kind == detail::PagerKind::Backward ? "backward"
                                                                            : "forward";
                const auto glyph = numbered                                   ? Glyph::None
                                   : item.kind == detail::PagerKind::Backward ? Glyph::Backward
                                                                              : Glyph::Forward;
                if (detail::PaginationButton(ui, key.c_str(), label, glyph,
                                             numbered && item.page == info.currentPage, options.background,
                                             itemSize))
                    next.currentPage = item.page;
                if (!numbered)
                    Tooltip(ui, item.kind == detail::PagerKind::Backward ? "backward-help" : "forward-help",
                            "跳至第 " + std::to_string(item.page) + " 页");
            });
            break;
        }
        case Part::Sizes: {
            const auto &m = style::Get(ui).metrics;
            Popover(ui, "sizes",
                    {.reference =
                         [&] {
                             return detail::PaginationButton(ui, "trigger", view.sizeText, Glyph::Down, false,
                                                             true, size);
                         },
                     .content =
                         [&](PopoverContext &popover) {
                             for (int value : options.pageSizes)
                             {
                                 const auto key = std::to_string(value);
                                 if (Button(ui, key.c_str(), key + " 条/页",
                                            {.width = popover.ContentWidth(),
                                             .selected = value == state.pageSize}))
                                 {
                                     next.pageSize = value;
                                     if (value != state.pageSize)
                                         next.currentPage = 1;
                                     popover.Close();
                                     break;
                                 }
                             }
                         }},
                    {.width = view.sizeWidth,
                     .maxHeight = std::max(1.f, m.popoverPadding * 2 + view.height * 8 + view.gap * 7),
                     .gap = view.gap});
            break;
        }
        case Part::Jumper: {
            detail::DisabledScope boundary(total == 0 || info.pageCount == 1);
            detail::IdScope jumper(ui, "jumper");
            DrawLayout(ui, node, [&](std::size_t index, const l::Rect &child, meldra::Vec2) {
                if (index == 1)
                {
                    int requested = info.currentPage;
                    if (InputNumber(ui, "page", requested, child.width, {.commitOnEnter = true}))
                        next.currentPage = std::clamp(requested, 1, info.pageCount);
                }
                else
                    Text(ui, index == 0 ? "前往" : "页", {.tone = TextTone::Muted});
            });
            break;
        }
        }
    };
    DrawLayout(ui, view.root, [&](std::size_t index, const l::Rect &rect, meldra::Vec2 size) {
        drawPart(view.parts[index], view.root.children[index], rect, size);
    });
    state = next;
    return {state.currentPage != before.currentPage, state.pageSize != before.pageSize};
}
} // namespace violet_ui
