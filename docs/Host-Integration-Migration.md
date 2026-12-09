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
