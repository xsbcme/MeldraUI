#include "Forms.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Layout.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/containers/Card.h>

namespace violet_ui::example
{
void DrawForms(Context &ui, FormsState &state)
{
    using namespace meldra::layout;
    Node options;
    options.kind = Kind::Row;
    options.spec.wrap = true;
    options.spec.gap = 12;
    options.children.resize(2);
    for (auto &option : options.children)
        option.preferred = {170, MeasureSwitch(ui).preferred.height};
    const float available = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
    Arrange(options, {0, 0, available, Measure(options, available).height});
    DrawLayout(ui, options, [&](size_t index, const Rect &, meldra::Vec2) {
        if (index == 0)
            Switch(ui, "form-disabled", state.formDisabled);
        else
            Switch(ui, "label-position", state.labelsOnTop);
        ui.Runtime().Draw().Inline();
        Text(index == 0 ? "禁用整个表单" : "标签统一置顶");
    });

    const FormOptions formOptions{state.formDisabled,
                                  state.labelsOnTop ? LabelPosition::Top : LabelPosition::Auto, 100, 10};
    const std::array cards{
        DemoCard{"form", "Form / FormItem", 380,
                 [&] {
                     Form(ui, "form", formOptions, [&](FormContext &form) {
                         FormItem(form, "enabled", "启用编辑",
                                  [&](float) { Switch(ui, "value", state.componentEnabled); });
                         FormItem(form, "dependent", "联动字段",
                                  [&](float w) { Input(ui, "value", state.composedName, w); },
                                  {.disabled = !state.componentEnabled});
                         FormItem(form, "override", "本项标签始终置顶",
                                  [&](float w) { InputNumber(ui, "value", state.samples, w); },
                                  {.labelPosition = LabelPosition::Top});
                         FormItem(form, "disabled", "本项禁用",
                                  [&](float) { Switch(ui, "value", state.componentSelected); },
                                  {.disabled = true});
                         Divider(ui);
                         ui.Runtime().Draw().PushWrap(0);
                         Text("父 Form 统一标签宽度和项间距；子项可覆盖标签位置。开启编辑后联动字段可用。",
                              true);
                         ui.Runtime().Draw().PopWrap();
                     });
                 }},
        DemoCard{
            "composition", "组合字段与嵌套", 360,
            [&] {
                Form(ui, "form", formOptions, [&](FormContext &form) {
                    FormItem(form, "action", "组合字段",
                             [&](float w) {
                                 if (Button(ui, "button", "执行", std::max(32.f, w - 50)))
                                     ++state.cardActionCount;
                                 ui.Runtime().Draw().Inline();
                                 Switch(ui, "toggle", state.componentEnabled);
                             },
                             {MeasureButton(ui, "执行").preferred.height});
                    Text(ui, "操作次数 " + std::to_string(state.cardActionCount), {.tone = TextTone::Muted});
                    Card(ui, "nested", "", {ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x), 100}, [&] {
                        Text("无标题 Card");
                        Switch(ui, "value", state.componentEnabled);
                        ui.Runtime().Draw().Inline();
                        Text("嵌套内容");
                    });
                    ui.Runtime().Draw().PushWrap(0);
                    Text("字段可组合多个基础控件；卡片可独立嵌套，空标题不占标题区域。", true);
                    ui.Runtime().Draw().PopWrap();
                });
            }},
        DemoCard{"inheritance", "作用域与禁用继承", 340,
                 [&] {
                     Form(ui, "form", formOptions, [&](FormContext &form) {
                         Form(ui, "disabled-inner", {.disabled = true}, [&](FormContext &inner) {
                             FormItem(inner, "locked", "子表单禁用",
                                      [&](float w) { Input(ui, "value", state.composedName, w); });
                         });
                         FormItem(form, "outside-inner", "子表单外控件",
                                  [&](float w) { Input(ui, "value", state.composedName, w); });
                         Divider(ui);
                         ui.Runtime().Draw().PushWrap(0);
                         Text("结束子表单后恢复父级状态。外层禁用时，嵌套表单与卡片里的控件一起禁用；顶"
                              "部两个开关始终可用。",
                              true);
                         ui.Runtime().Draw().PopWrap();
                     });
                 }},
        DemoCard{"validation", "FormItem / 必填、帮助与校验反馈", 340, [&] {
                     if (Button(ui, "validate", "检查名称", 120))
                         state.validate = true;
                     const bool missing = state.validate && state.name[0] == '\0';
                     Form(ui, "form", {.labelPosition = LabelPosition::Top}, [&](FormContext &form) {
                         FormItem(form, "required", "工作空间名称",
                                  [&](float w) { Input(ui, "value", state.name, w, {}); },
                                  {.required = true,
                                   .status = missing ? FieldStatus::Error : FieldStatus::Default,
                                   .help = "业务自行检查数据，FormItem 负责展示。",
                                   .message = missing ? "名称不能为空" : ""});
                         FormItem(form, "warning", "警告示例",
                                  [&](float w) { Input(ui, "value", state.readOnly, w, {.readOnly = true}); },
                                  {.status = FieldStatus::Warning,
                                   .message = "这是调用方传入的警告，不是组件执行的校验。"});
                     });
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
