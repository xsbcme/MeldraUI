#include "Actions.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/widgets/CloseButton.h>
namespace violet_ui::example
{
void DrawActions(Context &ui, ActionsState &state)
{
    if (Button(ui, "reset", "重置操作演示", 140))
        state = {};
    const std::array cards{
        DemoCard{"button", "Button / 按钮", 360,
                 [&] {
                     if (Button(ui, "secondary", "普通按钮", 0))
                         ++state.buttonClicks;
                     if (Button(ui, "primary", "强调按钮", 0, true))
                         ++state.buttonClicks;
                     if (Button(ui, "selected", "切换选中",
                                ButtonOptions{0, ButtonVariant::Secondary, state.selected}))
                         state.selected = !state.selected;
                     ui.Runtime().Draw().BeginDisabled();
                     Button(ui, "disabled", "禁用按钮", 0, true);
                     ui.Runtime().Draw().EndDisabled();
                     if (Button(ui, "long", "过长的按钮文字在固定宽度内省略", 128))
                         ++state.buttonClicks;
                     Divider(ui);
                     Text("点击次数  " + std::to_string(state.buttonClicks));
                     Text(state.selected ? "选中状态  开启" : "选中状态  关闭", true);
                     ui.Runtime().Draw().PushWrap(0);
                     Text("Tab 聚焦、空格激活；按下后移出再释放取消。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{"icons", "Icon / 图标与图标按钮", 360,
                 [&] {
                     for (int i = 0; i <= static_cast<int>(IconName::Palette); ++i)
                     {
                         if (i % 6)
                             ui.Runtime().Draw().Inline();
                         Icon(ui, static_cast<IconName>(i), {.size = 24, .tone = TextTone::Primary});
                     }
                     Divider(ui);
                     if (IconButton(ui, "refresh", IconName::Refresh, {.background = true}))
                         ++state.actions;
                     Tooltip(ui, "refresh-help", "刷新示例");
                     ui.Runtime().Draw().Inline();
                     IconButton(ui, "selected", IconName::Check, {.selected = true});
                     ui.Runtime().Draw().Inline();
                     IconButton(ui, "disabled", IconName::Close, {.disabled = true});
                     Text(ui, "操作次数 " + std::to_string(state.actions), {.tone = TextTone::Muted});
                 }},
        DemoCard{"close", "CloseButton / 独立关闭入口", 200, [&] {
                     if (CloseButton(ui, "close"))
                         ++state.actions;
                     Tooltip(ui, "close-help", "只报告操作，由调用方决定关闭什么内容。");
                     Text(ui, "操作次数 " + std::to_string(state.actions));
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
