#include "Navigation.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Dropdown.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/components/Tabs.h>
namespace violet_ui::example
{
void DrawNavigation(Context &ui, NavigationState &state)
{
    if (Button(ui, "reset", "重置导航演示", 140))
        state = {};
    constexpr NavigationItem navigation[]{{1, "overview", "概览", IconName::Grid},
                                          {2, "settings", "设置", IconName::Settings},
                                          {3, "disabled", "锁定项", IconName::Folder, true}};
    const std::array cards{
        DemoCard{"navigation", "NavigationMenu / 横向与纵向组合", 400,
                 [&] {
                     NavigationMenu(ui, "horizontal", navigation, state.navigation, 0, {.horizontal = true});
                     Divider(ui);
                     NavigationGroup(ui, "section", "工作空间",
                                     [&] { NavigationMenu(ui, "vertical", navigation, state.navigation); });
                     Text(ui, "同一份调用方选中值；可以放入侧栏、Card 或折叠分组。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"dropdown", "Dropdown / 操作菜单", 340,
                 [&] {
                     Checkbox(ui, "disable-dropdown", "禁用操作菜单", state.disabled);
                     constexpr DropdownItem actions[]{
                         {10, "refresh", "刷新", false, false, IconName::Refresh},
                         {20, "copy", "复制配置", false, false, IconName::Folder},
                         {30, "unavailable", "不可用操作", true, false, IconName::Settings},
                         {40, "remove", "移除示例", false, true, IconName::Close, TextTone::Danger}};
                     if (const auto action = Dropdown(ui, "actions", actions,
                                                      [&] { return Button(ui, "trigger", "更多操作", 140); },
                                                      {.disabled = state.disabled}))
                     {
                         state.lastAction = *action;
                         ++state.actionCount;
                     }
                     Text(ui,
                          "操作标识 " + std::to_string(state.lastAction) + "，触发 " +
                              std::to_string(state.actionCount) + " 次",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     Text(ui, "组件只返回标识，示例负责处理。操作与数据选择分别组合。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{
            "tabs", "Tabs / TabPane / 标签页", 540,
            [&] {
                Checkbox(ui, "disable-tabs", "禁用整个标签组件", state.tabsDisabled);
                Text(ui, "单行溢出用箭头浏览；正文独立滚动。缩窄菜单后可查看箭头。",
                     {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                if (Button(ui, "reveal-tab", "跳到末尾标签", 160))
                    state.tab = 4;
                const std::array panes{
                    TabPane{1, "overview", "概览与状态",
                            [&] {
                                Text("概览内容只在选中时绘制。", true);
                                Checkbox(ui, "enabled", "允许编辑详细信息", state.paneEnabled);
                                Progress(ui, "value", state.progress);
                                for (int i = 0; i < 30; ++i)
                                    Text("滚动正文时，上方标签栏保持固定。", true);
                            }},
                    TabPane{2, "details", "详细信息",
                            [&] {
                                Form(ui, "details-form",
                                     {.disabled = !state.paneEnabled, .labelPosition = LabelPosition::Top},
                                     [&](FormContext &form) {
                                         FormItem(form, "name", "名称", [&](float width) {
                                             Input(ui, "value", state.paneName, width);
                                         });
                                         FormItem(form, "progress", "进度", [&](float width) {
                                             Slider(ui, "value", state.progress, 0, 1, width);
                                         });
                                     });
                            }},
                    TabPane{3, "locked", "锁定标签", [] { Text("不可通过用户操作切到此页。"); }, true},
                    TabPane{4, "history", "变更与记录", [] { Text("外部切换自动显示当前标签。", true); }}};
                Tabs(ui, "content-tabs", panes, state.tab, {.disabled = state.tabsDisabled, .height = 0.f});
            },
            true, false}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
