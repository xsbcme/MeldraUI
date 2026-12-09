#include "StyleControls.h"
#include "../../DemoCards.h"
#include <algorithm>
#include <array>
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/FormItem.h>
namespace violet_ui::example
{
namespace
{
void Token(Context &ui, FormContext &form, StyleControlsState &state, const char *id, const char *label,
           float &value, float minimum, float maximum)
{
    FormItem(form, id, label,
             [&](float width) { state.pending |= Slider(ui, "value", value, minimum, maximum, width); });
}
void Override(Context &ui, StyleControlsState &state, const char *id, const char *label,
              std::optional<float> &value, float initial, float minimum, float maximum)
{
    ui.Runtime().Draw().PushId(id);
    bool enabled = value.has_value();
    if (Checkbox(ui, "override", label, enabled))
    {
        value = enabled ? std::optional<float>(initial) : std::nullopt;
        state.pending = true;
    }
    if (value)
        state.pending |=
            Slider(ui, "value", *value, minimum, maximum, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
    ui.Runtime().Draw().PopId();
}
void Color(Context &ui, StyleControlsState &state, const char *id, const char *label, meldra::Color &target)
{
    Text(label, true);
    const auto c = meldra::Channels(target);
    ColorRgba value{c.r, c.g, c.b, c.a};
    if (ColorField(ui, id, value, 0, {.label = label}))
    {
        target = meldra::Pack({value.r, value.g, value.b, value.a});
        state.pending = true;
    }
}
} // namespace
void DrawStyleControls(Context &ui, StyleControlsState &state)
{
    if (!state.initialized)
    {
        state.draft = ui.GetTheme();
        state.initialized = true;
    }
    if (Button(ui, "reset-theme", "恢复默认样式", 140))
    {
        state.draft = Theme{};
        state.pending = true;
    }
    Text(ui, "基础值 → 语义/组件覆盖 → 实例 Options。取消覆盖恢复继承；修改在下一帧统一生效。",
         {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
    auto &t = state.draft;
    const std::array cards{
        DemoCard{"palette", "Palette / 色板与语义来源", 400,
                 [&] {
                     Color(ui, state, "primary", "强调色", t.palette.primary);
                     Color(ui, state, "surface", "卡片表面", t.palette.surface);
                     Color(ui, state, "control", "控件底色", t.palette.control);
                     Color(ui, state, "text", "正文颜色", t.palette.text);
                     Color(ui, state, "muted", "辅助文字", t.palette.muted);
                     Color(ui, state, "on-primary", "强调底色上的文字", t.palette.onPrimary);
                     Color(ui, state, "success", "成功", t.palette.success);
                     Color(ui, state, "warning", "警告", t.palette.warning);
                     Color(ui, state, "danger", "错误", t.palette.danger);
                 }},
        DemoCard{"preview", "Preview / 原生字段与自绘控件", 430,
                 [&] {
                     Button(ui, "primary", "强调按钮", 140, true);
                     Button(ui, "secondary", "普通按钮", 140);
                     Button(ui, "selected", "选中按钮", {140, ButtonVariant::Secondary, true});
                     Input(ui, "input", state.text,
                           std::max(1.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)));
                     Switch(ui, "toggle", state.enabled);
                     Checkbox(ui, "check", "选中状态", state.selected);
                     Slider(ui, "value", state.value, 0, 1,
                            std::max(1.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)));
                     Progress(ui, "progress", state.value);
                     ui.Runtime().Draw().BeginDisabled();
                     Button(ui, "disabled", "禁用按钮", 140, true);
                     Input(ui, "disabled-input", state.text,
                           std::max(1.f, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)));
                     ui.Runtime().Draw().EndDisabled();
                     Text(ui, "Tab 查看导航焦点；鼠标悬停、按下分别观察状态。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                 }},
        DemoCard{"spacing", "Spacing / 全部间距档位", 400,
                 [&] {
                     Form(ui, "tokens", {.labelPosition = LabelPosition::Top}, [&](FormContext &form) {
                         Token(ui, form, state, "xxs", "xxs", t.spacing.xxs, 0, 16);
                         Token(ui, form, state, "xs", "xs", t.spacing.xs, 0, 20);
                         Token(ui, form, state, "sm", "sm", t.spacing.sm, 0, 24);
                         Token(ui, form, state, "md", "md", t.spacing.md, 0, 28);
                         Token(ui, form, state, "lg", "lg", t.spacing.lg, 0, 32);
                         Token(ui, form, state, "xl", "xl", t.spacing.xl, 0, 40);
                     });
                 }},
        DemoCard{"geometry", "Radius / Border / 圆角与描边", 420,
                 [&] {
                     Form(ui, "tokens", {.labelPosition = LabelPosition::Top}, [&](FormContext &form) {
                         Token(ui, form, state, "xs", "圆角 xs", t.radii.xs, 0, 14);
                         Token(ui, form, state, "sm", "圆角 sm", t.radii.sm, 0, 14);
                         Token(ui, form, state, "md", "圆角 md", t.radii.md, 0, 20);
                         Token(ui, form, state, "lg", "圆角 lg", t.radii.lg, 0, 24);
                         Token(ui, form, state, "xl", "圆角 xl", t.radii.xl, 0, 28);
                         Token(ui, form, state, "border", "边框宽度", t.border.width, 0, 3);
                         Token(ui, form, state, "focus", "键盘焦点宽度", t.border.focusWidth, 0, 3);
                         Token(ui, form, state, "icon", "图标线宽", t.border.iconWidth, 0, 3);
                     });
                 }},
        DemoCard{"typography", "Typography / 可复用文字等级", 420,
                 [&] {
                     Form(ui, "tokens", {.labelPosition = LabelPosition::Top}, [&](FormContext &form) {
                         Token(ui, form, state, "small", "辅助字号", t.typography.small, 10, 18);
                         Token(ui, form, state, "body", "正文字号", t.typography.body, 12, 22);
                         Token(ui, form, state, "title", "标题字号", t.typography.title, 18, 30);
                         Token(ui, form, state, "brand", "品牌字号", t.typography.brand, 24, 40);
                     });
                     Text(ui, "Small / 辅助", {.size = TextSize::Small});
                     Text(ui, "Body / 正文", {.size = TextSize::Body});
                     Text(ui, "Title / 标题", {.size = TextSize::Title});
                     Text(ui, "VIOLET", {.tone = TextTone::Primary, .size = TextSize::Brand});
                 }},
        DemoCard{"status-preview", "Status / 跨组件语义一致", 430,
                 [&] {
                     Tag(ui, "primary-tag", "强调", {.tone = TagTone::Primary});
                     Tag(ui, "success-tag", "成功", {.tone = TagTone::Success});
                     Tag(ui, "warning-tag", "警告", {.tone = TagTone::Warning});
                     Tag(ui, "error-tag", "错误", {.tone = TagTone::Danger});
                     Alert(ui, "success-alert", "成功反馈", "与标签、消息共用成功表面语义。",
                           {.tone = TextTone::Success});
                     if (Button(ui, "success-message", "显示成功消息", 140))
                         ui.Messages().Success("观察相同的语义背景");
                     Text(ui, "说明文字可以使用独立的辅助字号。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap, .size = TextSize::Small});
                 }},
        DemoCard{
            "components", "Components / 覆盖与恢复继承", 440,
            [&] {
                Text(ui, "勾选启用组件覆盖，取消后跟随基础值。",
                     {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                Override(ui, state, "control-height", "字段高度", t.components.control.height, 26, 26, 44);
                Override(ui, state, "control-padding", "字段内边距", t.components.control.paddingX,
                         t.spacing.sm, 0, 24);
                Override(ui, state, "button-height", "按钮高度", t.components.button.height, 30, 26, 48);
                Override(ui, state, "card-padding", "卡片内边距", t.components.card.padding, t.spacing.md, 0,
                         28);
                Override(ui, state, "form-gap", "表单项间距", t.components.form.itemGap, t.spacing.sm, 0, 24);
                Override(ui, state, "popover-radius", "气泡圆角", t.components.popover.radius, t.radii.md, 0,
                         20);
            }},
        DemoCard{"states", "State / 语义覆盖与交互状态", 440, [&] {
                     bool selected = t.colors.selected.has_value();
                     if (Checkbox(ui, "selected-color", "选中背景独立覆盖", selected))
                     {
                         t.colors.selected =
                             selected ? std::optional<meldra::Color>(t.palette.control) : std::nullopt;
                         state.pending = true;
                     }
                     if (t.colors.selected)
                         Color(ui, state, "selected-edit", "编辑选中背景", *t.colors.selected);
                     bool success = t.colors.status.success.surface.has_value();
                     if (Checkbox(ui, "success-surface", "成功状态表面独立覆盖", success))
                     {
                         t.colors.status.success.surface =
                             success ? std::optional<meldra::Color>(t.palette.control) : std::nullopt;
                         state.pending = true;
                     }
                     if (t.colors.status.success.surface)
                         Color(ui, state, "success-edit", "编辑成功背景", *t.colors.status.success.surface);
                     Form(ui, "tokens", {.labelPosition = LabelPosition::Top}, [&](FormContext &form) {
                         Token(ui, form, state, "disabled-alpha", "禁用透明度", t.state.disabledAlpha, 0, 1);
                         Token(ui, form, state, "response", "动效响应（0 即时）", t.motion.response, 0, 30);
                     });
                 }}};
    Cards(ui, cards);
}
} // namespace violet_ui::example
