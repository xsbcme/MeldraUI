#include "ContainerControls.h"
#include "../../DemoCards.h"
#include <array>
#include <meldra/layout/AutoResizer.h>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Collapse.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>

namespace violet_ui::example
{
void DrawContainerControls(Context &ui, ContainerControlsState &state)
{
    Text("拖动菜单边缘观察尺寸变化；滚动条覆盖内容，标题和页脚留在原位。", true);
    const std::array cards{
        DemoCard{"resize", "AutoResizer / 实时可用尺寸", 230,
                 [&] {
                     meldra::layout::AutoResizer(ui.Scale(), [&](meldra::geometry::Size size) {
                         Text("宽度  " + std::to_string(static_cast<int>(size.width)) + " LU");
                         Text("高度  " + std::to_string(static_cast<int>(size.height)) + " LU");
                         Text(size.width < 300 ? "当前布局：窄区域" : "当前布局：宽区域", true);
                         Button(ui, "fill", "填满当前可用宽度", size.width);
                     });
                     Text("只读取当前位置的空间，不创建额外窗口。", true);
                 }},
        DemoCard{"options", "Scrollbar / 内容与样式", 230,
                 [&] {
                     Slider(ui, "rows", state.rows, 1, 30,
                            ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
                     Checkbox(ui, "horizontal", "同时允许横向滚动", state.horizontal);
                     Checkbox(ui, "clearance", "额外正文留白（可选）", state.clearance);
                     Checkbox(ui, "custom", "使用自定义滚动条颜色", state.custom);
                     Text("减少行数可观察滚动条消失，正文宽度不变。", true);
                     Text("滚动条空间由库统一预留，无需手动避让。", true);
                 }},
        DemoCard{"overlay", "Scrollbar / 双轴与自定义内容", 330,
                 [&] {
                     ScrollbarOptions options;
                     options.horizontal = state.horizontal;
                     if (state.custom)
                     {
                         options.thumbColor = meldra::Rgba8(100, 205, 165, 230);
                         options.hoveredColor = meldra::Rgba8(140, 225, 190, 255);
                         options.activeColor = meldra::Rgba8(170, 245, 210, 255);
                     }
                     const auto result = Scrollbar(
                         ui, "scroll", {0, 180},
                         [&] {
                             const float width = state.horizontal
                                                     ? 480.f
                                                     : ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x) -
                                                           (state.clearance ? 12 : 0);
                             for (int i = 0; i < state.rows; ++i)
                             {
                                 ui.Runtime().Draw().PushId(i);
                                 if (Button(ui, "row", "可操作内容  " + std::to_string(i + 1), width))
                                     ++state.clicks;
                                 ui.Runtime().Draw().PopId();
                             }
                         },
                         options);
                     Text("纵向偏移  " + std::to_string(static_cast<int>(result.metrics.offset.y)) + " / " +
                              std::to_string(static_cast<int>(result.metrics.maximum.y)),
                          true);
                     Text("按钮操作  " + std::to_string(state.clicks));
                 }},
        DemoCard{"card", "Card / 固定头尾与正文滚动", 330,
                 [&] {
                     Card(ui, "nested", {ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x), 240},
                          CardSlots{.header = [&] { Text("固定标题"); },
                                    .body =
                                        [&] {
                                            for (int i = 0; i < state.rows; ++i)
                                            {
                                                ui.Runtime().Draw().PushId(i);
                                                if (Button(ui, "item", "正文项目  " + std::to_string(i + 1),
                                                           150))
                                                    ++state.clicks;
                                                ui.Runtime().Draw().PopId();
                                            }
                                        },
                                    .footer = [&] { Text("固定页脚 / 可继续组合按钮", true); }});
                 }},
        DemoCard{"slots", "Card / 插槽组合", 450,
                 [&] {
                     Card(ui, "slotted", {ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x), 360},
                          CardSlots{.header =
                                        [&] {
                                            ui.Runtime().Draw().PushWrap(0);
                                            Text("header / 自定义标题");
                                            ui.Runtime().Draw().PopWrap();
                                        },
                                    .body =
                                        [&] {
                                            ui.Runtime().Draw().PushWrap(0);
                                            Text("body / 自由组合内容", true);
                                            ui.Runtime().Draw().PopWrap();
                                            Form(ui, "inner-form", {.labelPosition = LabelPosition::Top},
                                                 [&](FormContext &inner) {
                                                     FormItem(inner, "name", "独立子表单", [&](float w) {
                                                         Input(ui, "value", state.composedName, w);
                                                     });
                                                 });
                                        },
                                    .footer =
                                        [&] {
                                            if (Button(ui, "save", "确认操作", 0, true))
                                                ++state.cardActionCount;
                                            Text("操作次数  " + std::to_string(state.cardActionCount), true);
                                        }});
                 }},
        DemoCard{"collapse", "Collapse / CollapseItem / 折叠面板", 540, [&] {
                     Checkbox(ui, "disable-collapse", "禁用整个折叠组件", state.collapseDisabled);
                     if (Checkbox(ui, "accordion", "手风琴模式", state.accordion) && state.accordion &&
                         state.expanded.size() > 1)
                         state.expanded.resize(1);
                     const std::array items{
                         CollapseItem{1, "basic", "基础内容",
                                      [&] {
                                          Checkbox(ui, "option", "嵌套复选框", state.nestedChecked);
                                          Progress(ui, "value", state.progress);
                                      }},
                         CollapseItem{2, "nested", "嵌套折叠面板",
                                      [&] {
                                          const std::array nested{CollapseItem{
                                              1, "inner", "内部选项", [&] {
                                                  Slider(ui, "value", state.progress, 0, 1,
                                                         ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
                                              }}};
                                          Collapse(ui, "nested-collapse", nested, state.nestedExpanded);
                                      }},
                         CollapseItem{3, "locked", "禁用的折叠项", [] { Text("锁定内容"); }, true}};
                     Collapse(ui, "panels", items, state.expanded,
                              {.disabled = state.collapseDisabled, .accordion = state.accordion});
                     Divider(ui);
                     Text("展开项数  " + std::to_string(state.expanded.size()), true);
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
