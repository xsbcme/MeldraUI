#include "Inputs.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>

namespace violet_ui::example
{
void DrawInputs(Context &ui, InputsState &state)
{
    if (Button(ui, "reset", "重置输入演示", 140))
        state = {};
    Text(ui, "基础输入累计变更 " + std::to_string(state.edits), {.tone = TextTone::Muted});
    Checkbox(ui, "disabled", "禁用高级输入示例", state.disabled);
    const FormOptions fields{.labelPosition = LabelPosition::Top};
    const std::array cards{
        DemoCard{"input", "Input / 文本输入", 260,
                 [&] {
                     Form(ui, "fields", fields, [&](FormContext &form) {
                         FormItem(form, "normal", "可编辑文本",
                                  [&](float w) { state.edits += Input(ui, "value", state.text, w); });
                         FormItem(form, "disabled", "禁用文本",
                                  [&](float w) { Input(ui, "value", state.disabledText, w); },
                                  {.disabled = true});
                     });
                     Divider(ui);
                     ui.Runtime().Draw().PushWrap(0);
                     Text(std::string("当前文本  ") + state.text.data());
                     Text("支持原生选区、复制粘贴及键盘编辑。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{
            "text", "Input / 占位、清空、密码与只读", 360,
            [&] {
                Form(ui, "fields", {.disabled = state.disabled, .labelPosition = LabelPosition::Top},
                     [&](FormContext &form) {
                         FormItem(
                             form, "name", "名称",
                             {.content =
                                  [&](float w) {
                                      const auto r =
                                          Input(ui, "value", state.name, w,
                                                {.placeholder = "输入名称，Enter 提交", .clearable = true});
                                      state.changes += r.changed;
                                      state.submissions += r.submitted;
                                  },
                              .measure = [&](float w) { return MeasureInput(ui, w, {.clearable = true}); }},
                             {.help = "清空与提交分别报告；输入仍逐帧更新调用方缓冲区。"});
                         Checkbox(ui, "show-password", "显示密码", state.showPassword);
                         FormItem(form, "password", "密码", [&](float w) {
                             Input(ui, "value", state.secret, w, {.password = !state.showPassword});
                         });
                         FormItem(
                             form, "readonly", "只读",
                             {.content =
                                  [&](float w) {
                                      Input(ui, "value", state.readOnly, w,
                                            {.readOnly = true, .clearable = true});
                                  },
                              .measure = [&](float w) { return MeasureInput(ui, w, {.clearable = true}); }});
                     });
                Text(ui,
                     "变更 " + std::to_string(state.changes) + " 次，提交 " +
                         std::to_string(state.submissions) + " 次",
                     {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
            }},
        DemoCard{"keybind", "Keybind / 按键绑定", 310,
                 [&] {
                     Form(ui, "fields", {.disabled = state.disabled, .labelPosition = LabelPosition::Top},
                          [&](FormContext &form) {
                              FormItem(form, "binding", "键盘 / 鼠标 / 组合键",
                                       {.content =
                                            [&](float w) {
                                                const auto result = Keybind(ui, "value", state.binding, w);
                                                state.bindingChanges += result.changed;
                                                state.bindingSubmissions += result.submitted;
                                            },
                                        .measure = [&](float w) { return MeasureKeybind(ui, w); }},
                                       {.help = "点击录入，松开保存，Esc 取消；右侧 × 清除。"});
                              FormItem(form, "shortcut", "仅键盘",
                                       {.content =
                                            [&](float w) {
                                                Keybind(ui, "value", state.shortcut, w,
                                                        {.allowMouse = false});
                                            },
                                        .measure = [&](float w) { return MeasureKeybind(ui, w); }});
                              FormItem(form, "readonly-binding", "只读",
                                       {.content =
                                            [&](float w) {
                                                Keybind(ui, "value", state.binding, w, {.readOnly = true});
                                            },
                                        .measure = [&](float w) { return MeasureKeybind(ui, w); }});
                          });
                     Text(ui,
                          "实际修改 " + std::to_string(state.bindingChanges) + " 次，录入完成 " +
                              std::to_string(state.bindingSubmissions) + " 次",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"textarea", "Textarea / 多行编辑", 300,
                 [&] {
                     Textarea(ui, "notes", state.notes,
                              std::max(1.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)),
                              {.height = 150, .disabled = state.disabled});
                     Text(ui, "Enter 换行；字段内部滚动。原生编辑负责选择、撤销、剪贴板和输入法。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"number", "InputNumber / 数字输入", 350,
                 [&] {
                     Form(ui, "fields", fields, [&](FormContext &form) {
                         FormItem(form, "integer", "整数", [&](float w) {
                             state.edits += InputNumber(ui, "value", state.integer, w);
                         });
                         FormItem(form, "decimal", "浮点数", [&](float w) {
                             state.edits += InputNumber(ui, "value", state.decimal, w);
                         });
                         FormItem(form, "disabled-integer", "禁用整数",
                                  [&](float w) { InputNumber(ui, "value", state.disabledInteger, w); },
                                  {.disabled = true});
                         FormItem(form, "disabled-decimal", "禁用浮点数",
                                  [&](float w) { InputNumber(ui, "value", state.disabledDecimal, w); },
                                  {.disabled = true});
                     });
                     Text("整数值  " + std::to_string(state.integer), true);
                     Text("浮点值  " + std::to_string(state.decimal), true);
                 }},
        DemoCard{
            "numbers", "InputNumber / 范围、步进与提交", 360,
            [&] {
                Form(ui, "fields", {.disabled = state.disabled, .labelPosition = LabelPosition::Top},
                     [&](FormContext &form) {
                         FormItem(
                             form, "quantity", "数量（0–10，步长 1）",
                             {.content =
                                  [&](float w) {
                                      InputNumber(ui, "value", state.quantity, w,
                                                  {.minimum = 0, .maximum = 10, .step = 1});
                                  },
                              .measure = [&](float w) { return MeasureInputNumber(ui, w, {.step = 1}); }});
                         FormItem(
                             form, "amount", "金额（Enter 提交，0–100）",
                             {.content =
                                  [&](float w) {
                                      InputNumber(ui, "value", state.amount, w,
                                                  {.commitOnEnter = true,
                                                   .minimum = 0,
                                                   .maximum = 100,
                                                   .step = .25,
                                                   .precision = 2});
                                  },
                              .measure = [&](float w) { return MeasureInputNumber(ui, w, {.step = .25}); }});
                         FormItem(form, "readonly", "只读金额", [&](float w) {
                             InputNumber(ui, "value", state.amount, w, {.readOnly = true});
                         });
                     });
                Text(ui, "合法编辑按范围收敛；Esc 或失焦丢弃尚未提交的草稿。",
                     {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
            }},
        DemoCard{
            "slider", "Slider / 滑块", 350, [&] {
                Form(ui, "fields", fields, [&](FormContext &form) {
                    FormItem(form, "integer", "整数 / 0—100", [&](float w) {
                        state.edits += Slider(ui, "value", state.integerSlider, 0, 100, w);
                    });
                    FormItem(form, "decimal", "浮点数 / 0—1", [&](float w) {
                        state.edits += Slider(ui, "value", state.decimalSlider, 0.f, 1.f, w);
                    });
                    FormItem(form, "disabled-integer", "禁用整数",
                             [&](float w) { Slider(ui, "value", state.disabledIntegerSlider, 0, 100, w); },
                             {.disabled = true});
                    FormItem(form, "disabled-decimal", "禁用浮点数",
                             [&](float w) { Slider(ui, "value", state.disabledDecimalSlider, 0.f, 1.f, w); },
                             {.disabled = true});
                });
                ui.Runtime().Draw().PushWrap(0);
                Text("连续轨道、圆形手柄和数值；拖动或用方向键调整。", true);
                ui.Runtime().Draw().PopWrap();
            }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
