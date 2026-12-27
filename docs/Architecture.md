# MeldraUI 架构

**中文** | [English](Architecture.en.md)

状态：2026-12-22。已实施 UI 引擎隔离、可选宿主接口重构及 Win32 DirectComposition 叠加层静态库；迁移映射见[宿主接口重构与迁移](Host-Integration-Migration.md)，运行记录见 Validation.md，设计决策和替换范围见 Engine-Isolation-Design.md。

## 产品与交付

工作区开发多款独立交付的 C++ 菜单源码产品。VioletUI 提供完整组件和演示；SlateUI 是少量浅色组件的独立架构验证，尚不是完整第二组件库。产品不互相依赖，各自拥有完整视觉、Theme、控件、组合与业务示例。

客户只使用产品 API 和 meldra 的 Runtime、输入事件、资源句柄、绘制帧。客户拥有业务值、窗口、设备、交换链、提交调度和 Present；Runtime 拥有 UI 引擎会话与帧生命周期。客户无需创建或切换 ImGui 上下文，也无需调用 ImGui 的帧函数。

库的公开契约只描述 UI、平台、提交和执行接入，不指定消费应用或其他基础设施库。多库组合、业务线程协调、应用配置和联合验收由消费方维护；内部演示仅展示本产品用法，不构成宿主业务接口。

源码内部化表示 API 和编译依赖隔离，不隐藏所交付源码或第三方许可证。当前私有实现仍链接锁定版本的 ImGui；尚未实现符号重命名或第二套 UI 引擎。

## 目录和依赖

```text
products/<Product>/
  include/<prefix>/              自己的公开组件、Theme、Context 和组合 API
  src/style/                     本产品样式解析与引擎中立样式映射
  src/state/                     本实例动画、缓存、消息和机制实例
  src/widgets/                   本产品基础控件，逐控件拆分
  src/containers/                Menu、Card、Scrollbar 配色入口
  src/components/                Form、Popover、Dialog、Select、Pagination 等组合
  src/layout/                    产品布局入口
  samples/                       仅依赖公开 API 的无设备客户示例
  examples/                      本产品的内部比较演示
  tests/                         公开客户端及私有回归
  assets/ docs/ product.json      资源、接入说明、依赖清单
shared/Layout/                   盒模型、纯布局测量与排列
shared/UiCore/
  include/meldra/core/          Vec2、Color、资源句柄、ItemRef
  include/meldra/display/       系统显示快照、LU/DPI 换算
  include/meldra/geometry/      坐标、裁剪、约束
  include/meldra/input/         中立输入队列与宿主反馈
  include/meldra/graphics/      Canvas、Drawing、拥有数据的 RenderFrame
  internal/                      画布和流布局的私有目标协议
shared/UiRuntime/
  include/meldra/runtime/       Runtime、FrameScope、平台服务
  include/meldra/containers/    无视觉容器、ScrollArea、共享 Scrollbar 接口
  include/meldra/overlays/      无视觉浮层与模态容器接口
  include/meldra/layout/        DrawLayout、AutoResizer 接口
  internal/meldra/detail/       Engine 和分职责 UI 能力协议
  src/                           UI 线程、帧生命周期和资源入口
  tests/                         容器、滚动与尺寸机制的原生回归
engines/ImGui/
  src/native/                    会话、输入转换、字体图集、帧转换、能力适配
  src/containers/                原生窗口、输入归属、滚动和帧观察桥接
  src/overlays/ src/layout/       当前引擎的浮层和布局适配
  internal/                      仅限测试/高级接入的原生互操作
integration/platforms/Win32/      可选系统输入、DPI、剪贴板、IME、光标
integration/execution/            可选执行接口、宿主队列、会话和独立工作线程目标
integration/renderers/            可选 DX9/DX11/DX12/Vulkan 提交器
integration/hosting/Win32Overlay/ 可选独立叠加层宿主：公开表面 + D3D11/D3D12 后端、目标跟随/外部状态策略、输入区域
support/demo/                    演示窗口、设备、交换链和 Present
third_party/                     锁定源码，禁止修改以适应本项目
```

```mermaid
flowchart TD
    Client[客户程序] --> Product[独立产品组件]
    Product --> Runtime[UiRuntime 公开入口]
    Product -. 私有能力协议 .-> Engine[选定的 UI 引擎]
    Runtime --> Engine
    Product --> Core[UiCore + Layout]
    Engine --> Core
    Runtime --> Frame[RenderFrame]
    Client --> Submit[所选提交器或自有引擎]
    Frame --> Submit
```

产品 PUBLIC 只依赖 UiRuntime；UiRuntime PUBLIC 只依赖 UiCore；UiCore 只依赖 Layout 和标准库。产品 src 可以使用私有 UiProtocol，不能包含原生引擎头。只有选定引擎、私有提交适配和明确的原生回归测试取得 ImGui 编译配置。图形系统依赖不会沿产品目标传播。

可选执行层的 Executor/HostQueue/UiSession 属于 MeldraUI.Execution，默认单线程实现属于 MeldraUI.Execution.SerialWorker。产品不强制依赖工作线程。执行器保留会话清理记录，宿主在空闲和关闭边界排空；Runtime 本身继续只在所属 UI 线程串行访问。平台绑定支持独立撤销宿主回调，渲染器通过选项接收程序、资源与函数来源。详见带接入模块包的 integration/execution 与 integration/renderers 双语 README。

MeldraUI.Hosting.Win32Overlay 是独立于产品 UI 和内部演示的可选静态库，采用“无策略呈现表面 + 内置默认策略 + 外部状态覆盖”的结构。公开门面 `Win32Overlay` 拥有叠加窗口、无重定向表面和私有 Win32 平台绑定，只借用调用方的 `Runtime` 及中立显示类型，不传播 D3D、DirectComposition 或引擎头；图形实现隔离在私有后端接口后。链接默认目标 `MeldraUI::Hosting::Win32Overlay` 使用 D3D11 设备、立即上下文、composition 交换链与 DX11 提交器；链接互斥目标 `MeldraUI::Hosting::Win32Overlay.D3D12` 使用 D3D12 设备、直接命令队列、RTV/SRV 描述符堆、命令列表/分配器、Fence 与 DX12 提交器。两者公开 API 与窗口/策略层相同，只切换图形后端。

叠加层默认策略不依赖产品 UI：提供 `targetWindow` 时每帧计算目标客户区或扩展外框的物理像素矩形并跟随移动/缩放，按 `hideWithTarget` 处理隐藏、最小化和 DWM cloak；`topMost=false` 的绑定叠加层以目标为 Win32 owner，不带 `WS_EX_TOPMOST`，紧贴目标上方并随目标一起被其他普通窗口覆盖。没有目标时回退独立浮动窗口，可用内置 `draggable` 或 `BeginWindowDrag()` 移动。业务通过 `SetStateProvider` 返回 `optional<Win32OverlaySurfaceState>` 可优先覆盖几何/可见性，`nullopt` 回退内置策略。外部几何提供者、遮挡策略与目标追踪不需要进入底层呈现表面。

输入路径与渲染层次分离：`clickThrough=true` 为无重定向表面、分层鼠标穿透、预乘 Alpha 的零接触模式；`clickThrough=false` 可接收产品输入，`SetInteractiveRegions` 以窗口区域限定可点击的产品矩形，其余透明区域透传到目标。非交互 HUD 绘制（Canvas 图形、文本、动态标记）应放在独立的 `clickThrough=true` 层；每个拥有平台/输入绑定的 `Win32Overlay` 使用自己的 `meldra::Runtime`，避免两个帧循环互相覆盖焦点/指针。功能菜单显隐属于业务状态，宿主不内置按键或菜单状态；隐私等业务配置由业务运行时持有，宿主提供 `SetCaptureExclusion`/`CaptureExclusion`，多叠加层由薄 `Win32OverlayCaptureGroup` 原子应用与回滚。菜单开关、Canvas HUD、目标按钮透传与目标绑定演示见 support/demo/overlay-demo；API、限制与测试边界见 integration/hosting/Win32Overlay 双语 README。

透明表面的公共交换链参数、DirectComposition target/visual 绑定、Resize 与 Present 集中于模块私有 CompositionSurface；设备、队列、渲染目标与 GPU 同步保留在后端。隐藏/最小化仍通过同一 Runtime 推进空帧并取消输入，跳过产品回调与提交，按本实例调用间隔补足最多 10 ms 的消息等待；不改变已呈现帧索引。交互区域先通过 Win32 应用，成功后提交缓存；区域与 Fence 事件均有明确的 RAII 所有权。

目标探测集中于宿主私有 TargetState：绑定时在构造与每次 Draw 的 provider 前各采集一次，默认放置、显隐及公开 TargetState() getter 共用值快照；浮动模式不探测目标。detectTargetState 默认开启，关闭后跳过额外的前台/显示器探测，仍保留基础跟随和显隐；WindowFrame 绑定也跳过额外客户区测量。可选 foregroundOnly 按根 owner 归属处理前台，仅按需保留该查询，外部显式状态仍优先。客户区相对显示器的 PartialMonitor/CoversMonitor 只描述几何，不报告独占或独立翻转；未知查询保留未知。采集本身不分配堆内存；实现没有进程内接入、ETW、后台线程、抓屏或全局目标缓存，两个图形后端复用同一采集/策略实现。

## 设计方式

- Runtime 是窄门面，FrameScope 使用 RAII，Context/StyleScope 使用 PImpl 隐藏实现；普通控件保持类型明确的函数和值对象。
- Engine 是按运行实例拥有的生命周期/资源策略；UI 实现能力按 flow、appearance、interaction、overlay、paint 分职责，构建时绑定选定引擎。不是服务定位器，没有全局运行实例注册表。
- Canvas/Drawing 使用检查生命周期的窄目标适配；绘制帧是拥有网格和纹理版本的不可变使用快照。客户可以自行提交，无原生 GPU 回调穿过边界。
- 产品优先组合自己的基础控件。颜色选择器使用产品 HSV 逻辑、梯度、指针平面和 InputNumber；头像用自己的三角网格，不依赖原生控件实现或纹理指针。
- 业务值和稳定 ID 由调用方持有。布局 Node 仅本帧几何；不实现 DOM、CSS 解析、响应式模型、Widget 继承树或业务总线。

## 布局、容器和样式

Layout 提供 BoxModel/BoxRects、Row/Column/Box、margin/border/padding/gap/Spacer、Auto/Fixed/Fill、伸展/收缩和最小最大约束、Row 换行、对齐与嵌套。尺寸统一 border-box，Measure/Arrange 的占位包含 margin；所有几何只有一套来源，具体契约见 Box-Model.md。它不读取 UI 会话或主题；纯 measure 不绘制，内容插槽每帧最多执行一次。

ContainerRuntime、FloatingRuntime、DialogRuntime 显式借用 Runtime，必须先于 Runtime 销毁。产品 Context 拥有这些机制实例，客户使用普通组件时无需管理它们。根菜单可以整体移动，movable/resizable 独立配置；子区域只负责布局、裁剪与滚动。容器事件为同步目标到父级通知，不重放输入或撤销业务修改。

公共容器无背景、边框与装饰。产品绘制外壳。通用 Scrollbar 共享几何/交互/覆盖绘制，产品只注入配色；默认 4 LU、内部固定预留 8 LU 轨道区域、悬停显示，拖动保持显示。AutoResizer 提供同步尺寸，不保留 DOM 观察器。

Card/Dialog 使用弹性头部、正文、页脚；头尾固定，仅正文滚动。Popover/Select/Dropdown 使用无视觉浮层机制；内容宽度和外框宽度分别定义。Dialog 每次打开在菜单内居中，失焦只取消拖动、保留打开状态和数据；临时非模态浮层失焦收起。

Theme 留在产品内：基础值 → 语义/组件覆盖 → 显式实例 Options。色板、间距、字形尺寸、圆角、描边和动效统一解析。UI 线程可在本实例 StyleScope 外替换，不要求此时是当前会话；失败不改变旧值。作用域退出恢复被修改的样式、字体及嵌套缩放。

尺寸采用 96 DPI 基准 LU。平台或客户自动提供当前窗口 DPI、客户区和工作区；只按 DPI 转换一次。分辨率只改变可用空间，不额外放大；不足时重排和滚动。framebufferScale 独立处理，不变成第二次菜单缩放。

## 运行、资源和提交

一个 Runtime 在其 UI 线程上串行使用，同一线程不允许重叠两个活动 UI 帧。FrameScope.End 只执行一次；异常或未 End 会取消帧。字体数据在帧外复制注册；默认空 FontHandle 仅指完全空值。CPU RGBA8 图片由 Runtime 注册并产生实例/代际句柄；不能把 GPU 地址强转成 ImageHandle。

Canvas/Drawing 只在所属帧有效，ItemRef 在所属帧结束后过期。RenderFrame 拥有顶点、32 位索引、批次、裁剪、图片句柄和纹理版本字节，可以跨后续帧和 Runtime 销毁后保留。当前尚无公开的原生 GPU 图片导入、异步字体更新或文本塑形扩展接口。

产品绘制、表格行装饰与滚动条局部层均通过所属 Runtime 的 Painter 复用本帧 DrawList 目标；显式原生互操作保留独立入口，不建立当前 Runtime 注册表。旧 Canvas 不会在新帧重新绑定。ItemRef 通过本帧连续发放区间验证，保留 owner/frame 检查并拒绝编号溢出。

可选提交器借用设备与命令对象，负责自己的 GPU 纹理缓存，不创建客户窗口或交换链。DX12 的描述符分配释放由客户提供。缓存重置/销毁前，宿主必须等待该设备上的相关 UI 提交完成；运行中不自动释放仍可能被 GPU 使用的旧图片版本。长时间动态创建/移除大量图片的应用应在安全同步点重置资源。

提交器目前私有复用锁定的官方提交代码，使用独立的仅供提交会话。它们消费中立 RenderFrame，不读取产品会话；未来其他 UI 引擎也可生成同一格式。完全去除 ImGui 链接时还需替换这些私有提交实现。共享的 NativeFrame 按提交器实例保留 CPU 绘制列表及缓冲容量，每次只提交当前活动列表，ResetResources 时释放列表；这不改变 GPU 资源的等待和释放约定。Runtime 结束帧时从实际绘制批次收集、排序并去重图片槽位，只保留被引用的不可变纹理版本，不遍历全部注册历史。

Layout 的纯测量复用仅属于一次 Measure/Arrange 操作，按节点和实际内容宽度区分；递归排布共享本次结果，操作结束即销毁，不增加公开状态或跨帧缓存。

## 构建与交付

默认关闭示例即可构建无图形依赖的 UI 库。MELDRA_UI_UI_ENGINE 当前只接受 ImGui；未知实现明确报错，尚无第二真实引擎。

ExportProduct.py 按 product.json 复制单产品、共享模块、引擎、锁定依赖和文档，生成摘要后发布。默认不带平台/图形接入；--with-integrations 加入正式可选接入；--with-demos 同时带正式接入及内部比较演示。所有包均不带其他产品和内部测试。详细命令见产品 Integration.md。

## 头文件路径与模块归属

include/meldra 是公共基础库的引用前缀，不表示 ImGui 原生接口。Layout、UiCore、UiRuntime 通过各自目标的 include 搜索根共同提供这些路径；产品公开头使用自己的前缀。internal 的可见性由实现目标的编译依赖控制，不靠目录名自动隔离。

容器与滚动回归位于 shared/UiRuntime/tests，相应说明位于 shared/UiRuntime/README.md。UiCore/README.md 只说明基础类型、输入与绘制数据。产品 Context 公开头不承载其 PImpl 的容器机制依赖；Menu、Dialog、Popover 各自声明实际需要的公开机制依赖。

## 本次操作的性能边界

Grid 的最短列选择、自然测量和排布共享操作内测量上下文，按节点及有效内容宽度复用，移动子树只转移根的测量身份，不在 Node 保存缓存。Table 以调用入口选择快照建立行成员索引；自身选择交互刷新索引，用户内容回调写入调用方选择值于下一次调用呈现。
内置文字行或所有自定义列提供纯高度测量时，产品计算一份行高/偏移，私有 Grid 负责可见和原生导航范围、游标与滚动范围，正文/固定列共用。无测量的自定义内容继续完整提交，不猜测高度或重复执行绘制。
Runtime 与 InputQueue 交换可复用的拥有事件缓冲，引擎只在 Begin 同步借用事件。字体图集更新直接填充新拥有的 RGBA 快照，转移到纹理记录；每个 RenderFrame 继续保留不可变像素版本，不因复用而覆盖旧帧。
