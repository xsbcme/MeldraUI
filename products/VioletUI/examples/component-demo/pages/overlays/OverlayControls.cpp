#include "OverlayControls.h"
#include "../../DemoCards.h"
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/ConfirmDialog.h>
#include <violet_ui/components/Form.h>
#include <violet_ui/components/FormItem.h>
namespace violet_ui::example
{
void DrawOverlayControls(Context &ui, OverlayControlsState &state)
{
    const std::array cards{
        DemoCard{"messages", "API 消息提示", 420,
                 [&] {
                     Text(ui, "最多保留三条消息，超出立即关闭最旧一条；悬停暂停，默认三秒关闭。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     if (Button(ui, "preview-all", "连续推送四条消息", 150))
                     {
                         ui.Messages().Info("提示：这是一条普通消息", {.duration = 6, .showClose = true});
                         ui.Messages().Success("成功：设置已保存", {.duration = 6, .showClose = true});
                         ui.Messages().Warning("警告：请检查当前输入", {.duration = 6, .showClose = true});
                         ui.Messages().Error("错误：操作未完成，请重试", {.duration = 6, .showClose = true});
                     }
                     if (Button(ui, "info", "普通消息", 150))
                         ui.Messages().Info("这是一条提示消息");
                     if (Button(ui, "success", "成功消息", 150, true))
                         ui.Messages().Success("设置已保存");
                     if (Button(ui, "warning", "警告消息", 150))
                         ui.Messages().Warning("请检查当前输入", {.showClose = true});
                     if (Button(ui, "error", "错误消息", 150))
                         ui.Messages().Error("操作未完成，请重试", {.showClose = true});
                     if (Button(ui, "group", "合并相同消息", 150))
                         ui.Messages().Info("同一任务的重复提示", {.grouping = true});
                     if (Button(ui, "persistent", "常驻消息", 150))
                         state.persistent = ui.Messages().Info(
                             "可用关闭按钮或 API 移除", {.duration = 0, .showClose = true, .grouping = true});
                     if (Button(ui, "clear", "清空消息", 150))
                         ui.Messages().CloseAll();
                 }},
        DemoCard{"dialogs", "菜单内弹窗", 380, [&] {
                     Text(ui, "每次打开自动居中；可拖动空白区域，内容控件正常操作。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     Form(ui, "dialog-options", {}, [&](FormContext &form) {
                         FormItem(form, "movable", "允许拖拽",
                                  [&](float) { Switch(ui, "value", state.movable); });
                     });
                     if (Button(ui, "open", "打开弹窗", 150, true))
                         state.dialog.open = true;
                     Text(ui, "确认次数：" + std::to_string(state.confirmed));
                     Text(ui, "标题和操作区固定；正文弹性伸展，超出后独立滚动。",
                          {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                     if (Button(ui, "confirm-dialog", "打开确认框", 150))
                         state.confirmation.open = true;
                     Text(ui, "已确认：" + std::to_string(state.accepted) + " / 已取消：" +
                                  std::to_string(state.cancelled));
                 }}};
    Cards(ui, cards);
}
void DrawOverlayDialogs(Context &ui, OverlayControlsState &state)
{
    Dialog(ui, "settings-dialog", "编辑工作空间", state.dialog,
           {.content =
                [&](DialogContext &dialog) {
                    Text(ui, "公共层负责容器机制，当前表面由 VioletUI 绘制。",
                         {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
                    Form(ui, "settings", {}, [&](FormContext &form) {
                        FormItem(form, "name", "工作空间名称",
                                 [&](float w) { Input(ui, "value", state.name, w); });
                        FormItem(form, "enabled", "启用功能",
                                 [&](float) { Switch(ui, "value", state.enabled); });
                    });
                    if (Button(ui, "nested", "打开嵌套弹窗", 160))
                        state.nested.open = true;
                    for (int i = 0; i < 12; ++i)
                        Text(ui, "可滚动的自定义正文 " + std::to_string(i + 1));
                    Dialog(ui, "nested-dialog", "嵌套弹窗", state.nested,
                           {.content =
                                [&](DialogContext &) {
                                    Text(ui, "嵌套层沿用原生焦点和弹窗栈。", {.layout = TextLayout::Wrap});
                                },
                            .footer =
                                [&](DialogContext &nested) {
                                    if (DialogActions(ui, "actions",
                                                      {.confirmText = "关闭本层", .showCancel = false}) ==
                                        DialogResult::Confirmed)
                                        nested.Close();
                                }},
                           {.width = 340, .height = 210, .movable = state.movable});
                    (void)dialog;
                },
            .footer =
                [&](DialogContext &dialog) {
                    const auto action =
                        DialogActions(ui, "actions", {.confirmText = "确认保存", .cancelText = "关闭"});
                    if (action == DialogResult::Confirmed)
                    {
                        ++state.confirmed;
                        ui.Messages().Success("工作空间设置已确认");
                        dialog.Close();
                    }
                    if (action == DialogResult::Cancelled)
                        dialog.Close();
                }},
           {.width = 480, .height = 360, .movable = state.movable});
    const auto result = ConfirmDialog(
        ui, "confirmation", "确认应用设置",
        "确定要应用当前工作空间设置吗？\n确认后更新演示计数，取消将保留现有状态。", state.confirmation,
        {.dialog = {.width = 400, .height = 224, .movable = state.movable},
         .actions = {.confirmText = "确认应用", .cancelText = "取消"}});
    if (result == DialogResult::Confirmed)
    {
        ++state.accepted;
        ui.Messages().Success("已确认应用设置");
    }
    else if (result == DialogResult::Cancelled)
    {
        ++state.cancelled;
        ui.Messages().Info("已取消操作");
    }
}
} // namespace violet_ui::example
