#include "Display.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Badge.h>
#include <violet_ui/components/FormItem.h>
namespace violet_ui::example
{
void DrawDisplay(Context &ui, DisplayState &state)
{

    const std::array cards{
        DemoCard{"text", "Text / 语义颜色", 230,
                 [&] {
                     Text(ui, "普通文字");
                     Text(ui, "辅助说明", {.tone = TextTone::Muted});
                     Text(ui, "强调文字", {.tone = TextTone::Primary});
                     Text(ui, "操作成功", {.tone = TextTone::Success});
                     Text(ui, "需要关注", {.tone = TextTone::Warning});
                     Text(ui, "发生错误", {.tone = TextTone::Danger});
                 }},
        DemoCard{"wrapping", "Text / 换行与单行截断", 230,
                 [&] {
                     const float width = std::min(200.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
                     Text(ui, "这是一段自动换行的文本，随着卡片宽度变化重新排版，保持字号可读。",
                          {.layout = TextLayout::Wrap, .width = width});
                     Divider(ui);
                     Text(ui, "单行省略：内容超过分配宽度后显示省略号，不缩小文字。",
                          {.layout = TextLayout::Ellipsis, .width = width});
                     Text(ui, "单行裁剪：超出的内容直接裁剪，保持外部布局占位。",
                          {.tone = TextTone::Muted, .layout = TextLayout::SingleLine, .width = width});
                 }},
        DemoCard{"avatars", "Avatar / 形状与尺寸", 230,
                 [&] {
                     Avatar(ui, "small", "AB", {.size = 28});
                     ui.Runtime().Draw().Inline();
                     Avatar(ui, "medium", "林", {.size = 40});
                     ui.Runtime().Draw().Inline();
                     Avatar(ui, "large", "UI", {.size = 56});
                     ui.Runtime().Draw().Gap();
                     Avatar(ui, "square", "VK", {.size = 40, .shape = AvatarShape::Square});
                     ui.Runtime().Draw().Inline();
                     Avatar(ui, "empty", "", {.size = 40, .shape = AvatarShape::Square});
                     Text(ui, "文字回退、空值占位；图片由接入方提供。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"composition", "Avatar + Badge / 组合与禁用", 230,
                 [&] {
                     Badge(ui, "profile", 3, [&] { Avatar(ui, "avatar", "VL", {.size = 48}); });
                     Text(ui, "Violet workspace", {.tone = TextTone::Primary});
                     ui.Runtime().Draw().BeginDisabled();
                     Avatar(ui, "disabled", "离", {.size = 40});
                     ui.Runtime().Draw().Inline();
                     Text(ui, "继承外层禁用透明度");
                     ui.Runtime().Draw().EndDisabled();
                     Text(ui, "头像本身不捕获点击，操作入口由按钮等组件组合。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"tag", "Tag / 状态标签", 280,
                 [&] {
                     Tag(ui, "neutral", "默认状态");
                     Tag(ui, "primary", "进行中", {.tone = TagTone::Primary});
                     Tag(ui, "success", "已完成", {.tone = TagTone::Success});
                     Tag(ui, "warning", "等待处理", {.tone = TagTone::Warning});
                     Tag(ui, "danger", "执行失败", {.tone = TagTone::Danger});
                     Text("标签只展示状态，不承担按钮操作。", true);
                 }},
        DemoCard{
            "badge", "Badge / 附着计数", 280,
            [&] {
                Slider(ui, "messages", state.messages, 0, 150,
                       ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
                Checkbox(ui, "dot", "显示为圆点", state.badgeDot);
                Badge(ui, "messages-badge", state.messages,
                      [&] {
                          if (Button(ui, "messages", "消息", 80))
                              ++state.messageActions;
                      },
                      {.dot = state.badgeDot});
                Tooltip(
                    ui, "badge-help",
                    "Badge 组合调用方的内容插槽，按钮操作仍由按钮负责。计数超过 99 显示 99+；0 默认隐藏。",
                    {});
                Text("按钮点击次数  " + std::to_string(state.messageActions), true);
                Badge(ui, "zero", 0, [&] { Text("零值也可显式展示"); }, {.showZero = true});
            }},
        DemoCard{"text-divider", "Text / 文本 · Divider / 分隔线", 260, [&] {
                     Text("普通文本");
                     Text("次要说明文本", true);
                     Divider(ui);
                     ui.Runtime().Draw().PushWrap(0);
                     Text("这是一段跟随可用宽度换行的文字。文本与分隔线可独立组合，不依赖表单。 ");
                     ui.Runtime().Draw().PopWrap();
                     Divider(ui);
                     Text("徽标按钮操作次数  " + std::to_string(state.messageActions));
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
