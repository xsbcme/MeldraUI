#include "PopoverControls.h"
#include "../../DemoCards.h"
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/Popover.h>

namespace violet_ui::example
{
namespace
{
void Description(Context &ui, const char *text)
{
    ui.Runtime().Draw().PushWrap(0);
    Text(text, true);
    ui.Runtime().Draw().PopWrap();
}
} // namespace
void DrawPopoverControls(Context &ui, PopoverControlsState &state)
{
    Description(ui,
                "点击入口打开浮层；可操作内部控件，点击外部或按 Esc 关闭。浮层跟随入口，不占卡片布局空间。");
    const std::array cards{
        DemoCard{"basic", "Popover / 自定义交互内容", 240,
                 [&] {
                     Checkbox(ui, "disabled", "禁用此浮层", state.disabled);
                     const auto result = Popover(
                         ui, "settings",
                         {.reference = [&] { return Button(ui, "open", "打开参数面板", 160); },
                          .content =
                              [&](PopoverContext &content) {
                                  Text("即时参数");
                                  Switch(ui, "enabled", state.enabled);
                                  Slider(ui, "strength", state.strength, 0, 1, content.ContentWidth());
                                  if (Button(ui, "close", "完成并关闭", content.ContentWidth(), true))
                                      content.Close();
                              }},
                         {.disabled = state.disabled});
                     Text(result.open ? "状态：已打开" : "状态：已关闭", true);
                     Text(state.enabled ? "功能：启用" : "功能：关闭", true);
                 }},
        DemoCard{
            "nested", "Popover / 嵌套与焦点", 240,
            [&] {
                Popover(ui, "outer",
                        {.reference = [&] { return Button(ui, "open", "打开外层", 160); },
                         .content =
                             [&](PopoverContext &outer) {
                                 Text("外层内容仍可正常操作");
                                 Popover(
                                     ui, "inner",
                                     {.reference = [&] { return Button(ui, "open", "打开子浮层", 150); },
                                      .content =
                                          [&](PopoverContext &inner) {
                                              if (Button(ui, "count", "增加计数", inner.ContentWidth(), true))
                                                  ++state.count;
                                              Text("累计点击  " + std::to_string(state.count));
                                              if (Button(ui, "close", "只关闭子层", inner.ContentWidth()))
                                                  inner.Close();
                                          }},
                                     {.side = PopoverSide::Right, .width = 220});
                                 if (Button(ui, "close-all", "关闭外层及子层", outer.ContentWidth()))
                                     outer.Close();
                             }},
                        {.width = 280});
                Description(ui, "子层可交互；Esc 逐层关闭。点击外层可关闭子层，外层保持打开。");
                Text("子层累计点击  " + std::to_string(state.count), true);
            }},
        DemoCard{"color", "ColorField / 可复用颜色入口", 220,
                 [&] {
                     state.changes += ColorField(ui, "color", state.color, 0, {.label = "强调颜色"});
                     Text("颜色变化  " + std::to_string(state.changes), true);
                     Description(ui, "选色即时生效，点击外部或按 Esc 关闭。");
                 }},
        DemoCard{"custom", "Popover / 自定义表面", 220,
                 [&] {
                     Popover(ui, "plain",
                             {.reference = [&] { return Button(ui, "open", "打开无表面内容", 160); },
                              .content =
                                  [&](PopoverContext &content) {
                                      if (Button(ui, "action", "自定义内容：点击计数 +1",
                                                 content.ContentWidth(), true))
                                          ++state.count;
                                  }},
                             {.side = PopoverSide::Top, .width = 260, .padding = 0, .surface = false});
                     Description(ui, "关闭默认背景与边框，内边距独立设为 0；保留定位、焦点与外部关闭行为。");
                     Text("累计点击  " + std::to_string(state.count), true);
                 }},
        DemoCard{"tooltip", "Tooltip / 文字提示", 380, [&] {
                     Checkbox(ui, "enable-tooltips", "启用以下提示", state.tooltips);
                     if (Button(ui, "trigger", "悬停或聚焦查看提示", 0, true))
                         ++state.tooltipClicks;
                     Tooltip(ui, "button-help",
                             "这是独立的 Tooltip。它附着在前一个控件上，不接管按钮操作，也不抢走键盘焦点。",
                             {.disabled = !state.tooltips});
                     ui.Runtime().Draw().BeginDisabled();
                     Button(ui, "unavailable", "禁用操作也有提示", 0);
                     ui.Runtime().Draw().EndDisabled();
                     Tooltip(ui, "disabled-help", "此操作暂不可用。禁用控件仍可提供原因说明。",
                             {.disabled = !state.tooltips});
                     Text("悬停此说明查看长文本换行", true);
                     Tooltip(ui, "long-help",
                             "提示内容按可用宽度自动换行，大小遵循当前系统 "
                             "DPI。它只显示文字；业务值、触发控件和页面布局仍由各自组件负责。鼠标离开触发项后"
                             "提示消失。",
                             {.disabled = !state.tooltips, .maxWidth = 220});
                     Divider(ui);
                     Text("按钮点击次数  " + std::to_string(state.tooltipClicks));
                     Text("提示默认使用短暂悬停延迟。", true);
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
