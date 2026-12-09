#include "Selection.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/CheckboxGroup.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/RadioGroup.h>
#include <violet_ui/components/Select.h>
namespace violet_ui::example
{
void DrawSelection(Context &ui, SelectionState &state)
{
    if (Button(ui, "reset", "重置选择演示", 140))
        state = {};
    Text(ui, "累计选择变化 " + std::to_string(state.changes + state.edits), {.tone = TextTone::Muted});
    Checkbox(ui, "disabled-all", "整组禁用", state.disabled);
    const FormOptions fields{.labelPosition = LabelPosition::Top};
    constexpr SelectOption choices[]{{1, "balanced", "均衡模式"},
                                     {2, "quality", "画质优先"},
                                     {3, "unavailable", "暂不可用", true},
                                     {4, "performance", "性能优先"}};
    const std::array cards{
        DemoCard{"switch", "Switch / 开关", 330,
                 [&] {
                     Form(ui, "fields", fields, [&](FormContext &form) {
                         FormItem(form, "off", "初始关闭",
                                  [&](float) { state.edits += Switch(ui, "value", state.off); });
                         FormItem(form, "on", "初始开启",
                                  [&](float) { state.edits += Switch(ui, "value", state.on); });
                         FormItem(form, "disabled-off", "禁用 / 关闭",
                                  [&](float) { Switch(ui, "value", state.disabledOff); }, {.disabled = true});
                         FormItem(form, "disabled-on", "禁用 / 开启",
                                  [&](float) { Switch(ui, "value", state.disabledOn); }, {.disabled = true});
                     });
                     Text(std::string("当前值  ") + (state.off ? "ON" : "OFF") + " / " +
                              (state.on ? "ON" : "OFF"),
                          true);
                 }},
        DemoCard{"checkbox", "Checkbox / 复选框", 280,
                 [&] {
                     state.changes += Checkbox(ui, "normal", "可独立勾选的选项", state.checked);
                     Checkbox(ui, "disabled-on", "禁用且选中", state.checkedDisabled, {.disabled = true});
                     bool disabledOff = false;
                     Checkbox(ui, "disabled-off", "禁用且未选中", disabledOff, {.disabled = true});
                     Divider(ui);
                     Text(state.checked ? "当前值  true" : "当前值  false");
                     ui.Runtime().Draw().PushWrap(0);
                     Text("文字与选择框共享点击区域。Tab 聚焦，空格切换。半选示例见多选组。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{"checkbox-group", "CheckboxGroup / 多选组合", 380,
                 [&] {
                     const std::array options{
                         CheckboxOption{1, "read", "读取"}, CheckboxOption{2, "edit", "编辑"},
                         CheckboxOption{3, "export", "导出"}, CheckboxOption{4, "locked", "锁定项", true}};
                     const auto count = std::count_if(state.checkedValues.begin(), state.checkedValues.end(),
                                                      [](int value) { return value >= 1 && value <= 3; });
                     bool all = count == 3;
                     if (Checkbox(ui, "all", "全选可用项", all, {.indeterminate = count > 0 && count < 3}))
                     {
                         state.checkedValues = all ? std::vector<int>{1, 2, 3} : std::vector<int>{};
                         ++state.changes;
                     }
                     state.changes += CheckboxGroup(ui, "values", options, state.checkedValues,
                                                    {.vertical = state.vertical});
                     Divider(ui);
                     Checkbox(ui, "vertical", "纵向排列", state.vertical);
                     Text("已选项数  " + std::to_string(state.checkedValues.size()), true);
                 }},
        DemoCard{"radio", "Radio / 单选项", 260,
                 [&] {
                     for (int value : {1, 2, 3})
                     {
                         const std::string id = "radio-" + std::to_string(value);
                         if (Radio(ui, id.c_str(), "方案 " + std::to_string(value), state.radio == value,
                                   {.disabled = value == 3}))
                         {
                             state.radio = value;
                             ++state.changes;
                         }
                     }
                     Divider(ui);
                     Text("当前方案  " + std::to_string(state.radio));
                     Text("再次点击选中项不会取消选择。", true);
                 }},
        DemoCard{"radio-group", "RadioGroup / 单选组合", 260,
                 [&] {
                     const std::array options{
                         RadioOption{1, "quality", "高质量"}, RadioOption{2, "balanced", "均衡"},
                         RadioOption{3, "fast", "高性能"}, RadioOption{4, "unavailable", "不可用", true}};
                     state.changes +=
                         RadioGroup(ui, "values", options, state.groupRadio, {.vertical = state.vertical});
                     Divider(ui);
                     Text("当前值  " + std::to_string(state.groupRadio));
                     ui.Runtime().Draw().PushWrap(0);
                     Text("组负责互斥选择和排列。窄区域自动换行，单项禁用与整组禁用独立生效。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{"segmented", "Segmented / 分段选择", 300,
                 [&] {
                     const std::array items{SegmentedItem{1, "day", "日"}, SegmentedItem{2, "week", "周"},
                                            SegmentedItem{3, "month", "月"},
                                            SegmentedItem{4, "year", "年", true}};
                     state.changes += Segmented(ui, "period", items, state.segment);
                     Text("当前区间  " + std::to_string(state.segment), true);
                     Divider(ui);
                     Text("整组禁用", true);
                     Segmented(ui, "disabled", items, state.segment, 0, {.disabled = true});
                     ui.Runtime().Draw().PushWrap(0);
                     Text("仅管理选择值，不内置页面。标题放不下时自动改为纵向。", true);
                     ui.Runtime().Draw().PopWrap();
                 }},
        DemoCard{"segmented-vertical", "Segmented / 纵向与窄区域", 300,
                 [&] {
                     const std::array items{SegmentedItem{1, "overview", "概览"},
                                            SegmentedItem{2, "details", "详细信息"},
                                            SegmentedItem{3, "history", "历史记录"}};
                     state.changes +=
                         Segmented(ui, "vertical", items, state.verticalSegment, 0, {.vertical = true});
                     Divider(ui);
                     Text("按当前选择组合内容", true);
                     Text(state.verticalSegment == 1   ? "展示总体数据。"
                          : state.verticalSegment == 2 ? "展示选中项的详细信息。"
                                                       : "展示历史变更。");
                 }},
        DemoCard{"select", "Select / 单选与清空", 340, [&] {
                     Checkbox(ui, "readonly", "只读", state.readOnly);
                     Select(ui, "mode", choices, state.selected, 0,
                            {.placeholder = "请选择运行模式",
                             .clearable = true,
                             .disabled = state.disabled,
                             .readOnly = state.readOnly});
                     Text(ui, state.selected ? "选中值 " + std::to_string(*state.selected) : "当前未选择",
                          {.tone = TextTone::Muted});
                     Text(ui, "支持鼠标、键盘、禁用选项和清空；只读保留原值。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     Select(ui, "empty", {}, state.selected, 0, {.placeholder = "空选项列表"});
                 }}};
    ui.Runtime().Draw().BeginDisabled(state.disabled);
    Cards(ui, cards);
    ui.Runtime().Draw().EndDisabled();
}
} // namespace violet_ui::example
