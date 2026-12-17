# 消息与弹窗

**中文** | [English](Overlays.en.md)

消息与弹窗各有独立组件接口，均使用当前 Context 的 Theme。产品不创建平台窗口、GPU 资源或第二套输入系统，DX9 / DX11 / DX12 / Vulkan 接入方式不影响这些组件的 API。

## API 消息

```cpp
#include <violet_ui/components/Message.h>

ui.Messages().Success("保存成功");
ui.Messages().Warning("请检查输入", {.showClose = true});
auto pending = ui.Messages().Info("正在处理", {.duration = 0, .showClose = true});
// 任务结束后由 UI 线程调用；不在组件里执行任务。
ui.Messages().Close(pending);
ui.Messages().Error("请求失败", {.grouping = true});
// ui.Messages().CloseAll();
```

Info / Success / Warning / Error 返回该实例的 MessageId。调用会复制文案，不保存临时 string_view。默认在菜单顶部居中，向下堆叠，duration=3 表示累计可见三秒；0 表示常驻，悬停及宿主失焦暂停计时。grouping 按类型及完整文案合并，增加计数并重置计时。Close 精确移除一个句柄，重复关闭返回 false。

四类消息默认带独立的状态图标：提示为圆圈 i、成功为圆圈勾号、警告为三角感叹号、错误为圆圈叉号。图标使用标准几何绘制，无图标字体或纹理依赖；颜色与对应消息语义一致。图标和关闭按钮各自预留空间后再测量换行文本，长文本不会覆盖它们；可关闭消息复用独立 CloseButton。极窄或极矮边界隐藏放不下的图标，文本仍在可用区域裁剪。

Theme.components.message.iconSize / iconGap 控制图标大小与图文间隔，单位为 LU，系统 DPI 自动换算一次；iconSize=0 同时移除图标与间距，iconGap=0 保留图标但不留间隙。图标线宽继承 border.iconWidth，配色沿用 accent/success/warning/error。

每个实例最多保留并展示三条消息，还需满足菜单剩余空间。第四条新消息加入时立即移除最早加入的一条（包含常驻项和悬停项），不等待原计时结束，也不保留旧消息等待展示。grouping 命中已有项时只更新该项计数和计时，不占新名额、不移除其他项，也不改变加入顺序；被移除句柄的 Contains / Close 返回 false。未展示项不计时。长文本自动换行，过高内容在菜单内裁剪，不能撑出菜单或阻塞计时。计时在实际提交消息时推进，整个菜单省略期间暂停；恢复后仅显示仍保留的最新消息。关闭 Context 释放全部消息。

消息服务属于产品实例，所有操作在所属 ImGui 上下文的 UI 线程执行，可在组件绘制之外排队。DrawMenu 在页面及 overlay 回调后自动绘制一次。独立组件用法在 StyleScope 中调用 DrawMessages(ui, boundsScreen)，boundsScreen 为有限的屏幕像素矩形；同一 Context 每帧只绘制一次。标准用法为每个独立菜单持有一个 Context。

消息不接管业务回调、不抢焦点、没有消息总线或后台线程。关闭按钮使用普通按钮交互；无关闭按钮的消息不捕获输入。覆盖层跟随所属根窗口顺序，保持在该菜单及后代之上、原生 popup 和位于菜单之上的其他宿主窗口之下；不会通过全局前景绘图压住宿主浮层。

## 弹窗组合

```cpp
#include <violet_ui/components/Dialog.h>

violet_ui::DialogState settingsDialog; // 调用方持有，跨帧保留。
// 页面按钮：settingsDialog.open = true;

DrawMenu(ui, "menu", pages, menuState, display,
    [&](violet_ui::Context& context, int page) {
        // 页面与打开按钮。
    }, {},
    [&](violet_ui::Context& context) {
        violet_ui::Dialog(context, "settings", "设置", settingsDialog,
            {.content = [&](violet_ui::DialogContext& dialog) {
                 violet_ui::Input(context, "name", name, dialog.ContentWidth());
             },
             .footer = [&](violet_ui::DialogContext& dialog) {
                 if (violet_ui::Button(context, "save", "保存", 100, true)) {
                     context.Messages().Success("已保存");
                     dialog.Close();
                 }
             }},
            {.width = 480, .height = 320, .movable = true});
    });
```

Dialog 在 DrawMenu 的最后一个 overlay 回调中提交，页面滚动/卡片裁剪不影响其归属。每次 false → true 打开时，以当前菜单矩形为边界水平及垂直居中。拖拽空白区域移动整体，子内容正常布局；控件输入和滚动优先，movable=false 独立禁止移动。拖动后不每帧重新居中，菜单位置/尺寸或 DPI 变化时重新约束到边界。重新打开时再次居中。首版固定配置尺寸，没有调整大小交互；菜单小于配置尺寸时外框缩至菜单范围。

DialogState 由调用方拥有 open 和 LU placement，运行时只借用当前作用域，不保存业务状态指针。Close、右上角关闭、允许的 Escape 会将 open 设为 false；外部设置 false 同样关闭原生层与后代。应用失焦只取消正在进行的拖动，保留弹窗、嵌套模态层、当前位置和业务数据；恢复焦点不会重新打开或居中，也不会生成 ConfirmDialog 结果。省略组件或整个菜单消失会清理所属原生弹层，恢复调用时同步 open=false，避免隐式重新打开；需要再次打开时显式设置 true。

header/content/footer 都是同步借用插槽，内容仅在打开且有可用区域时执行，每帧最多一次。header 不提供时使用 title，footer 缺省不预留区域。内部 Column 使用 padding 和 sectionGap 分配固定头尾与 Fill 正文，标题及叉号通过 Row 对齐；正文组合产品 Scrollbar，内容实际溢出才可滚动，内部固定预留轨道，默认悬停显示；正文无需手动避让。ContentWidth 返回当前插槽的可用 LU 宽度。headerHeight / footerHeight 是分区基准，空间不足时先收缩正文到零，再收缩头尾；超高插槽内容裁剪，不重复执行测量。极小菜单可能没有可用正文，此时跳过正文回调。

默认提供遮罩、圆角表面、边框和关闭按钮，参数来自 Theme。surface=false 关闭表面及边框，backdrop=false 关闭遮罩，padding=0 取消内边距；这三者相互独立。关闭按钮可由 showClose 禁用，Escape 由 closeOnEscape 控制。自定义 header 不接管默认关闭按钮；标题空间会为其预留。DialogContext 只在本次插槽有效，不可保存。

嵌套 Dialog 应在父插槽中提交；也可在正文组合 Popover / ColorPicker。沿用 ImGui 原生 popup 栈，Escape 优先交给编辑/子 popup，仅在没有活动编辑且当前层为最上层时关闭 Dialog。点击外部不会关闭。遮罩只绘制在功能菜单矩形内，弹窗也受该矩形约束；**输入模态遵守原生 ImGui 规则，会阻止同一 ImGui 上下文中其他普通窗口交互**。几何/遮罩归属菜单不等于为每个菜单建立独立输入上下文。

## 公共机制与产品视觉

shared/UiRuntime/overlays/DialogContainer 提供无背景、无边框、无默认遮罩或标题的 RAII 容器，负责稳定身份、受限几何、系统 DPI、背景拖动、原生输入归属及生命周期。DialogRuntime 只记录所属弹层和提交信息，省略/销毁不会清理宿主无关弹层。需要完全独立的风格时，新产品使用同一公共容器重新组合自己的 Dialog。

shared/UiRuntime/overlays/OverlayContainer 提供无装饰、无焦点、脱离布局流的局部覆盖窗口和所属窗口层级，用于消息等展示。它不保存通知文案、计时、配色或业务状态。MessageService、消息排版和 Dialog 表面/插槽属于 VioletUI；公共 Layout 不处理浮层或输入。

Theme.components.message 可覆盖 width / padding / gap / inset / radius；Theme.components.dialog 可覆盖 padding / headerHeight / footerHeight / radius / sectionGap；components.closeButton 提供 size/glyphSize/radius。colors.messageSurface、dialogSurface、dialogBackdrop 为可选语义颜色，未覆盖时随产品色板推导。实例 DialogOptions 的明确参数优先，-1 仅对 padding/headerHeight/footerHeight 表示继承，0 为显式零值。

## 操作区与确认框

CloseButton 是独立基础控件，正常状态仅绘制几何叉号，悬停/按下才显示反馈底色；不使用普通 Button 的边框、最小宽度或文字 x。Dialog 负责响应激活后关闭当前容器。

DialogActions 是可选的独立组合组件，取消在左、主操作在右，整个操作组靠右，垂直居中；窄宽度换行，保留可读字号。它只返回当帧 DialogResult，不自行关闭或执行任务。默认组合两种 Button 变体，尺寸/颜色完全继承现有 Theme。showCancel=false 只显示主操作。自定义 footer 中使用 MeasureDialogActions(ui, width, options).height 纯测量并明确预留足够 footerHeight；内容回调不用于测量。

```cpp
#include <violet_ui/components/ConfirmDialog.h>

// 同样在菜单 overlay 回调逐帧提交；DialogState 由调用方跨帧持有。
const auto result = violet_ui::ConfirmDialog(ui, "apply", "确认应用", "确定要应用当前设置吗？",
    confirmState,
    {.dialog = {.width = 400, .height = 220, .movable = true},
     .actions = {.confirmText = "确认应用", .cancelText = "取消"}});

if (result == violet_ui::DialogResult::Confirmed) {
    // 调用方应用设置。
} else if (result == violet_ui::DialogResult::Cancelled) {
    // 用户明确点击取消。
}
```

ConfirmDialog 是 Dialog + 换行 Text + DialogActions 的薄组合。继承菜单内居中、受限拖动、模态、Escape 和正文溢出滚动；默认 footerHeight=-1 时根据实际菜单约束后的宽度纯测量按钮换行高度，并与主题页脚高度取较大值，首帧不回放内容。

None 表示没有结果，Confirmed 表示主操作，Cancelled 表示明确取消，Dismissed 表示叉号、Escape 或恢复提交时观察到的生命周期关闭。结果只在关闭帧返回，后续不重复触发；外部先设置 open=false 不合成为用户动作。组件省略时无法同步通知，恢复提交后才观察清理。没有持久回调、Promise、异步确认服务或组件内部业务命令。其他自定义表单继续使用 Dialog 插槽，不通过确认变体增加类型分支。
