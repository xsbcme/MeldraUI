#include "Status.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Layout.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/components/Empty.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/Loading.h>
namespace violet_ui::example
{
namespace
{
void Centered(Context &ui, float width, ControlSize size, const std::function<void()> &content)
{
    using namespace meldra::layout;
    Node row;
    row.kind = Kind::Row;
    row.spec.justify = Justify::Center;
    Node child;
    child.preferred = size.preferred;
    child.spec.width.min = size.minimum.width;
    child.spec.width.shrink = 0;
    row.children.push_back(child);
    Arrange(row, {0, 0, width, Measure(row, width).height});
    DrawLayout(ui, row, [&](size_t, const Rect &, meldra::Vec2) { content(); });
}
} // namespace
void DrawStatus(Context &ui, StatusState &state)
{
    if (Button(ui, "reset", "重置反馈演示", 140))
        state = {};
    const std::array cards{
        DemoCard{"progress", "Progress / 进度显示", 380,
                 [&] {
                     Slider(ui, "progress-value", state.progress, 0, 1,
                            ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
                     Tooltip(ui, "slider-help", "拖动圆形手柄，观察下方进度变化。", {});
                     Text("普通 / 跟随滑块", true);
                     Progress(ui, "normal", state.progress);
                     Text("成功 / 100%", true);
                     Progress(ui, "success", 1, 0, {.status = ProgressStatus::Success});
                     Text("警告 / 65%", true);
                     Progress(ui, "warning", 0.65f, 0, {.status = ProgressStatus::Warning});
                     Text("错误 / 25%", true);
                     Progress(ui, "error", 0.25f, 0, {.status = ProgressStatus::Error});
                     Text("空进度 / 隐藏数值", true);
                     Progress(ui, "empty", 0, 0, {.showValue = false});
                 }},
        DemoCard{"spinner", "Spinner / 加载指示", 180,
                 [&] {
                     Spinner(ui);
                     ui.Runtime().Draw().Inline();
                     Spinner(ui, {.size = 28, .speed = .5, .tone = TextTone::Success});
                     Text(ui, "只显示状态，不执行后台工作。", {.tone = TextTone::Muted});
                 }},
        DemoCard{"loading", "Loading / 区域加载与阻止交互", 340,
                 [&] {
                     Checkbox(ui, "active", "加载中", state.loading);
                     Checkbox(ui, "blocking", "加载时阻止内容交互", state.blocking);
                     Loading(ui, "region",
                             {std::max(1.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)), 160},
                             state.loading,
                             [&] {
                                 Text(ui, "这里是原来的内容");
                                 if (Button(ui, "action", "内容操作", 140))
                                     ++state.actions;
                                 Text(ui, "操作次数 " + std::to_string(state.actions));
                             },
                             {.blocking = state.blocking, .text = "正在加载示例数据…"});
                 }},
        DemoCard{"empty", "Empty / 空状态与操作插槽", 360,
                 [&] {
                     Empty(ui, "records", {.description = "没有匹配的记录。可以调整筛选条件后重试。"},
                           {.actions = [&](float width) {
                               auto size = MeasureButton(ui, "重新加载");
                               size.preferred.width = std::max(120.f, size.minimum.width);
                               Centered(ui, width, size, [&] {
                                   if (Button(ui, "retry", "重新加载", size.preferred.width))
                                   {
                                       state.loading = true;
                                       ++state.actions;
                                   }
                               });
                           }});
                     Divider(ui);
                     Empty(ui, "custom", {.description = "支持自定义插画"},
                           {.illustration = [&](float width) {
                               Centered(ui, width, MeasureIcon(ui, {.size = 36}),
                                        [&] { Icon(ui, IconName::Search, {.size = 36}); });
                           }});
                 }},
        DemoCard{"alert", "Alert / 页面内持续反馈", 420, [&] {
                     Alert(ui, "info", "提示", "这条提示留在页面中。", {.tone = TextTone::Primary});
                     Alert(ui, "success", "成功", "语义配色来自本产品 Theme。", {.tone = TextTone::Success});
                     Alert(ui, "warning", "警告", "较长的描述会按实际可用宽度换行。",
                           {.tone = TextTone::Warning});
                     if (state.alert && Alert(ui, "error", "错误", "关闭结果交给调用方处理。",
                                              {.tone = TextTone::Danger, .closable = true}))
                         state.alert = false;
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
