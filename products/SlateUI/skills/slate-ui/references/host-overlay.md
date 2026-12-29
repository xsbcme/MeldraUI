# Win32 DirectComposition 叠加层宿主

**中文** | [English](host-overlay.en.md)

`MeldraUI.Hosting.Win32Overlay` 是可选的 Windows 静态库，为业务项目提供独立的、硬件加速的透明顶层叠加层。它拥有自己的 HWND、GPU 设备、DirectComposition 目标、composition 交换链与私有 Win32 平台绑定；业务项目只借用已有的 `meldra::Runtime`，在每帧回调中照常提交产品组件或 `Canvas` 绘制。

默认目标 `MeldraUI::Hosting::Win32Overlay` 使用 D3D11 后端；`MeldraUI::Hosting::Win32Overlay.D3D12` 是相同公开 API 的 D3D12 后端，二选一链接即可切换设备、交换链、同步和对应渲染提交器，不需要修改业务源码。

它不属于产品 UI 的公开依赖，也不是 `support/demo` 的内部演示宿主。默认 UI 构建、产品目标与 `RenderFrame` 契约不包含任何 Win32、D3D 或 DirectComposition 类型。只有显式链接该目标的业务项目才获得这层能力。

## 构建与链接

要求 Windows 10 或更高版本、Direct3D 11 特性级别 10_0 以上、C++20 与 CMake 3.24。使用 `--with-integrations` 导出的单产品源码包包含本模块，包内根构建自动添加它：

```cmake
add_subdirectory(path/to/package violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI MeldraUI::Hosting::Win32Overlay)
```

在工作区中也可直接链接同名目标。默认 MSVC 静态库为 `MeldraUI.Hosting.Win32Overlay.lib`，D3D12 为 `MeldraUI.Hosting.Win32Overlay.D3D12.lib`；路径取决于父构建的 archive 输出设置（工作区根构建为 `lib/<Config>/`）。公共链接接口只传播 `MeldraUI.UiRuntime`；平台绑定、对应 DX11/DX12 提交器、`d3d11`/`d3d12`、`dxgi`、`dcomp`、`dwmapi`、`ole32` 与 `user32` 都是私有依赖。两个图形后端目标互斥，链接其一。

## 最小用法

```cpp
#include <meldra/hosting/Win32Overlay.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>

meldra::Runtime runtime;
violet_ui::Context ui(runtime);
violet_ui::MenuState menu;
bool enabled = true;
const violet_ui::Page pages[] = {{"general", "General", "Settings"}};

meldra::hosting::Win32OverlayOptions options;
options.title = L"Inventory HUD";
options.x = 80;
options.y = 80;
options.width = 480;
options.height = 180;
meldra::hosting::Win32Overlay overlay(runtime, options);

while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
    violet_ui::DrawMenu(ui, "hud", pages, menu, frame.display, [&](auto &context, int) {
        violet_ui::Switch(context, "enabled", enabled);
    });
}))
{
}
```

`Draw` 已经完成 `BeginFrame`，回调只提交本帧内容，不要再次开始或结束 Runtime 帧。`Win32OverlayFrame` 提供 `runtime`、`display`、`deltaSeconds` 与从零递增的 `index`。空回调或没有控件产出的帧仍会清为全透明并 Present。

`Runtime` 必须先于 `Win32Overlay` 构造，并晚于它销毁。叠加层、`Runtime` 与产品上下文在同一个 UI 线程上串行使用。`Draw`、`Pump` 与析构不能并发；`RequestClose` 可从任意线程调用，下一次 `Pump` 或 `Draw` 消费关闭消息并返回 `false`。

公共头不包含 `Windows.h`，因此可与产品头按任意顺序包含而不引入 `small` 等 Windows 宏。需要原生窗口句柄时调用 `NativeWindowHandle()` 取得 `HWND` 整数值（窗口销毁后为 0），由业务自行包含 `Windows.h` 并转换。

## 选项

| 字段 | 默认值 | 语义 |
|---|---|---|
| `title` | `L"MeldraUI Overlay"` | 窗口标题；构造时复制，不借用调用方内存 |
| `x`, `y` | `0` | 物理屏幕像素位置；仅在显式指定宽高时使用，支持负坐标的副屏布局 |
| `width`, `height` | `0` | 物理客户区像素；同时为 `0` 时铺满主显示器工作区并忽略 `x/y`；只给一个或超过 `32767` 会拒绝 |
| `topMost` | `true` | 全局顶层带。独立浮动窗口可保持 `true`；绑定目标时设为 `false`，窗口以目标为 owner（不设 `WS_EX_TOPMOST`），紧贴目标上方并随目标一起被其他普通窗口覆盖 |
| `clickThrough` | `true` | 零接触鼠标穿透；为 `false` 时可被点击激活并通过私有 Win32 绑定接收鼠标、键盘、文本与 IME |
| `excludeFromCapture` | `false` | Windows 10 2004+ 的 `WDA_EXCLUDEFROMCAPTURE` 显示亲和性：实体屏幕正常显示，遵循该亲和性的截图/录屏看不到本窗口；系统拒绝时构造失败 |
| `SetCaptureExclusion(bool)` / `CaptureExclusion()` | — | 运行时切换/读回显示亲和性；`CaptureExclusion()` 返回 `true`（排除）、`false`（`WDA_NONE`）或 `nullopt`（窗口失效/不支持/其他亲和性） |
| `targetWindow` | `0` | 可选目标 HWND 整数值；非零时默认启用内置目标跟随 |
| `targetBinding` | `ClientArea` | 内置目标绑定：`ClientArea`、`WindowFrame` 或 `None`（独立浮动 HUD）；`targetWindow=0` 时不生效 |
| `hideWithTarget` | `true` | 目标不可见、最小化或 DWM cloaked 时隐藏叠加层；外部 provider 可以覆盖 |
| `draggable` | `false` | 浮动模式（`targetBinding=None` 或未绑定目标）下启用 `Alt + 左键拖动` 移动原生窗口；`BeginWindowDrag()` 可供自绘拖拽区调用 |
| `activateOnClick` | `true` | 交互层点击时是否激活自身。目标绑定的鼠标菜单/HUD 设为 `false`：添加 `WS_EX_NOACTIVATE` 并对 `WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE`，鼠标消息照常接收，但目标窗口保持活动，标题栏拖拽与最小化/关闭按钮保持正常外观；需要键盘/文本输入时保持 `true` |
| `foregroundOnly` | `false` | 仅目标绑定生效：目标所属 owner 链或本叠加层位于前台时才显示；前台未知时隐藏。独立于 `hideWithTarget`，外部 provider 的显式结果仍优先 |
| `detectTargetState` | `true` | 采集额外的前台归属、显示器矩形和覆盖几何。极低开销模式设为 `false`：保留基础跟随与显隐，跳过额外查询；若显式启用 `foregroundOnly`，仍采集该规则必需的前台归属 |

所有窗口都有 `WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW`，不占任务栏。`clickThrough=true` 额外使用 `WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE`，并调用一次 `SetLayeredWindowAttributes(..., 255, LWA_ALPHA)`：这些样式只负责跨进程命中测试与不抢焦点，不参与像素合成。可见内容完全由交换链的预乘 Alpha 生成。

## 默认策略与外部状态

`Win32Overlay` 内置默认放置策略：提供 `targetWindow` 时按 `targetBinding` 每帧计算目标物理屏幕矩形并跟随移动/缩放，按 `hideWithTarget` 处理不可见、最小化与 DWM cloak；未提供目标时是固定尺寸的浮动窗口，`draggable=true` 时可用 `Alt + 左键` 拖动原生窗口。目标绑定模式不拖 HWND，产品菜单在叠加层内移动，不会与目标几何互相争抢。

外部通过 `SetStateProvider(...)` 安装 UI 线程回调：

```cpp
overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
    return meldra::hosting::Win32OverlaySurfaceState{x, y, width, height, visible};
});
```

- 回调返回有效状态时，本帧完全优先于内置目标/浮动策略；这是外部接管几何、可见性或遮挡判断的入口。
- 返回 `std::nullopt` 时回退内置默认策略；`SetStateProvider({})` 恢复纯默认行为。
- 每帧只有一个策略写入者；provider 可读取 `TargetState()`，复用同一次采集的目标几何与状态。
- `Win32OverlaySurfaceState` 只包含物理屏幕像素的 `x/y/width/height` 与 `visible`，不携带 HWND、产品类型或 GPU 类型。

### 非侵入目标状态与全屏几何

`TargetState()` 返回 `optional<Win32OverlayTargetState>` 值快照。绑定目标时，构造期间及每次 `Draw` 在 provider 执行前各采集一次；隐藏帧也更新，getter 与 `Pump()` 不重新查询。未配置目标或 `targetBinding=None` 时返回 `nullopt`；绑定无效 HWND 时仍有快照，但 `valid=false`。关闭后保留最后一次样本，不代表目标仍有效。查询之间目标仍可能变化，快照不是跨进程原子事务。

| 信息 | 含义 |
|---|---|
| `valid` / `visible` / `minimized` | 采样时窗口是否存在、是否有可见样式及是否最小化；`visible` 不表示未被遮挡 |
| `cloaked` | DWM cloak 状态；查询失败为 `nullopt`，不虚构为未隐藏 |
| `foreground` | 前台窗口是目标、本叠加层，或与目标共享根 owner；同进程无关窗口不算。未请求采集、系统没有前台窗口或归属查询失败时为 `nullopt` |
| `bounds` | 按 `targetBinding` 选择的物理屏幕矩形；读取失败或尺寸非正时为空 |
| `monitorBounds` / `geometry` | 目标客户区所占面积最大的显示器完整矩形（包含任务栏范围）；`Unknown`、`PartialMonitor`、`CoversMonitor` 仅描述客户区几何 |

`CoversMonitor` 表示客户区完整覆盖所选显示器，跨屏窗口也可能满足；它不是独占全屏、无边框样式或像素实际可见的证明。最小化、零尺寸或没有相交显示器时几何为 `Unknown`。`WindowFrame` 绑定的放置使用外框，覆盖判断仍使用客户区。不会把全屏几何当作不支持状态而自动隐藏。

```cpp
options.targetWindow = targetHandle; // Caller-supplied native HWND integer.
options.topMost = false;
options.foregroundOnly = true;
meldra::hosting::Win32Overlay overlay(runtime, options);
overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
    const auto target = overlay.TargetState(); // Same sample used by built-in placement.
    if (!menuVisible)
        return meldra::hosting::Win32OverlaySurfaceState{0, 0, 0, 0, false};
    // Read target for diagnostics or a caller-specific policy; nullopt keeps every built-in rule.
    (void)target;
    return std::nullopt;
});
```

失效目标或缺少有效矩形时，内置策略隐藏。`hideWithTarget` 处理可见样式、最小化与已知的 cloak；未知 cloak 保持既有行为。`foregroundOnly=true` 则要求明确的前台归属，未知时隐藏。显式 provider 状态完全优先，包括可见性；返回 `nullopt` 才应用上述规则。探测不枚举进程、不读取目标内存、不注入 DLL、不安装 Hook，也不改写目标窗口或切换目标全屏模式；目标销毁后不猜测替代 HWND。

性能边界：复用每帧原有目标查询，一次采集结果供放置、显隐、provider 和绘制共用；采集本身没有堆分配。`detectTargetState=true` 默认额外读取前台归属和显示器几何。性能敏感的调用方可在构造前设置：

```cpp
options.detectTargetState = false;
```

此时仍刷新 `valid/visible/minimized/cloaked/bounds`，保留跟随、隐藏和恢复；`monitorBounds` 为空、`geometry=Unknown`，`foreground` 仅在 `foregroundOnly=true` 时查询，否则为空。`WindowFrame` 绑定还会跳过不再需要的客户区测量。关闭的是额外探测，不是所有目标查询，也不能解决独占全屏的合成限制。

不运行 ETW/PresentMon、不启动后台线程、不抓屏或回读 GPU，也不按帧重排窗口层级。每个叠加层实例各采集自己的快照，没有跨实例全局缓存；getter 只复制固定大小的值。窗口几何未变化时不调用 `SetWindowPos`，后端尺寸未变化时不重建交换链。低层绘制继续使用同一 RenderFrame/提交器链路。CPU 查询耗时与整帧 GPU/Present 耗时分别评估，不承诺所有环境下零性能影响。

交互式叠加层（`clickThrough=false`）默认整个窗口接收输入。`SetInteractiveRegions(...)` 接收相对叠加层客户区的物理像素矩形列表：只有这些区域参与窗口命中并接收输入，其余透明区域直接透传到下层目标窗口。传入空列表恢复整窗交互；`clickThrough=true` 的零接触叠加层始终忽略该列表。产品和弹层的可见交互矩形需要由宿主按帧更新；该区域同时裁剪叠加层绘制，非交互装饰若需要显示也必须纳入区域。

区域更新先校验并创建候选区域，再调用 Win32；只有系统应用成功后才替换缓存。非正宽高的矩形被忽略，过滤后为空等同于恢复整窗交互。矩形端点必须落在 Win32 区域的有符号 27 位坐标范围内；非法矩形或系统创建/合并/应用失败会抛异常，保留原区域，同一请求可重试。区域对象由 RAII 管理，成功后所有权交给窗口。

需要同时绘制非交互 HUD（图形、文本、动态标记）和交互菜单时，使用两个同线程 `Win32Overlay`：底层 `clickThrough=true` 的 HUD 层覆盖目标客户区并绘制 `Canvas` 内容；上层交互层用 `SetInteractiveRegions` 只保留菜单矩形。两层都绑定同一个 `targetWindow`，创建顺序决定稳定的顶层次序。**每个叠加层各自拥有平台/输入绑定，必须各用一个独立的 `meldra::Runtime`**：若共享 Runtime，HUD 的每帧焦点/指针状态会覆盖菜单层输入，导致按钮和拖动失效。零接触 HUD 的输入始终透传，菜单层只在自己的区域命中。

### 可见性与菜单开关归属

叠加层宿主不解释“功能菜单是否显示”，也不内置 `Insert` 键：`DrawMenu` 是无状态即时调用，调用方决定这一帧是否执行它。菜单可见性属于业务状态；演示默认用 `GetAsyncKeyState(VK_INSERT)` 边沿切换 `menuVisible`，并可通过 `SceneOptions::toggleVirtualKey`/`--toggle-key` 自定义。隐藏菜单时业务可以把 `SetStateProvider` 返回的状态设为 `visible=false` 来隐藏交互层窗口，HUD 层与主机循环继续运行。owned 窗口可能随目标最小化/恢复被外壳自动隐藏/重新显示；每一帧的 provider 隐藏状态都会重新检查 `IsWindowVisible` 并再次 `ShowWindow(SW_HIDE)`，因此业务隐藏状态不会被目标恢复动作覆盖。宿主库只拥有窗口/表面可见性，不拥有菜单业务状态；这样自定义按键、配置项、业务条件或外部输入系统接管都不需要修改组件库。

隐藏或最小化时，`Draw` 继续通过同一个 Runtime 执行空帧，不调用内容、不提交 GPU、不推进 `Win32OverlayFrame::index`。进入隐藏状态会释放本窗口鼠标捕获，经现有失焦路径取消按住状态、待处理的快速点击和文本；恢复后只接受新输入。业务值和菜单位置仍由调用方持有。不可呈现时按本实例上次 `Draw` 返回时间补足最多 10 ms 的消息等待；若另一层或调用方已提供间隔，就不额外等待，因此隐藏菜单不会重复限制仍显示的 HUD。各层仍须由调用方持续调用 `Draw`/`Pump`；宿主不接管线程内其他窗口的消息。

目标绑定且 `topMost=false` 时，叠加层以 `targetWindow` 为 Win32 owner 创建，并紧贴 owner 上方；它不会出现在桌面其它普通窗口之上。目标被其他窗口完整遮挡时，叠加层也一起被遮挡，不会出现“HUD 画在遮挡目标窗口的窗口上”的错觉。目标激活或被抬升时，owned 叠加层随之位于目标上方；目标最小化/隐藏时由内置策略隐藏。`topMost=true` 仍保留给不绑定目标的独立浮动 HUD。

多个叠加层或目标移动时，几何更新使用 `SWP_NOZORDER`，不反复重排 z-order；owned 层创建顺序决定 HUD 在下、菜单在上的稳定次序。点击目标或透明区域不会让目标越过自己的叠加层，避免撕裂。

## 截图与录屏排除

`options.excludeFromCapture = true` 在窗口创建后设置显示亲和性 `WDA_EXCLUDEFROMCAPTURE`；也可在 UI 线程调用 `SetCaptureExclusion(true/false)` 动态切换。设置与读回不经过 user32 的 `SetWindowDisplayAffinity` / `GetWindowDisplayAffinity`：x64 下运行时从当前系统的 `win32u.dll` 桩读取 `NtUserSetWindowDisplayAffinity` / `NtUserGetWindowDisplayAffinity` 的服务号（不写死），由模块自有的 syscall 闸门发起调用。该路径仅支持 x64（其他架构在编译期报错）；运行时若 `win32u.dll` 缺失、导出缺失、桩形状不认识（被挂钩或版本变化）、服务号越出 win32k 区间或闸门页分配失败，`SetCaptureExclusion` 返回 `false` 且不静默回退；`excludeFromCapture=true` 的构造抛出带具体原因的异常。`WDA_EXCLUDEFROMCAPTURE` 不会把窗口区域涂黑：物理屏幕照常显示叠加层，遵循 Windows 显示亲和性的截图与录屏会把该窗口排除，透明区域露出下方目标窗口的正常像素。

这里不使用旧式 `WDA_MONITOR`，因为它会让捕获结果中整个窗口区域变黑，无法得到“录屏和截图正常目标、但看不到叠加层”的效果。`excludeFromCapture=true` 但系统拒绝亲和性时，构造函数抛出带 `GetLastError` 文本的异常，不静默降级。

实际边界：

- 需要 Windows 10 版本 2004（内部版本 19041）或更高；旧系统不支持 `WDA_EXCLUDEFROMCAPTURE`，请求该选项会失败。
- 只影响遵守 `SetWindowDisplayAffinity` 的 Windows 捕获路径，例如 Snipping Tool、Windows Graphics Capture、遵循该接口的录屏软件与 GDI 屏幕捕获。硬件采集卡、拍摄屏幕的摄像头、内核/远程驱动或忽略该亲和性的软件不受控制。
- 它只隐藏本叠加层窗口，不会阻止目标应用自身被截图或录制，也不能阻止针对进程内存、DLL 或窗口内容的检查。
- 某些远程桌面、虚拟显示驱动或受限桌面会话可能拒绝显示亲和性；`SetCaptureExclusion` 返回 `false`，构造选项会抛异常。应在目标录屏/截图工具上实测。

## 内部路径与性能边界

通用窗口层创建 `WS_POPUP`、启用 `WS_EX_NOREDIRECTIONBITMAP`，不分配 GDI 重定向表面；图形后端由编译目标选择：

- **D3D11（默认目标）**：硬件 D3D11 设备/立即上下文 + `CreateSwapChainForComposition` + DComp + `MeldraUI.Renderer.Dx11`。
- **D3D12（`.D3D12` 目标）**：`ID3D12Device` + 直接命令队列 + composition 交换链（`CreateSwapChainForComposition` 接收队列）+ RTV/SRV 描述符堆 + 命令列表/分配器 + Fence + `MeldraUI.Renderer.Dx12`；每帧提交后等待/信号 Fence，Resize 与销毁前等待在途 GPU 工作。

两个后端共用模块私有的 `CompositionSurface`，统一交换链描述、DirectComposition target/visual 绑定、Resize 与 Present；D3D 设备/队列、渲染目标与 GPU 同步保留在各自后端。像素仍沿既有 `Runtime → RenderFrame → renderers::Dx11/Dx12 → NativeFrame` 链路提交，没有另一套 Canvas、字体或纹理上传。DX12 Fence 事件为 RAII 成员，初始化后续步骤失败也自动关闭；正常销毁先等待 GPU，再释放提交器及其依赖。

两者均使用 `DXGI_FORMAT_B8G8R8A8_UNORM`、双缓冲、`DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL`、`DXGI_ALPHA_MODE_PREMULTIPLIED`，清为 `(0, 0, 0, 0)` 并 `Present(1, 0)`。`WM_SIZE`/状态尺寸变化只记录待处理尺寸，下一次 `Draw` 调整交换链；无 CPU 回读或 GDI 拷贝。D3D11 是默认兼容后端；D3D12 只使用硬件设备，不提供 WARP 回退。

## 已知边界

- 真独占全屏（exclusive fullscreen）不能保证被普通外部窗口稳定覆盖；全屏优化和独立翻转也不能只由窗口几何识别。快照不报告 DXGI 呈现模式，不用全局通知状态冒充指定目标的独占状态；可选外部诊断可由调用方接入，宿主不内置 ETW。桌面、普通窗口和无边框全屏沿现有窗口合成路径绘制。
- 当前实现 D3D11 与 D3D12 两个硬件后端，不自动回退 WARP，不自动恢复设备丢失；`Draw` 在创建设备/交换链、提交或 Present 失败时抛出带 HRESULT 或 Win32 错误的异常，由业务运行边界捕获。
- 未提供目标或外部 provider 时，位置与尺寸是构造时的物理像素快照；内置目标跟踪每帧读取目标物理矩形，外部 provider 可完全覆盖几何。显示器拓扑或 DPI 变化只有在目标模式、外部 provider 或调用方更新状态后才会反映；窗口 DPI、客户区与时间仍由每帧平台快照更新。
- `clickThrough=false` 提供完整输入路径；`draggable=true` 的默认拖拽手势是浮动模式的 `Alt + 左键`，自绘标题区可调用 `BeginWindowDrag()`。目标绑定模式不移动 HWND，产品菜单拖拽留在叠加层内部。
- 目标绑定的鼠标菜单应设 `activateOnClick=false`：不会抢走目标的激活状态，避免目标标题栏进入非活动灰色外观；宿主从不改写目标的样式、owner、启用状态或消息，只对自己的叠加窗口设置 owner/扩展样式。
- `SetInteractiveRegions` 使用窗口区域实现逐区命中：区域外的透明像素送到目标窗口，但区域同时裁剪叠加层绘制，非交互装饰若需要显示也必须纳入区域。
- 非交互 HUD 另建 `clickThrough=true` 叠加层，不放进交互菜单层的窗口区域；多层移动保持 z-order 稳定，避免目标拖动或点击透传时闪烁。
- 没有实现 waitable frame latency 对象或撕裂提交；当前节奏为同步 `Present(1, 0)`。

## 测试与查看效果

- `MeldraUI.Hosting.Win32Overlay.TargetState.Tests`：无需 D3D 设备；覆盖真实窗口显隐、最小化、完整显示器与零宽客户区、镜像坐标、外框绑定、owner 链归属，以及负坐标、边缘/跨屏几何、未知状态和显隐策略。图形宿主回归在 D3D11/D3D12 各检查单次快照、provider 优先级、初始化隐藏、隐藏帧刷新及前台策略。

- `MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests`：无需 GPU，真实 Win32 区域并集/清空、越界拒绝、系统应用失败后保留原区域并重试、事件句柄异常展开清理；系统失败通过无效 HWND 触发，不增加生产用注入接口。
- 两个后端的核心测试增加隐藏空帧、队列消费、按住状态与鼠标捕获取消、恢复、隐藏循环等待及隐藏期间关闭；`Engine.InputLifecycle` 补充原生输入队列中快速点击/按键/文本/滚轮的失焦丢弃和恢复后新输入。

- `MeldraUI.Hosting.Win32Overlay.Tests`：核心冒烟，覆盖非法尺寸拒绝、零接触与非穿透窗口扩展样式、帧索引、四帧/两帧提交、`RequestClose` 与关闭后 `Pump`。它需要 Windows 桌面 GPU 与 DWM 合成会话。
- 同一套测试也构建为 `MeldraUI.Hosting.Win32Overlay.D3D12.Tests` 与 `...D3D12.VioletE2E`，验证 D3D12 设备/队列/交换链/Fence 后端与真实 VioletUI 菜单 E2E；两套核心测试均覆盖内置目标跟随、最小化/隐藏、外部 provider 优先、`nullopt` 回退和状态可见性。
- `MeldraUI.Hosting.Win32Overlay.VioletE2E`：在真实叠加层中运行 `violet_ui::Context` 与 `DrawMenu`，包含文字、Switch、Button、状态文本与关闭按钮。默认六帧后关闭；传入毫秒数会保持交互窗口，例如 `MeldraUI.Hosting.Win32Overlay.VioletE2E.exe 30000` 显示 30 秒，点击 `Close overlay` 可提前退出。
- 核心测试会验证 `SetCaptureExclusion(true/false)` 与 `options.excludeFromCapture=true` 后 `GetWindowDisplayAffinity` 的实际值；`VioletE2E.exe 30000 --exclude-capture` 可运行带排除的 E2E。
- 工作区构建：`cmake --build build/overlay-verify --config Release --target MeldraUI.Hosting.Win32Overlay.Tests MeldraUI.Hosting.Win32Overlay.VioletE2E`，随后分别运行 `build/overlay-verify/bin/Release/` 下的两个 EXE。云 CI 默认不假设桌面 GPU，`BuildRelease.ps1` 会排除 `Hosting.Win32Overlay*`，传 `-IncludeHardwareTests` 才运行。
- 持久可见的业务接入样例见每款产品 Skill 的 `assets/source-overlay/`；它是交互式模板，点击 `Close overlay` 或按 Alt+F4 结束。
