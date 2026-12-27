#include "ContainerControls.h"
#include "../../DemoCards.h"
#include <array>
#include <meldra/layout/AutoResizer.h>
#include <meldra/layout/Grid.h>
#include <string>
#include <violet_ui/Layout.h>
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
        DemoCard{"grid", "Card 尺寸参数 / 通用 Grid 布局", 620,
                 [&] {
                     namespace l = meldra::layout;
                     Checkbox(ui, "masonry", "最短列瀑布流（默认按行等高）", state.masonry);
                     Checkbox(ui, "middle", "显示中间项目", state.showMiddle);
                     const auto textOptions = [](float width) {
                         return TextOptions{
                             .layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed};
                     };
                     const auto card = [&](std::string_view value) {
                         return CardSlots{
                             .body =
                                 [&ui, value, textOptions] {
                                     Text(ui, value,
                                          textOptions(ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)));
                                 },
                             .measureBody =
                                 [&ui, value, textOptions](float width) {
                                     return MeasureText(ui, value, textOptions(width)).preferred.height;
                                 }};
                     };
                     const auto natural =
                         card("自然高度由 height=Auto 表达；同一 Card 也支持 Fixed、Fill 和 min/max。"
                              "正文按实际宽度换行，卡片计入自己的内边距、分隔线和轨道。");
                     Card(ui, "natural", natural, {.height = {l::Sizing::Auto}});
                     const std::array slots{
                         card("较长内容：按行模式让同一行的自动高度项目等高；瀑布流将下一项放到当前最短列。"
                              "纯几何布局不依赖卡片、主题或业务状态。"),
                         card("中等内容：隐藏后不保留空格和间距。")};
                     const std::string_view plain = "普通文字：也可以参与同一个布局，不需要 Card 外壳。";
                     std::vector<l::Node> items(3);
                     for (std::size_t i = 0; i < slots.size(); ++i)
                         items[i].measure = [&, i](float width) { return MeasureCard(ui, width, slots[i]); };
                     items[1].visible = state.showMiddle;
                     items[2].measure = [&](float width) {
                         return MeasureText(ui, plain, textOptions(width)).preferred;
                     };
                     auto grid = l::Grid(std::move(items), ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x),
                                         {.minimumColumnWidth = 160,
                                          .gap = ui.GetTheme().spacing.lg,
                                          .mode = state.masonry ? l::GridMode::Masonry : l::GridMode::Rows});
                     const char *ids[]{"long", "medium"};
                     DrawLayout(ui, grid.root, [&](std::size_t group, const l::Rect &, meldra::Vec2) {
                         DrawLayout(
                             ui, grid.root.children[group],
                             [&](std::size_t cell, const l::Rect &rect, meldra::Vec2) {
                                 const auto i = grid.indices[group][cell];
                                 if (i < slots.size())
                                     Card(ui, ids[i], meldra::Vec2{rect.width, rect.height}, slots[i]);
                                 else
                                     Text(ui, plain, textOptions(rect.width));
                             },
                             l::LayoutAnchor::Border);
                     });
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
