#include "Workspace.h"
#include "../../DemoCards.h"
#include <string>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>
namespace violet_ui::example
{
namespace
{
void General(Context &ui, WorkspaceState &state)
{
    Form(ui, "form", {}, [&](FormContext &form) {
        std::array cards{
            DemoCard{
                "workspace", "工作空间", 280,
                [&] {
                    FormItem(form, "name", "配置名称", [&](float w) { Input(ui, "value", state.name, w); });
                    FormItem(form, "enabled", "启用功能", [&](float) { Switch(ui, "value", state.enabled); });
                    FormItem(form, "notifications", "消息提示",
                             [&](float) { Switch(ui, "value", state.notifications); });
                    FormItem(form, "samples", "采样数量",
                             [&](float w) { InputNumber(ui, "value", state.samples, w); });
                    Divider(ui);
                    if (Button(ui, "apply", "应用设置", 110, true))
                        ++state.applyCount;
                    ui.Runtime().Draw().Inline();
                    if (Button(ui, "reset", "重置", 74))
                    {
                        state = WorkspaceState{};
                    }
                }},
            DemoCard{"preview", "实时预览", 280,
                     [&] {
                         Text("VIOLET / WORKSPACE", true);
                         ui.Runtime().Draw().Gap();
                         Text(std::string("名称  ") + state.name.data());
                         Divider(ui);
                         Text(state.enabled ? "功能已启用" : "功能已暂停");
                         Text(std::string("采样数量  ") + std::to_string(state.samples));
                         Text(std::string("应用次数  ") + std::to_string(state.applyCount), true);
                         ui.Runtime().Draw().Gap();
                         ui.Runtime().Draw().PushWrap(0);
                         Text("所有操作仅更新本地示例数据。菜单不包含外部业务逻辑。", true);
                         ui.Runtime().Draw().PopWrap();
                     }},
            DemoCard{"behavior", "行为设置", 200,
                     [&] {
                         FormItem(form, "preview", "显示预览",
                                  [&](float) { Switch(ui, "value", state.preview); });
                         ui.Runtime().Draw().BeginDisabled(!state.enabled);
                         FormItem(form, "speed", "刷新速度",
                                  [&](float w) { InputNumber(ui, "value", state.speed, w); });
                         ui.Runtime().Draw().EndDisabled();
                     }},
            DemoCard{
                "notes", "设计说明", 200, [&] {
                    ui.Runtime().Draw().PushWrap(0);
                    Text("深色面板、低对比边框与紫色强调。控件遵循系统 DPI，窗口变窄时卡片和设置行自动重排。",
                         true);
                    ui.Runtime().Draw().PopWrap();
                }}};
        cards[1].visible = state.preview;
        Cards(ui, cards);
    });
}
void Parameters(Context &ui, WorkspaceState &state)
{
    Form(ui, "form", {}, [&](FormContext &form) {
        if (Button(ui, "basic", "基础参数", ButtonOptions{110, ButtonVariant::Secondary, state.tab == 0}))
            state.tab = 0;
        ui.Runtime().Draw().Inline();
        if (Button(ui, "advanced", "进阶参数", ButtonOptions{110, ButtonVariant::Secondary, state.tab == 1}))
            state.tab = 1;
        ui.Runtime().Draw().ReservePx(ui.Scale().Px(0, 8));
        std::array cards{
            DemoCard{"parameters", "参数调整", 270,
                     [&] {
                         FormItem(form, "intensity", "效果强度",
                                  [&](float w) { Slider(ui, "value", state.intensity, 0, 1, w); });
                         FormItem(form, "limit", "数量上限",
                                  [&](float w) { Slider(ui, "value", state.limit, 10, 240, w); });
                         FormItem(form, "speed", "速度数值",
                                  [&](float w) { InputNumber(ui, "value", state.speed, w); });
                         if (state.tab == 1)
                             FormItem(form, "samples", "额外采样",
                                      [&](float w) { InputNumber(ui, "value", state.samples, w); });
                         Divider(ui);
                         ui.Runtime().Draw().PushWrap(0);
                         Text("连续轨道与圆形手柄表示当前比例，右侧显示数值。也可使用键盘方向键。", true);
                         ui.Runtime().Draw().PopWrap();
                     }},
            DemoCard{"result", "参数预览", 270, [&] {
                         Text("INTENSITY", true);
                         ui.Runtime().Draw().Gap();
                         auto p = ui.Runtime().Draw().CursorPx();
                         float width = ui.Runtime().Draw().AvailablePx().x;
                         ui.Runtime().Painter()->AddRectFilled(p, {p.x + width, p.y + ui.Scale().Px(8)},
                                                               ui.GetTheme().palette.control,
                                                               ui.Scale().Px(ui.GetTheme().radii.xs));
                         ui.Runtime().Painter()->AddRectFilled(
                             p, {p.x + width * state.intensity, p.y + ui.Scale().Px(8)},
                             ui.GetTheme().palette.primary, ui.Scale().Px(ui.GetTheme().radii.xs));
                         ui.Runtime().Draw().ReservePx({width, ui.Scale().Px(24)});
                         Text(std::string("上限  ") + std::to_string(state.limit));
                         Text(state.tab == 0 ? "当前：基础参数" : "当前：进阶参数", true);
                     }}};
        Cards(ui, cards);
    });
}
} // namespace
void DrawWorkspace(Context &ui, WorkspaceState &state)
{
    ui.Runtime().Draw().PushId("workspace");
    General(ui, state);
    ui.Runtime().Draw().PopId();
    Divider(ui);
    ui.Runtime().Draw().PushId("parameters");
    Parameters(ui, state);
    ui.Runtime().Draw().PopId();
}
} // namespace violet_ui::example
