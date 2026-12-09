#include "ColorControls.h"
#include "../../DemoCards.h"
#include <array>
#include <cstdio>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/FormItem.h>

namespace violet_ui::example
{
namespace
{
void Describe(Context &ui, const ColorRgba &value)
{
    char text[128];
    std::snprintf(text, sizeof(text), "RGBA  %.3f / %.3f / %.3f / %.3f", value.r, value.g, value.b, value.a);
    ui.Runtime().Draw().PushWrap(0);
    Text(text, true);
    ui.Runtime().Draw().PopWrap();
}
} // namespace
void DrawColorControls(Context &ui, ColorControlsState &state)
{
    if (Button(ui, "reset-colors", "重置颜色演示", 140))
        state = {};
    ui.Runtime().Draw().PushWrap(0);
    Text("直接拖动选色区域、色相和透明度条；下方数值支持键盘输入，范围为 0–255。", true);
    ui.Runtime().Draw().PopWrap();
    const std::array cards{
        DemoCard{"field", "ColorField / 当前颜色与透明度", 320,
                 [&] {
                     state.changes += ColorField(ui, "color", state.color, 0, {.label = "强调颜色"});
                     ColorField(ui, "narrow", state.rgb, 148, {.label = "窄宽度颜色"});
                     ColorField(ui, "readonly", state.locked, 0, {.readOnly = true, .label = "只读颜色"});
                     ColorField(ui, "disabled", state.locked, 0, {.disabled = true, .label = "禁用颜色"});
                     Text(ui, "色块左侧为原色，右侧为实际透明效果；只读仍可展开查看。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"rgba", "ColorPicker / RGBA 颜色面板", 540,
                 [&] {
                     Checkbox(ui, "disabled", "禁用此颜色面板", state.disabled);
                     state.changes += ColorPicker(ui, "color", state.color, 0, {.disabled = state.disabled});
                     Describe(ui, state.color);
                     Text("累计变化  " + std::to_string(state.changes), true);
                 }},
        DemoCard{"disabled", "ColorPicker / 禁用状态", 540,
                 [&] {
                     Text("祖先禁用优先，拖动和输入都不改变颜色。", true);
                     ui.Runtime().Draw().BeginDisabled();
                     ColorPicker(ui, "color", state.locked);
                     ui.Runtime().Draw().EndDisabled();
                     Describe(ui, state.locked);
                 }},
        DemoCard{"rgb", "ColorPicker / RGB 模式", 540,
                 [&] {
                     ColorPicker(ui, "color", state.rgb, 0, {.alpha = false});
                     Describe(ui, state.rgb);
                     ui.Runtime().Draw().PushWrap(0);
                     Text("透明度编辑关闭，仍预览实际透明效果；调用方原有的 A = 0.35 保持不变。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{"form", "ColorPicker / Form 组合", 600, [&] {
                     Checkbox(ui, "disable-form", "禁用整个表单", state.formDisabled);
                     Form(ui, "form", {.disabled = state.formDisabled, .labelPosition = LabelPosition::Top},
                          [&](FormContext &form) {
                              FormItem(form, "accent", "强调颜色",
                                       FormItemSlots{.content =
                                                         [&](float available) {
                                                             ColorField(ui, "color", state.formColor,
                                                                        available, {.label = "强调颜色"});
                                                         },
                                                     .measure =
                                                         [&](float available) {
                                                             return MeasureColorField(ui, available);
                                                         }});
                          });
                     Describe(ui, state.formColor);
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
