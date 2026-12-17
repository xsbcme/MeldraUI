# 公共容器与交互机制

**中文** | [English](Containers.en.md)

状态：2026-12-01，机制接口已迁入 UiRuntime，当前引擎实现在 engines/ImGui。具体执行的验证和实机限制见 Validation.md。

## 目标与范围

容器本身可以整体移动，内部内容继续正常布局，不依赖标题栏或独立拖动把手。产品决定外观，公共层统一处理容器位置、大小、坐标、嵌套内容、裁剪与交互生命周期。

流内容器的移动目标为根菜单，子容器不是独立浮动窗口，也不参与拖拽排序。交互浮层另由 overlays 的 FloatingContainer / DialogContainer 提供。不实现完整 DOM 原始事件协议、通用 Widget 继承体系或 CSS 解析。

## 实际目录与依赖

shared/Layout 负责纯排布，shared/UiCore 的 display/geometry 负责显示值和坐标。shared/UiRuntime/include 提供 containers/overlays/layout 接口，engines/ImGui/src 实现当前引擎的窗口、活动项归属、滚动和帧观察桥接。产品不包含原生头文件。

## 状态与生命周期

- Placement：调用方持有，保存相对 Surface 的逻辑位置、实际逻辑 size 与初始化标志。首次使用 preferred 并居中，之后保留实际大小与位置。Reset 清空大小并要求下次恢复 preferred、重新居中。
- ContainerRuntime：显式借用 Runtime，持有稳定 ID 的快照和临时拖动状态。不可复制，必须先于 Runtime 析构。
- WindowContainer / ChildContainer：不可复制的 RAII 作用域，分别配对原生 Begin/End 与 BeginChild/EndChild；不会调用 NewFrame/Render。
- ContainerSnapshot：本次 Begin 的几何副本，包含 ID、父 ID、根 ID、可见状态、局部与内容转换以及有效可见区域。不保留布局 Node 的地址。
- 业务值、页面和按钮动作：继续由产品调用方拥有，不进入容器状态表。

一个 Runtime 可以在同一帧依次绘制多个独立根容器。每个根使用独立 Placement、全局唯一且稳定的原生窗口 ID。根容器作用域内部只能嵌套 ChildContainer，不能再开启同一 Runtime 的根容器。

每个容器 ID 每帧只能提交一次。近期省略节点的快照短暂保留以便取消事件路由，长期不出现的快照自动回收。实例之间没有可变全局状态。

## 接入示例

```cpp
meldra::Runtime runtime;
meldra::containers::ContainerRuntime containers(runtime);
meldra::containers::Placement placement;
// 每帧，metrics 由平台自动采集：
auto frame = runtime.BeginFrame({metrics});
{
    const auto surface = meldra::containers::Surface::FromDisplay(metrics, {0, 0});
    meldra::containers::WindowSpec spec{{720, 480}};
    spec.movable = true;
    spec.resizable = true;
    spec.minimum = {320, 240};
    meldra::containers::WindowContainer menu(containers, "menu", placement, spec, surface);
    if (menu)
    {
        runtime.Draw().Text("Workspace"); // 普通背景/文字可以发起根移动。
        meldra::containers::ChildContainer body(containers, "body", {0, 0});
        if (body) { /* 组合产品控件；使用独立组件时再组合产品 StyleScope */ }
    }
}
auto output = frame.End(); // 交给客户所选图形提交器。
```

WindowSpec 提供 preferred、minimum、maximum 逻辑尺寸以及独立的 movable / resizable。公共默认 movable=true、resizable=false；VioletUI 默认两者开启。不公开原生 flags；ChildOptions 以 padding/horizontalScroll/showNativeScrollbar/scrollWithWheel 表达具体行为，避免第二套尺寸策略。根不使用原生 ini 保存、停靠或跨平台窗口脱离；始终位于主宿主视口。Surface 提供逻辑可用区域、绘制原点与尺度。

根和子容器都不绘制背景、边框或原生调整大小装饰，且在 Begin 后恢复调用方样式。产品在作用域内使用本帧快照显式绘制背景/边框/提示。滚动条属于原生滚动机制，出现时继承调用方样式；ChildContainer 的原生滚动条按溢出占位；通用 Scrollbar 的独立轨道空间则固定预留，与显隐无关。

ChildContainer 的尺寸为逻辑单位；0 沿用 ImGui 的“使用剩余空间”语义。它复用原生内容窗口处理滚动与交互裁剪，不再维护另一份滚动量。产品设置内边距，并在子作用域中显式绘制背景和边框；不使用 FrameStyle。子容器不开放独立 ResizeX / ResizeY。

ChildContainer 还有显式 ScaleContext 重载，用于宿主已有原生窗口、没有登记根的情况。该边界只导入宿主内容裁剪与尺度，不接管宿主移动/调整大小，也不产生宿主的容器移动通知。其后嵌套继承同一尺度，显式尺度与登记父级不符时拒绝。VioletUI Card 由此可脱离 DrawMenu 独立使用。

## 坐标与布局

Transform 支持平移与统一正尺度，提供 ToScreen、ToLocal、矩形转换及局部原点组合。Screen 表示 ImGui 绘制/输入坐标，不代表 framebuffer 像素。

内容转换使用原生子窗口当前内容起点，包含内边距与滚动一次。嵌套可见矩形取祖先与自身的交集；输入实际归属仍由 ImGui 原生窗口和 item 裁剪决定，不只裁剪绘图。

DrawLayout 接收已排布 Node，默认将当前游标作为 root.box.margin 的起点，直接子项回调从各自 border box 开始，提供边框盒矩形和像素尺寸。递归绘制已定位的子布局时传 LayoutAnchor::Border，避免再次叠加外边距；新建独立布局保持默认 Margin。根仅按选定盒占位一次，隐藏根不绘制、不占位。纯 Box 不创建原生窗口、输入项或裁剪区域；裁剪和滚动由容器显式组合。完整约定及迁移见 Box-Model.md。

排布与测量不绘制，不读取鼠标，不修改业务数据。第一版每帧计算，不引入缓存和复杂失效体系。移动本身不要求修改后代局部位置，内部换行仍由尺寸变化触发。

## 输入协调与移动

私有桥接复用 ImGui 原生窗口移动及活动项归属，不使用覆盖整个容器的 InvisibleButton，不重放点击，也不新建一套原始输入捕获。

普通文字、背景和未被交互项占有的内容可发起整体移动。按钮、输入选择、滑块、禁用项、滚动条、遮挡窗口保持原生优先级。自定义交互也须通过 ImGui item/活动项机制声明其操作归属，不能只读取全局鼠标。

状态机为 Idle → Pressed → Dragging → Idle，使用原生鼠标拖动阈值。开始移动后，指针离开容器仍跟随；松开结束。进入 Dragging 前不会把轻微指针抖动写入位置。

每帧在产品提交内容前同步原生移动结果与调用方位置，并按可用区域约束，再从同一个最终原点绘制背景和内容。原生位置取整后的结果回写为逻辑位置，避免分数 DPI 往返漂移。调用方显式改位置或 Reset 会取消旧手势；不会同时让原生 ini 与调用方状态竞争位置。

应用失焦、发起的已登记子容器消失、整个菜单未提交、显示尺度/区域改变、禁用移动、位置外部修改或活动操作被中断，都有相应取消原因。帧观察只处理所属 Runtime 的容器，不能取消其他宿主窗口的操作。

根尺寸先按可用空间限制，位置在放得下时完全留在宿主区域。纯几何约束函数还支持超大内容保留一部分可操作可见范围。本文不承诺流式子容器独立平移、兄弟自动重排或多视口迁移。

## 调整大小与独立开关

| movable | resizable | 行为 |
|---|---|---|
| false | false | 固定位置、固定大小 |
| true | false | 可以整体移动 |
| false | true | 可以调整大小 |
| true | true | 可以整体移动和调整大小 |

移动开关控制背景发起的整体移动。调整左/上边缘时位置随边缘变化，是尺寸操作的一部分，movable=false 不会将其误禁用。右下角始终保留原生调整大小命中区；其他边缘遵循宿主 ConfigWindowsResizeFromEdges，不修改宿主全局选项。视觉提示由产品绘制。

原生调整大小发生在 Begin 内，使用同一帧逻辑约束换算为屏幕约束，读取实际结果回写 Placement.size。私有桥接在尺寸回调里限制各边缘，保持对边锚点与宿主范围；不在 Begin 之后搬动窗口导致裁剪快照过期。minimum / maximum 必须有限且有效，宿主小于 minimum 时优先限制为宿主范围。宿主缩小会回写收敛后的实际尺寸，恢复宿主大小不会擅自放大，Reset 可以恢复首选大小。

切换 resizable=false、失焦、根容器消失、显示尺度/区域变化、调用方重置或显式改动尺寸/位置会释放本 Runtime 拥有的调整大小活动项，不清除其他窗口的输入。IsResizing(id) 可观察当前操作；持久结果读取 Placement.size / Snapshot.geometry.size。当前 Events 专用于移动通知，不将尺寸变化伪装成 DragMoved。

## 语义事件

Events 返回当前帧事件视图；NewFrame 开始时清空，追加事件可能使视图失效。需要保留时复制数据。

- DragStarted / DragMoved：在本帧根容器绘制期间更新位置时产生。
- DragEnded：原生松开被确认后，在 EndFrame/Render 完成时可见。
- DragCancelled：视取消来源，可能在 NewFrame、根绘制或 EndFrame 产生。

target 是移动的根容器 ID，source 是最初被点击的原生窗口 ID。用户直接使用未登记原生子窗口时，source 不一定对应 Runtime 的节点；不影响原生交互，但不能假定它具有公共父级路由。

Dispatch 按已登记 target 的快照，从目标到父级同步通知 handler，遇到 Stop 结束。路由先复制，不保存监听器；事件的业务处理仍由调用方控制。根移动事件 target 就是根，不自动从 source 伪造整条子节点冒泡。

停止语义通知不能撤销原生按钮、文本编辑或已发生的移动。没有任意鼠标捕获阶段、preventDefault、自动控件事件树或全局广播。

## 版本与扩展原则

ImGuiBridge.cpp 集中使用少量私有 API，并静态检查 IMGUI_VERSION_NUM == 19250；固定源码为 1.92.5-docking。更新 ImGui 时必须先验证窗口移动、活动项、钩子和子窗口语义，不删除检查掩盖不兼容。

采用几何值对象、纯函数、组合、RAII、私有 Adapter、状态机和窄门面。没有 Widget 万能基类、服务定位器、控件工厂或全局引擎单例。

以后增加子容器独立移动/调整尺寸、吸附、浮层或更广事件时，先定义其布局占位和输入归属，再增加独立行为。完整原始控件事件路由需要可选接入协议，不能声称当前语义通知天然兼容所有外部控件。

导出复制该产品所需的公共源码快照。消费者无需回到工作区，也不需要运行内部演示宿主；每款产品仍能独立分发和构建。

## 无视觉弹窗与覆盖窗口

overlays/DialogContainer 为脱离流的无视觉模态容器，接受屏幕边界、LU 尺寸与调用方 open / Placement。每次打开居中，空白处可拖动整体，始终约束在边界内；movable 与 closeOnEscape 独立配置。它不提供表面、边框、默认遮罩、标题或业务按钮，产品自行组合。DialogRuntime 管理所属 ID 的提交及省略/销毁清理；应用失焦只取消原生拖动，保留模态打开状态与位置，复用原生 popup / 活动项 / 焦点，不保存跨帧业务指针。

overlays/OverlayContainer 为无装饰、无焦点的覆盖窗口，保持在所属根窗口及后代之上、位于该根之上的其他宿主窗口之下。默认无输入，需要操作时显式 interactive=true；它不参与调用方布局，不包含通知队列或产品配色。原生内部顺序操作仍集中在 ImGuiBridge.cpp。

Dialog 的几何边界由使用者明确传入；VioletUI 传入功能菜单外框，产品遮罩也仅在该区域绘制。原生模态输入覆盖同一 ImGui 上下文的普通窗口，不宣称仅在几何边界内模态，也不建立第二套输入栈。产品组合与接入见VioletUI 浮层 (`products/VioletUI/docs/Overlays.md`)。

## 无视觉尺寸与滚动区域

UiRuntime/layout/AutoResizer 同步提供当前位置的非负可用 LU 宽高，不创建 native window/item、不保存回调、不调度异步通知，也不把已绘制子内容的自然尺寸当成容器尺寸。它依赖当前 UI 会话，接口放 UiRuntime，选定引擎实现，不进入纯几何 Layout。

UiRuntime/containers/ScrollArea 用 RAII 管理无表面原生 child，沿用唯一的原生 Scroll/ScrollMax/ScrollTarget。Metrics 在调用点反映当前已提交内容，LU 与屏幕矩形的换算各一次。低层 ScrollArea 的 Bar 按真实溢出提供覆盖式几何，不自动扣除正文空间，也不绘制轨道与滑块；轴独立启用。常规组合使用公共 Scrollbar，由它统一分配安全正文视口和轨道，产品传入配色。

覆盖轨道的输入命中在正文前预留，使用上帧已完成内容范围；实际正文之后 Bar 更新当帧范围和绘制几何。原生活动项协调拖动/释放/失焦，避免正文按钮与覆盖轨道抢同一次操作。自定义 Bar 参数须在正文前 PrepareBar；公共 Scrollbar 自动处理。首次出现或动态改变溢出的命中可能随后一帧收敛，不为消除这一帧而重放正文。

UiRuntime/containers/Scrollbar 统一绘制轨道、滑块和悬停/活动反馈，默认粗细 4 LU，支持轨道、正常、悬停与拖动颜色配置；未提供颜色时继承当前作用域样式。VioletUI/containers/Scrollbar 只补充产品配色与实例 ID，公开选项/结果直接复用公共类型。导航、正文与 Card 不另行覆盖粗细；默认区域/后代悬停时显示，拖动移出时保持显示。公共层不绘制产品菜单或卡片表面。外框内部按启用轴固定预留 thickness + 2 * inset LU 的轨道区域（默认 8 LU），正文布局、裁剪、命中和 Metrics.viewport 均排除轨道；首帧即生效。显隐和溢出变化不触发布局跳动，使用方无需防遮挡 padding。原有 ChildContainer 仍可用于只裁剪或原生滚动场景。

滚轮由库内部沿用原生滚动状态处理，包括嵌套容器到边界后的父级接续、轨道区域滚轮、拖动捕获与 DPI 换算。标准平台接入自动转发系统滚轮；自定义宿主只需将输入送入 Runtime.Input().Wheel，无需为每个滚动容器编写事件处理。
