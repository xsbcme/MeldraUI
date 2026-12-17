# 宿主接口重构与迁移

**中文** | [English](Host-Integration-Migration.en.md)

对应 2026-12-08 的已实现接口。本页说明从演示宿主接入迁移到库接口的方式，可与产品源码、使用技能一起分发。能力以实际包内目标和公开头为准；产品版本相同不代表不同日期的开发快照二进制兼容。

## 重构解决了什么

产品负责组件、主题和 UI 状态机制；Runtime 负责 UI 会话、输入和绘制帧。宿主通过接口提供线程调度、平台服务和图形环境。演示程序负责创建窗口和设备，只是消费方示例。库不引用具体消费应用或其他基础设施库。

| 原接入习惯 | 当前接入方式 | 责任归属 |
|---|---|---|
| 把演示 Host 当作库入口 | 链接产品目标，显式创建 Runtime/Context | 应用持有业务状态与帧循环 |
| 直接接入原生 ImGui 帧和资源 | 使用 FrameScope、RenderFrame、FontHandle/ImageHandle | 引擎实现在 engines/ImGui 内部 |
| 依赖演示线程或让任意线程释放 Runtime | 可选 Executor + UiSession；或在固定 UI 线程直接使用 Runtime | 调用方选择并维持执行线程 |
| 平台回调只能随 Runtime 统一结束 | BindPlatformServices 返回独立 PlatformBinding | 绑定可撤销，平台资源仍由宿主管理 |
| 图形接入依赖运行时着色器编译 | 默认离线字节码，公开选项支持宿主提供兼容程序 | 库校验接口，宿主验收实际设备环境 |
| 图形函数与资源来源隐式固定 | Vulkan 函数解析/池/程序与 DX 设备/程序通过选项提供 | 窗口、交换链、同步与 Present 属于宿主 |

## 目录、目标与交付形态

| 目录 | 目标或接口 | 用途 |
|---|---|---|
| products/<Product> | VioletUI::VioletUI / SlateUI::SlateUI | 各自独立的组件与主题 |
| shared/Layout、UiCore、UiRuntime | MeldraUI.Layout / MeldraUI.UiCore / MeldraUI.UiRuntime | 无视觉布局、输入、资源、Runtime |
| engines/ImGui | 私有引擎实现 | 普通应用不包含原生引擎头 |
| integration/execution | MeldraUI.Execution | Executor、HostQueue、UiSession |
| integration/execution | MeldraUI.Execution.SerialWorker | 单独链接的库工作线程 |
| integration/platforms/Win32 | MeldraUI.Platform.Win32 | 可选窗口消息与平台服务适配 |
| integration/renderers | MeldraUI.Renderer.Dx9 / MeldraUI.Renderer.Dx11 / MeldraUI.Renderer.Dx12 / MeldraUI.Renderer.Vulkan | 可选 RenderFrame 提交器 |
| support/demo | 演示宿主 | 窗口、设备、交换链和完整演示循环 |

默认单产品源码包仅含纯 UI；带接入源码包由 `--with-integrations` 选择，带演示包由 `--with-demos` 选择。实际接入模块由产品清单决定，不要假定所有包都有执行器或所有提交器。

当前静态开发包为 Windows x64 / MSVC 的 VioletUI，使用 `find_package(VioletUI CONFIG REQUIRED)`；提供产品、DX11、Execution 与可选 SerialWorker，未包含 Win32、DX9、DX12、Vulkan 接入目标。其它接入使用源码构建。静态库须匹配包的编译器、架构与 /MDd、/MD 配置；静态库不等于静态链接 MSVC 运行库。产品目标不强制链接工作线程。Skill 的可编译 assets 面向源码包，不能直接当作静态包的安装示例。

## 新项目接入与升级前先确认

先确认实际消费的产品、源码或静态包路径、输入来源和滚动归属，再组合页面。以下规则适用于独立窗口、嵌入面板和预览工具；各入口都要核对，不能因共用绘制代码就假定输入接入也相同。

| 易漏项 | 接入约定 |
|---|---|
| 新技能配旧库 | Skill 是用法资料，不会更新客户已链接的库。记录实际 CMake 包目录和链接文件，核对产品版本及源码提交或包摘要；同版本号不能证明包含某项修复。静态包升级时将匹配的头文件、Debug/Release 库与所需运行资源作为同一交付更新，再重新链接消费程序；确认部署目录加载的也是新产物。不要只替换头文件或技能后宣称库已升级。 |
| 只轮询鼠标位置和按键 | `GetCursorPos` / `GetAsyncKeyState` 的位置、按键状态采样不会产生滚轮增量或文本输入。为 Pointer、Button、Wheel、Keyboard、Text、Focus 逐项列出事件来源，按界面能力补齐；滚轮来自宿主提供的事件、窗口消息或已接入的设备事件流。没有滚轮来源时必须报告能力缺失，不能由位置、按键或帧时间猜测滚轮，也不能认为 UI 库会自动补齐。 |
| 多条输入路径重复送达 | 为每种事件指定一条有效转发路径。可由轮询提供位置/按键、事件流提供滚轮，但同一物理事件不能由两条路径重复入队。宿主业务是否消费输入，与输入是否完整送达 UI 分开处理；`wantsPointer` 等帧结果不应成为 UI 输入源的开关。 |
| 独立预览另写一套转换 | 预览、正式窗口、嵌入入口复用同一中立输入转换或校验相同契约；分别验证滚轮来源、窗口/客户区坐标、线程和帧前转发。预览能显示或拖动不等于正式宿主滚轮可用。 |
| 页面和内部组件同时争用滚动 | 普通长页面可由页面滚动；带固定工具栏、表头、页脚的独立滚动组件应获得有界正文区域，由其正文管理滚动。滚动开关按页面组合选择，不全局关闭其他长页面。产品专属 Options 以实际公开 API 为准，不能把某产品的 Table、Tabs 或 MenuOptions 套到未提供它们的产品。 |
| 新旧滚动条契约混用 | 当前共享 Scrollbar 按启用轴固定预留独立轨道，布局、裁剪和命中使用扣除轨道后的可用正文区域，不在页面再扣一次轨道宽度或添加防遮挡 padding。直接使用低层 ScrollArea 覆盖式能力时需显式管理避让。先确认实际消费包的契约；遇到旧版覆盖问题优先升级，旧版临时补偿须注明适用快照并在升级后复核移除。 |

### 自定义 Win32 转换的参数与单位

以下使用标准窗口回调参数名 `UINT message, WPARAM wParam, LPARAM lParam`。若代码使用 `key` / `bits` 等名称，要按类型和语义核对，不能按名称猜测。仅在未使用标准 Win32 适配器、需要自行转换时采用这些规则。

| 消息 | 数据位置与转换 |
|---|---|
| `WM_MOUSEWHEEL` | 增量位于 `wParam`：`Wheel({0.f, GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA)})`。正 Y 向上、负 Y 向下。 |
| `WM_MOUSEHWHEEL` | 增量位于 `wParam`：`Wheel({-GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA), 0.f})`。Win32 的向右正值转换成 Runtime 的负 X。 |
| 两种滚轮消息的 `lParam` | 是鼠标屏幕坐标，不是增量。若从中更新指针，使用有符号坐标提取并转换到 UI 对应客户区绘制像素；不要把 `GET_WHEEL_DELTA_WPARAM` 用到 `lParam` 上。 |
| `WM_MOUSEMOVE` 的 `lParam` | 是所属窗口的客户区坐标；与滚轮消息的屏幕坐标不同。统一嵌入区域原点，保留负坐标，不重复做 DPI 换算。 |

保留浮点小增量，例如四分之一格应为 `0.25`，不能先做整数除法；不乘帧时间或 DPI。接入标准 Win32 适配器后不重复换算，也不重复入队。最低转换验收包括纵向正/负一格与小数增量、水平正/负方向，以及鼠标移动后目标区域仍正确。

## 滚动条能拖拽，但鼠标滚轮无效

拖动滑块和鼠标滚轮走不同的输入路径。能拖拽只能证明部分指针、按键和滚动状态正常，不能证明滚轮消息已送达。标准 Win32 接入的 `Frame()` 会补采鼠标位置和修饰键；滚轮依赖 `ProcessMessage()` 收到 `WM_MOUSEWHEEL` / `WM_MOUSEHWHEEL`。仅构造平台对象、绑定平台服务或调用 `Frame()`，都不会自动挂接宿主消息循环，也不能补采漏掉的滚轮消息。

使用标准接入时，在关联窗口的消息处理中调用 `platform.ProcessMessage(message, wParam, lParam)`；每帧先处理待分发消息，再调用 `platform.Frame()` 和同一 Runtime 的 `BeginFrame()`。`ProcessMessage()` 先于宿主业务输入过滤执行；返回 `true` 仅表示它处理了特定平台服务消息，返回 `false` 不代表输入没有入队。不要在它返回 `false` 后，再向同一 Runtime 手动转发一次相同滚轮。

按以下顺序排查，记录实际经过的链路，不凭拖拽结果推断原因：

| 检查点 | 应确认的事实与处理 |
|---|---|
| 宿主收到滚轮了吗 | 在窗口消息或宿主输入回调入口记录滚轮次数、方向和增量；检查实际接收输入的窗口、子窗口及先行拦截器。若这里没有事件，先修正宿主的接收或分发。 |
| 是否转发到正在绘制的 Runtime | 标准接入必须调用 `ProcessMessage()`；自定义接入统一调用 `Runtime.Input().Wheel()`。检查不是另一个 Runtime，也没有只转发移动和按键、漏掉滚轮的分支。 |
| 时序、线程和输入策略是否正确 | 在 Runtime 所属 UI 线程、目标 `BeginFrame()` 前入队；跨线程宿主先投递到 UI 线程。不要根据上一帧 `hostEffects.wantsPointer` 决定是否转发，不要为日志调用 `Input().Take()` 提前排空队列，不要每帧重建 Runtime。帧开始后入队只能供后续帧消费。 |
| 指针位置和滚轮单位是否正确 | 指针必须与 UI 使用同一客户区绘制像素坐标，不能直接用屏幕坐标、LU 或重复 DPI 换算后的坐标；嵌入子区域须统一原点。自定义 Win32 转换按浮点数除以 `WHEEL_DELTA`，保留触控板等设备的小数增量，不按帧时间或 DPI 再缩放；正 Y 向上、负 Y 向下，正 X 向左、负 X 向右；Win32 水平滚轮的符号需取反。标准适配器已完成滚轮方向和单位转换，不能重复转换。 |
| 滚动目标是否成立 | 指针位于可滚动正文或其轨道，目标轴确有内容溢出；使用有界高度。检查实际滚动容器的 `scrollWithWheel`，以及产品的滚动开关；外层固定壳禁用滚轮不代表内层正文禁用。确认应用焦点、修饰键状态以及浮层、模态层或正在消费滚轮的控件没有改变目标。 |
| 与库内路由如何分界 | 在同一实际宿主中，先向目标正文内设置正确的 `Pointer()`，持续绘制至布局与悬停目标稳定，确认纵向偏移未到下界，再在帧前仅注入一次 `Wheel({0.f, -1.f})`，观察随后帧的滚动偏移。人工注入可用而真实滚轮不可用，优先检查宿主接收、转换与转发；人工注入仍无效且前述条件满足，应保留最小复现检查库内路由，不把问题直接归为使用方错误。 |

日志应在接收或入队位置旁记录，不另建队列消费者。诊断注入仅用于定位；正常接入每个真实事件只转发一次，不保留逐容器滚轮回调、第二套滚动偏移或每帧 `ScrollTo()` 补偿。容器选择、边界传递和滑块交互由库内部处理。

验收要在实际宿主分别测试正文上滚轮、轨道上滚轮、滑块拖拽、嵌套区域到边后的父级接续，以及失焦后恢复。自动化容器测试或演示宿主可用，不能代替当前消费宿主的滚轮验收；没有取得实际事件记录前，不能宣称此症状已修复或已确定责任。

## 线程与关闭迁移

Runtime 仍要求在所属 UI 线程串行使用。可继续在宿主帧循环直接调用它；需要异步提交时，链接 Execution，并在执行器线程创建 UiSession。宿主已有线程可实现 Executor，或在该线程创建 HostQueue 并持续 Pump/Drain；需要库工作线程时才链接并创建 SerialWorker。Runtime 不会自动创建工作线程。

自定义 Executor 的 TryPost 不得内联执行，接收的任务必须按投递顺序串行执行且仅执行一次；拒绝或抛异常表示未接收。实现 IsCurrentThread 与不抛异常的 ReportFailure，并在已接收任务执行完且没有活动事务/帧的空闲边界调用 DrainCleanups()。退出线程前调用 DrainCleanups(true)，释放全部依赖会话。清理与错误回调不得重入排空。

Submit/Close 的 future 表示事务或释放完成，不要在执行器线程等待排队任务。关闭中拒绝新事务，已经关闭再次 Close 成功。投递失败可保留会话后重试；会话被丢弃后，执行器保留清理记录，在后续空闲排空时释放 Runtime，因此执行器仍须存活并继续运行。

HostQueue::Close 停止接收新任务，后续 Pump/Drain 执行已接收任务并在空闲时关闭会话。队列应在所属线程排空并销毁；带待执行任务或清理记录的队列在其它线程销毁会终止进程。SerialWorker::Shutdown 在工作线程之外排空并等待退出；工作线程内调用不能等待自身结束。库执行器不会自动把宿主图形设备变成可跨线程使用。

## 平台服务与资源迁移

宿主可以用 Runtime::BindPlatformServices 提供剪贴板、光标、IME 等服务，并保留返回的 PlatformBinding。Reset/析构在任意线程（包括帧内）撤销回调并等待正在执行的回调；旧绑定不会清除替换后的新绑定。绑定对象本身的访问仍需串行。此保证仅覆盖回调撤销，不改变平台对象和图形对象各自的线程要求。

在宿主 UI 线程结束活动帧，撤销平台绑定，结束引用 Runtime 的 Context/机制对象，再完成 Runtime 或 UiSession 的关闭。释放渲染器前由宿主等待相关 GPU 工作完成；设备、窗口、回调捕获对象及其它借用资源必须保持有效直至相应使用结束。AddFont 在帧外复制字体数据；空 FontHandle 使用该 Runtime 的默认字体。

## 渲染器和字节码迁移

DX11 的 Dx11Options::shaders 与 DX12 的 Dx12Options::shaders 支持宿主成对提供顶点/像素字节码，构造时复制。空选项采用库内离线编译的默认程序，无运行时 D3DCompile、D3DReflect 或自动编译回退。

| 接入 | 默认和外部程序契约 1 | 最低设备能力 |
|---|---|---|
| DX11 | FXC DXBC，vs_4_0 / ps_4_0 | feature level 10_0 |
| DX12 | FXC DXBC，vs_5_0 / ps_5_0 | feature level 11_0 |

字节码不能在两个提交器之间混用。外部程序保留 ISGN/OSGN/RDEF，以及公开配套 HLSL 的签名、b0 列主序 64 字节矩阵、t0 纹理和 s0 采样器。DXIL、更高 profile 或额外接口不属于当前契约。设备能力不足或程序不兼容应报告失败，不假定更换系统会自动兼容。内置程序固定了明确的能力基线；这不能代替目标系统、驱动与宿主验收。

VulkanOptions::loadFunction 可由宿主提供函数来源，空值使用系统加载器；地址及设备在适配器存活期间有效。descriptorPool 可借用宿主支持逐项释放的池，未提供时由适配器创建并释放；pipelineCache 始终借用。顶点与片段 SPIR-V 成对提供并复制，使用契约 1；apiVersion 必须是宿主实际启用的实例/设备版本。完整接口和限制以公开 Vulkan.h、对应源码适配及随包渲染器说明为准。

公开 RenderFrame 也允许宿主实现自己的提交器。库的有界程序检查用于接口兼容判断，不是完整字节码验证器或不可信程序的安全边界。创建失败应保留诊断；Recreate 失败后停止渲染，成功重试后恢复。更换设备应重建适配器。

## 验收与迁移检查

依次确认包内公开目标、Runtime 所属线程、输入/显示参数、正常帧输出、关闭拒绝后的重试或排空、平台撤销和 GPU 资源回收。自定义执行器尤其要验证关闭与线程退出；外部着色器验证接口拒绝、设备失败及恢复。普通组件和无设备模板通过，不代表宿主图形循环通过。

已有本机 Windows Debug/Release 回归与图形兼容测试。具体计数和复现命令由仓库验证说明维护；本页不宣称全系统、全驱动、Linux/macOS 或任意消费环境验收完成。升级后在目标消费环境重新验收，并将组件用法技能与所用源码快照一起更新。
