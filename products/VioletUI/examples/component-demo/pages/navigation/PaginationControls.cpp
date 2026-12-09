#include "PaginationControls.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/containers/Card.h>
namespace violet_ui::example
{
namespace
{
constexpr PaginationPart fullLayout[]{PaginationPart::Total, PaginationPart::Sizes, PaginationPart::Previous,
                                      PaginationPart::Pager, PaginationPart::Next,  PaginationPart::Jumper};
void Range(Context &ui, int total, const PaginationState &state)
{
    const auto info = GetPaginationInfo(total, state);
    Text(ui,
         "第 " + std::to_string(info.currentPage) + " / " + std::to_string(info.pageCount) + " 页，显示 " +
             std::to_string(info.firstItem) + "–" + std::to_string(info.lastItem) + " 条",
         {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
}
} // namespace
void DrawPaginationControls(Context &ui, PaginationControlsState &state)
{
    if (Button(ui, "reset-pagination", "重置分页演示", 140))
        state = {};
    Text(ui, "页码与条数由调用方持有；组件负责导航，页面负责根据结果展示数据。",
         {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
    // Keep the complete composition visible at normal menu widths; it simplifies when the menu narrows.
    Card(ui, "full", "组合 / 总数、条数选择与跳页", {ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x), 290},
         [&] {
             Text(ui, "修改总数可观察越界页自动收敛。", {.tone = TextTone::Muted});
             if (InputNumber(ui, "total", state.total, 140))
                 state.total = std::max(0, state.total);
             Checkbox(ui, "disabled", "禁用整个分页", state.disabled);
             const auto result =
                 Pagination(ui, "pages", state.total, state.full, 0,
                            {.layout = fullLayout, .disabled = state.disabled, .background = true});
             if (result.Changed())
                 ++state.changes;
             Range(ui, state.total, state.full);
             Text(ui, "数据变化次数  " + std::to_string(state.changes), {.tone = TextTone::Muted});
             Text(ui, "条数改变回到第一页；Enter 跳页。空间不足自动简约，宽度恢复显示完整分页。",
                  {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
         });
    const std::array cards{
        DemoCard{"basic", "Pagination / 基础分页与列表", 400,
                 [&] {
                     Pagination(ui, "pages", 125, state.basic);
                     Range(ui, 125, state.basic);
                     Divider(ui);
                     const auto info = GetPaginationInfo(125, state.basic);
                     for (int item = info.firstItem; item <= info.lastItem; ++item)
                         Text(ui, "示例记录 " + std::to_string(item));
                 }},
        DemoCard{"appearance", "样式 / 页码窗口与自动简约", 400,
                 [&] {
                     Checkbox(ui, "background", "显示页码背景", state.background);
                     constexpr SegmentedItem counts[]{{5, "five", "5"}, {7, "seven", "7"}, {9, "nine", "9"}};
                     Segmented(ui, "pager-count", counts, state.pagerCount);
                     Pagination(ui, "pages", 10000, state.compact, 0,
                                {.pagerCount = state.pagerCount, .background = state.background});
                     Range(ui, 10000, state.compact);
                     Divider(ui);
                     Text(ui, "窄区域预览", {.tone = TextTone::Muted});
                     Pagination(ui, "simple-preview", 10000, state.compact,
                                std::min(180.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)),
                                {.pagerCount = state.pagerCount, .background = state.background});
                     Text(ui, "空间不足自动显示上一页、当前页 / 总页数、下一页，始终保持单行。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"boundaries", "边界 / 空数据与单页隐藏", 340, [&] {
                     Text(ui, "空数据：显示第一页，导航和跳页不可用。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     Pagination(ui, "empty", 0, state.empty);
                     Range(ui, 0, state.empty);
                     Divider(ui);
                     Checkbox(ui, "hide", "只有一页时隐藏", state.hideSingle);
                     Pagination(ui, "single", 6, state.single, 0, {.hideOnSinglePage = state.hideSingle});
                     Range(ui, 6, state.single);
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
