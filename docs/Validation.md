# 验证范围与复现

**中文** | [English](Validation.en.md)

本页记录工作区验证基线与复现方法。测试结果与源码版本、构建选项和运行环境相关；自动构建结果以对应提交的 Actions 记录为准。

## 0.9.1 修订验证（2026-12-29）

本补丁只改变 Win32Overlay 显示亲和性的调用路径（见[发布指南](Publishing.md)）。本机 Windows 10 22H2（19045）Debug / Release 的 `Hosting.Win32Overlay*` 六项测试各 6/6 通过；完整的 59 项基线仍是下方的 0.9.0 记录，未在本补丁上重跑。Windows 11、旧版 Windows 10 及“桩被挂钩”的阻断分支未实机验证。

## 0.9.0 发布基线（2026-12-27）

下面的最终性能记录对应本版实现：工作区 0.9.0、VioletUI 0.16.0、SlateUI 0.5.0。后续各节按完成阶段保留历史版本、测试数量和当时发布状态，不作为当前发布状态。最终源码已完成 Debug / Release 各 59/59 CTest、独立离线源码包客户与精确几何对比；版本调整后重新执行必要检查。发布范围和迁移见[发布指南](Publishing.md)。标签工作流另行验证正式版本的 SDK、源码和演示附件；其执行结果以对应 Actions 为准。

## 剩余性能路径收敛（2026-12-27）

本节为当前最终状态；下节同日记录保留此前阶段的实测基线，其未完成项和选择查询约定由本节更新。

- Table 使用调用入口选择快照，预期 O(N+S) 构建、常数成员查询。自身选择交互即时刷新；用户内容回调直接修改选择保留其结果，下次调用呈现，最终 selectionChanged 仍比较数组。行数据校验与绘制作用域独立。
- 所有自定义列有纯 cellMeasure 时，每行每列只测一次，以最大内容高度加 padding 和 rowHeight 下限生成一份可变行几何，正文/固定列共用可见与原生导航裁剪。缺少测量时保留可撑高的完整提交；低估明确拒绝，不猜测或回放绘制。
- Grid 选列、自然测量及排布复用操作内上下文和移动根测量身份；64/512 项 Masonry 的纯测量为 64/512 次。Runtime 自动复用 InputQueue 缓冲并同步借用事件；原 Take() 的独立所有权不变。字体图集直接填充新拥有的 RGBA 快照后转交，不覆盖旧帧。
- 最终 Debug / Release 全量构建和各 59/59 CTest 通过。覆盖可变行高、96/120/144/192 DPI、固定列、滚动到底、列宽/筛选变化、Down/PageDown 真实导航、非法测量与嵌套原生表格池重分配；RGBA/Alpha 更新和帧/Runtime 外像素生命周期通过。2,000 组网格输入各跑 Rows/Masonry，以及 2,000 组通用布局，与旧版本几何精确一致。
- 两产品含接入的独立源码 ZIP 在工作区外逐项核对摘要/MIT，再用解压包内 Skill assets 经公开目标离线构建运行；生成用法和技能检查 147 项、0 过期，文档链接检查通过。无新增人工视觉/多屏/跨 GPU 验收。
- 下表相对上一轮已优化的六库冻结基线；MSVC x64 Release，同一客户端，三组前后交替、无并行构建/测试，表格预热 12 帧后取 31 帧中位数，再取三进程中位数。表格 640×360 LU、96 DPI、三列各 150 LU，仅计 Table；图集用例每帧强制更新并计整帧，分配另计。

| 用例 | 前 | 后 |
|---|---:|---:|
| 10,000 行、半数选择 | 404.233 ms | 19.073 ms |
| 10,000 行、测量高度及左右固定列 | 26.376 ms | 2.192 ms |
| 128 个输入事件消费 | 3.448 µs | 1.013 µs |
| 512×128 RGBA 图集更新整帧 | 102.430 µs | 24.350 µs |
| 512×128 Alpha 图集更新整帧 | 124.850 µs | 95.980 µs |
| 512 项瀑布流、常量高度测量 | 784.070 µs | 818.800 µs |
| 10,000 行内置文字 | 1.367 ms | 1.439 ms |

测量自定义行绘制 30,000→15 次；128 事件消费预热后分配 13→0；512×128 图集更新整帧请求字节 526,170→263,987，少一次整图临时拷贝。常量测量瀑布流主要减少重复测量/分配，不把小幅计时变化作为稳定 CPU 加速。完整前后分布、未加速/回退场景和程序/库/源码摘要保存在忽略的本地证据中；仍需全量键校验与纯测量，不代表 FPS。

## 表格、文字与常规绘制性能修复（2026-12-27）

Windows x64 / Intel Core i5-10600KF / Visual Studio 2022；基线为已包含下节优化的审计冻结程序。

- 两产品、表格行装饰与滚动条局部层统一使用所属 Runtime 的帧内 Painter；保留高级 NativeCanvas 原生互操作，移除不用的私有 paint::Current。Polyline 复用转换缓冲，ItemRef 改为发放区间验证；仍拒绝过期、跨实例、未发放编号与溢出，不重新绑定旧 Canvas。
- 八个选项组件共用的校验对大列表改用局部索引排序，小列表保留无分配路径。Table 的行键索引同时用于选择提示和表头统计，提示逐次核对当前字符串；批量全选合并/过滤一次，同步 Cell 辅助回调直接调用，避免逐行类型擦除分配。页外键、不可选项、既有顺序及最终 selectionChanged 比较保留。
- 全部为内置单行文字时，正文与固定列通过私有 Grid 的原生裁剪仅提交可见行；自定义单元格仍允许撑高并完整布局。所有行仍校验 key/selectable。Text/Caption 共用 UTF-8 省略准备，普通文字借用视图，二分候选复用缓冲；表格不再为垂直对齐重复截断正文。Grid 自然高度测量与最终安排共用本次测量，Masonry 选列测量仍独立；导航菜单移除重复安排，非换行布局预留临时容量。
- 最终 Debug / Release 全量构建及各 58/58 项 CTest 通过，包括公开客户程序/Recipes、引擎边界、真实输入与四个后端的既有启动回归。新增 16/17/10,000 项校验、回调中原位修改/清空/重分配选择数组、96/120/144/192 DPI 与小数行高下固定文字列滚动到底、Grid 测量复用和 Canvas/ItemRef 有效期测试。随后追加内置文字裁剪的真实向下键导航越过视口回归，相关目标单独重测。2,000 组布局尺寸、四层矩形和 overflow 与优化前语料精确一致。
- 两产品含正式接入的独立源码 ZIP 已导出至工作区外，VioletUI 508 项、SlateUI 297 项文件摘要及 MIT LICENSE 原始字节全部一致。解压后的包内 Skill assets 仅用各自公开产品目标，分别离线构建并运行 Usage Recipes；新私有辅助头随包完整交付，无工作区源码回退。没有新增人工视觉验收。
- 同一公开 CPU 负载静态链接前后实现；冻结旧程序摘要与审计一致。三组进程按“前/后、后/前、前/后”交替执行，计时阶段不并行构建/测试，预热后取进程中位数，再取三进程中位数。分配计数另行调用。表格为 640×360 LU、96 DPI、三列各 150 LU；自定义内容为 1×1 占位；只计 Table 调用，不含外层帧、StyleScope、GPU 或 Present。

| CPU 用例 | 优化前 | 优化后 |
|---|---:|---:|
| 10,000 行自定义单元格、全部选中 | 852.291 ms | 16.826 ms |
| 10,000 行自定义单元格、不启用选择 | 15.247 ms | 13.655 ms |
| 10,000 行自定义单元格、左右固定列 | 26.983 ms | 23.730 ms |
| 10,000 行内置文字 | 20.470 ms | 1.289 ms |
| 10,000 项选项唯一性校验 | 405.658 ms | 2.365 ms |
| 4,096 字符省略测量 | 17.186 µs | 14.137 µs |

- 稳定计数：常规 Canvas 取得由 2 次分配降为同帧预热后 0 次；32 点 Polyline 由 1 降为 0；10,000 行无选择/固定列各由 30,059/70,067 次分配降为 10,053/10,067。自然文字测量由 1 次降为 0，512/4096 字符省略由 11/14 次降为 1/1。512 常量叶子 Column Arrange 由 18 次/51,468 请求字节降为 2 次/12,351 字节，耗时约 1% 变化不作为稳定 CPU 加速；10,000 次 LastItem 分配降为 0。64 叶 Grid Rows/Masonry 测量由 128/192 次降为 64/128 次。
- 内置文字回调从 30,000 降至 24；自定义单元格仍执行 30,000 次，可见占位仍为 24 个。公开 selection.keys 允许任意直接修改，未命中或失效提示仍需扫描当前数组以立即观察回调修改，不能宣称所有部分选择、自定义内容组合消除了最坏 O(N×S)。InputQueue 容量转移与字体图集更新复制未改。本地证据含前后程序、所测静态库、源码摘要、三轮原始数据、精确几何语料和双语报告；这是 CPU 压力比较，不代表 FPS、跨 GPU/多屏或人工视觉验收。

## 库内部测量与帧转换性能优化（2026-12-27）

Windows x64 / Intel Core i5-10600KF / Visual Studio 2022：

- Layout 在单次 Measure/Arrange 内按节点和实际内容宽度复用纯测量，递归排布共享本次结果；复用存储按需初始化，不进入公开 Node，也不跨帧保留。不同宽度、换行、伸缩、min/max 与盒模型规则保持原链路。
- Session::End 从实际批次收集、排序和去重纹理槽位，保留原槽位顺序与不可变版本，移除全部图片注册历史乘以全部批次的扫描。四个提交器共用的 NativeFrame 按实例复用 CPU 列表及顶点/索引/命令容量，只提交活动列表；显式重置释放列表，GPU 等待及纹理生命周期约定不变。
- Debug / Release 全量构建通过，最终两种配置各通过完整 58/58 项 CTest。包含新增 Renderer.NativeFrame、Layout/Canvas 的复用与异常恢复回归、两款产品、公开客户程序/Recipes、引擎/接入边界、DX9/DX11/DX12/Vulkan 启动、DX11/DX12 WARP、Canvas 和透明层回归。2,000 组确定性树与优化前比较：测量尺寸、全部节点四层矩形及 overflow 精确一致。
- 两款含正式接入的独立源码 ZIP 均重新导出，VioletUI 506 项、SlateUI 296 项文件摘要及 MIT LICENSE 一致；工作区外的解压文件逐项核对后，使用包内固定依赖和公开目标构建并运行两款产品各 D3D11/D3D12 客户程序，四项均通过。客户程序断言 16 层布局仅测量一次，并在实际叠加窗口逐帧提交 1,000 个交替图片批次，覆盖隐藏/恢复、两种目标绑定与探测设置；没有工作区源码回退。
- Release 微基准使用同一份源码与设置、静态链接前后实现；预热后按“前/后、后/前、前/后”交替执行三组进程，无并行构建/测试。下列值为三次进程中位数的中位数。布局每进程预热 5 次、测 9 个批次，深度 16 每批 10 次；绘制转换预热 25 次、测 9×1000 次；End 每用例丢弃 20 帧，再取 90 帧中位数。

| CPU 用例 | 优化前 | 优化后 |
|---|---:|---:|
| 单叶节点 Measure | 0.136 µs | 0.134 µs |
| 16 层固定宽 Box 的 Measure | 26,745.080 µs | 8.460 µs |
| 同树 Arrange | 52,199.140 µs | 20.540 µs |
| 512 个恒定尺寸叶子的 Measure | 152.377 µs | 147.280 µs |
| 10,000 张已注册图片、1,000 批次仅用 2 张的 End | 5,870.300 µs | 32.600 µs |
| 64 个三角形网格的 NativeFrame 转换 | 20.823 µs | 1.843 µs |

- 深度 16 的叶节点测量调用由 Measure 65,536 / Arrange 131,070 次各降至 1 次；稳定 1/8/64 网格每次转换的原生缓冲分配由 3/24/192 次降至 0。该计数不涵盖所有 C++、RenderFrame 或 GPU 分配。平铺用例约 -0.7% 至 +3.3% 的变化属于小幅波动，不作为普遍加速承诺。
- 基准源码、编译信息、前后可执行文件摘要、三轮原始数据与双语报告保留在 Git 忽略的本地证据目录。上述为 CPU 路径和冗余工作的压力比较，不代表普通菜单、Present 或游戏 FPS；没有新增跨 GPU、多屏或人工视觉验收。

## Win32 叠加层目标快照与可选探测（2026-12-27）

Windows x64 / Visual Studio 2022，独立构建目录：

- 目标查询集中到宿主私有 TargetState，两个后端共用；构造及每次 Draw 的 provider 前采集一次，getter/Pump 不重查。初始隐藏目标不会先显示叠加窗口；provider 显式状态优先，返回 nullopt 使用同一快照回退。
- 外部客户程序发现初始隐藏窗口的内部 WM_PAINT 可使 Pump 持续空转；改为 BeginPaint/EndPaint 消费内部绘制请求，增加初始隐藏 + RDW_INTERNALPAINT 后 Draw 返回且保持隐藏的回归。
- `detectTargetState` 默认 true。false 跳过额外前台/显示器查询，WindowFrame 绑定也跳过额外客户区测量；基础窗口跟随、可见样式、最小化与 cloak 检查保留。显式 foregroundOnly 仍按需采集前台归属。采集本身没有堆分配，没有后台线程、ETW、注入、目标改写或跨实例全局缓存。
- Debug / Release 各 6/6 个 `^Hosting[.]Win32Overlay` CTest 通过，含 TargetState、ResourcesAndRegions、D3D11/D3D12 核心与 VioletUI E2E。覆盖两种探测配置、快照一致性、隐藏/恢复、前台归属/未知、provider 优先级、实际显示器大小客户区、数学跨屏包含、RTL 坐标、非法句柄及目标样式/owner 保持。两个直启演示均重新构建 Release。
- 本机 Release 微基准：可见 640×360 无激活目标窗口，预热各 500 次，三个查询路径轮换顺序各 9×2000 次，取批次均值的中位数。旧客户区查询为 0.468 微秒，开启额外探测 1.700 微秒，关闭后 0.480 微秒；批次范围分别为 0.448–0.534、1.678–1.942、0.463–0.669 微秒。只测 CPU 目标查询，不代表整个 Draw/Present、游戏 FPS 或其他设备；基准材料留在忽略的本地目录。
- 已按实际 CTest 清单核对 CI 选择：默认仅排除四个需要图形设备的叠加层测试，TargetState 与 ResourcesAndRegions 继续运行。此为本地选择检查，未执行新的云端 workflow。
- UsageSkillsTests 10/10、ExportProductTests 30/30、ArchitectureTests 3/3 通过；147 份生成文件无过期，220 份 Markdown 的 1238 个本地链接无失败。两款含接入源码 ZIP 的 506 / 296 个文件摘要及 MIT LICENSE 一致。
- 最终两款源码 ZIP 解压到工作区外，使用包内固定依赖、仅链接公开产品/Overlay 目标，分别构建并运行 D3D11 与 D3D12 客户程序，四项均通过；验证两种探测配置、ClientArea/WindowFrame 绑定、初始隐藏 Draw、provider 读取、恢复、覆盖实际显示器、关闭后快照保留及目标无改写，没有工作区源码回退。

客户区覆盖显示器只表示几何，不证明独占全屏或独立翻转。本次未做真实独占游戏、混合 DPI 跨屏或跨 GPU 人工视觉验收；当前改动尚未随 0.8.0 发布。

## Canvas 使用说明与 0.8.0 发布准备（2026-12-27）

- 工作区版本准备为 0.8.0，VioletUI 0.15.0 / SlateUI 0.4.0 产品版本不变；同步双语发布范围、迁移说明、Canvas 用法与生成 API/Skill 参考。Canvas 为既有公开能力，没有新增绘制 API。
- UiCore 中英文文档使用相同代码片段；包外客户程序仅链接公开 MeldraUI.UiRuntime 目标，在 144 DPI 下通过 Release 编译与运行，输出 92 vertices。
- 两产品的 `--with-integrations` 独立源码包重新导出并解压到工作区之外：VioletUI 的 504 项、SlateUI 的 294 项文件摘要全部匹配；各自六份相关指南的 37 / 28 个本地链接均有效且留在包内。
- UsageSkillsTests.py 10/10、ExportProductTests.py 30/30、BuildVersionTests.py 4/4、ArchitectureTests.py 3/3、DemoPackageTests.py 11/11 通过；147 个生成文件无过期，220 个 Markdown 的 1236 个本地链接无失败，20 张 PNG 与四份图库文档同步，着色器生成契约检查通过。
- 源码的 Debug / Release 各 10 项相关 CTest 结果见下节；随后仅调整文档与工作区版本，未重复硬件测试或进行新的人工视觉验收。0.8.0 标签与 Release 尚未创建，正式发布流水线仍待发布标签触发。

## Win32 透明叠加层链路收敛与生命周期修复（2026-12-27）

Windows x64 / Visual Studio 2022：

- 两个图形后端的交换链描述、DirectComposition 绑定、Resize 与 Present 收敛至模块私有 CompositionSurface；设备、队列、绘制目标和 GPU 同步保留在后端。绘制仍走 Runtime → RenderFrame → 正式 Dx11/Dx12 提交器，无新增公开组件或第二套 Canvas/资源上传链路。调整尺寸只有在交换链及绘制目标创建成功后才提交尺寸缓存。
- 隐藏与最小化统一推进空 Runtime 帧，跳过内容回调与 GPU 提交，不增加公开呈现帧索引；沿平台失焦路径释放鼠标捕获，引擎失焦路径清除按住状态及排队的快速点击、文字和滚轮。消息等待只补足距本实例上次 Draw 返回不足 10 ms 的部分，避免隐藏循环空转。
- Debug / Release 各通过 10 项相关 CTest：两个 Containers、Engine.InputLifecycle、VioletUI.Keybind / Overlays、Hosting.Win32Overlay.ResourcesAndRegions，以及 D3D11/D3D12 各自的宿主核心与 VioletUI E2E。真实 Win32 消息检查按住鼠标时隐藏、捕获取消、恢复后的新按下/松开、隐藏关闭、帧索引和有界等待；原生引擎回归另检查 trickled 输入清理及同批次失焦/恢复后的新键盘与文字事件。VioletUI E2E 为实际窗口绘制与关闭回归，不代表所有按钮已经自动点击。
- 无 GPU 的资源/区域回归通过：实际 Win32 区域并集与清空、坐标越界拒绝、非法 HWND 造成系统提交失败后保留原区域并能重试；事件句柄在取得后抛异常时自动释放。DX12 Fence 事件改为同一 RAII 所有权；本次没有注入真实 DX12 提交器构造失败。
- ArchitectureTests.py 3/3、UsageSkillsTests.py 10/10、ExportProductTests.py 30/30 通过。双语架构、模块说明、公开 API 注释和两个产品的生成使用参考保持同步。
- VioletUI 0.15.0 的 `--with-integrations` 独立源码 ZIP 已导出并解压到工作区之外，504 项文件摘要全部核对。只链接包内公开产品及宿主目标的 D3D11/D3D12 客户程序和 source-overlay 使用模板均通过 Release 构建；两个客户程序分别完成 3 次菜单呈现、3 次隐藏调用、恢复与关闭，退出码均为 0。构建仅使用包内固定源码，无下载与工作区回退。使用模板仅检查编译，未记作交互验收。
- `UpdateUsageSkills.py --check`：147 个生成文件无过期；`VerifyDocs.py`：220 个 Markdown、1220 个本地链接无失败；`git diff --check` 通过。
- 范围：以上为本机自动输入、生命周期、实际窗口绘制与交付检查；未进行跨屏混合 DPI、人工视觉验收、设备丢失恢复或真实 GPU/GDI 资源耗尽故障注入。

## Card 尺寸参数与公共 Grid（2026-12-27）

Windows x64 / Visual Studio 2022：

- 实现：原有 CardSlots 增加可选纯测量，CardOptions 的 width/height 复用公共 Dimension（Auto/Fixed/Fill、min/max）；MeasureCard 返回指定分配宽度下的自然边框盒。共享 Grid 组合 Row/Column 与盒模型，提供 Rows / Masonry 纯几何和原项索引，可混排卡片、文字等任意内容。Card 测量/绘制共用 Box/Column 与 Divider 布局树，容器层纯测量遵循实际像素分配与视口规则。
- Debug 通过 20 项相关 CTest：Layout.Geometry / BoxModel / Grid，Containers.GeometryAndInput / ScrollAreaAndAutoResizer，VioletUI.Table / Tabs / LibraryCompletion / ComponentGeometry / MenuShell / Theme / ContainerComponents / Controls / ExtendedControls / Popover / PublicClient / Recipes / DemoLayout，以及 SlateUI.Isolation / Recipes。Release 通过 7 项：三项 Layout 与 VioletUI.ContainerComponents / PublicClient / Recipes / DemoLayout。
- 覆盖 Auto/Fixed/Fill、min/max、显式矩形覆盖、首帧页脚、单次内容提交、零宽/极窄轨道、主题变化、小数换行边界和 96/120/144/192/96 DPI；保留原无测量插槽的固定头尾、滚动、裁剪与异常恢复回归。纯几何覆盖断点、隐藏/空项、最短列映射、盒模型与非法配置。
- 默认 VioletUI 独立源码包已导出；将源码与使用模板分别复制到工作区外，只链接包内公开 VioletUI::VioletUI，Release 构建并运行六页 Usage（含 Auto Card、通用 Rows/Masonry、混合内容及隐藏项），输出 56520 recipe vertices。外置使用资料的 312 个本地链接存在且不越出自身目录。该构建使用包内固定源码，不回退工作区依赖。
- ArchitectureTests.py 3/3、UsageSkillsTests.py 10/10、ExportProductTests.py 30/30；生成文档、模板及 API/Skill 来源摘要同步检查通过。
- 文档与技能同步：补齐 Card 尺寸参数/纯测量、共享 Grid、六页模板目录及 UiRuntime 纯尺寸测量说明。UpdateUsageSkills.py --check 的 147 个生成文件无过期；VerifyDocs.py 检查 220 个 Markdown、1220 个本地链接无失败。技能入口格式校验通过；本机两份 VioletUI 技能经备份后同步，每份 69 个文件摘要一致、312 个本地链接可解析且不越出技能目录。
- 范围：以上为纯几何、真实引擎无窗口回归和公开客户构建，不代表本次新增内容已完成真实窗口、多屏跨 DPI 或四图形后端的人工视觉验收。

## VioletUI 0.15.0 版本与使用 Skill 同步（2026-12-27）

- 基础版本由产品清单从 0.14.0 升至 0.15.0；同步当前双语产品入口、接入说明、API 和 Skill 来源摘要。补充品牌区 24 LU 默认分区留白、固定展开宽度、手动偏好保存和自动折叠按钮显隐约定。
- Debug / Release 各重新构建并通过 PublicClient、Recipes 两项检查；生成的版本为 0.15.0，公开版本接口与可编译客户模板通过。`BuildVersionTests.py`：4/4；`UsageSkillsTests.py`：10/10；Skill 入口格式检查通过。
- `UpdateUsageSkills.py --check`：146 个生成文件无过期；`VerifyDocs.py`：218 个 Markdown、1205 个本地链接无失败；`git diff --check` 通过。
- 本机两个正在使用的 VioletUI Skill 安装目录已备份并同步，每个目录的 68 个文件摘要均与仓库来源一致，307 个本地链接均可解析。此版本同步未重新执行源码包验证，下方 0.14.0 的包检查保留为历史基线。

## VioletUI 侧栏品牌与折叠调整（2026-12-27）

Windows x64 / Visual Studio 2022，在启用接入、演示、客户示例与测试的独立构建目录中执行：

- Debug / Release 全量构建通过；两种配置各通过 31 项相关 CTest。选择范围为 `^(VioletUI[.]|Layout[.]|Architecture.EngineBoundary|Hosting.Win32Overlay.*VioletE2E)`，包括产品组件、公开客户程序、Recipes、DemoLayout、布局与引擎边界、D3D11/D3D12 叠加层、DX9/DX11/DX12/Vulkan 启动、DX11/DX12 WARP 和 Canvas 启动。
- MenuShell 以真实鼠标事件覆盖自定义图标选择、固定展开宽度、手动偏好与响应式折叠往返、自动折叠时隐藏按钮并归还导航空间、无页脚的固定按钮，以及 96/144/192/96 DPI。默认按钮区域为 38 LU，上下各留 6 LU；回归同时检查两种手动状态的上下留白、品牌与导航间距、Logo 对齐、主题 navigationTop 显式覆盖、透明度恰好应用一次和插槽每帧只执行一次。
- 本机 DX11 实际运行核对展开、手动折叠、窗口过窄自动折叠和恢复，保存对应运行截图供本次审阅。其余后端仅完成上述启动回归；未进行跨屏、混合 DPI 或全部后端的人工视觉验收。
- 默认 VioletUI 0.14.0 单产品源码 ZIP 的 376 项文件摘要全部核对；解压到工作区之外，Release 构建并运行 Sample / Recipes。另将产品使用 Skill 复制到独立目录，302 个本地链接可解析，关闭产品示例的模板工程依赖该源码包构建并运行 Usage。验证使用包内固定依赖，无下载与工作区源码回退。外置模板暴露的 MSVC 本地编码编译问题通过生成模板显式启用 UTF-8 修复。
- `UpdateUsageSkills.py --check`：146 个生成文件无过期；`UsageSkillsTests.py`：10/10；`ArchitectureTests.py`：3/3；`VerifyDocs.py`：218 个 Markdown、1200 个本地链接无失败；`git diff --check` 通过。
- 已有的 `--customer` 裁剪导出仍被内容允许清单阻止：`skills/violet-ui/SKILL.md` 引用的 `references/schemes.en.md` 未被携带。此模式未记为通过；本次没有扩大交付工具的内容范围，以上包验证针对默认独立源码包。

后续间距调整：品牌行到导航的默认留白由 10 LU 增至主题 `spacing.xl`（默认 24 LU），菜单项间距不变。Debug / Release 各重新构建并通过 MenuShell、DemoLayout 两项回归；MenuShell 检查缩放后的品牌间距及显式 navigationTop 覆盖。另重新构建 DX11 演示，核对并保存展开、折叠两种状态的新间距截图。上述全量检查与源码包验证属于此次间距调整前的基线，源码包未重新生成。

## Win32 叠加层与 Skill 方案重构（2026-12-22）

Windows x64 / Visual Studio 2022，独立构建目录 `build/overlay-verify`（`MELDRA_UI_BUILD_DEMOS=OFF`、`MELDRA_UI_BUILD_SAMPLES=OFF`、`MELDRA_UI_DEMO_VULKAN=OFF`、`BUILD_TESTING=ON`）：

- D3D11 与 D3D12 两个 Overlay 后端各自构建核心测试与 VioletUI E2E：`MeldraUI.Hosting.Win32Overlay.Tests`、`...VioletE2E`、`MeldraUI.Hosting.Win32Overlay.D3D12.Tests`、`...D3D12.VioletE2E`，Debug / Release 均通过。核心测试覆盖非法尺寸拒绝、零接触/非穿透窗口样式、帧索引、四帧与两帧提交、`RequestClose`、关闭后 `Pump`、`SetCaptureExclusion(true/false)` 与 `excludeFromCapture` 的实际显示亲和性、内置目标客户区跟随与移动/缩放、目标隐藏时叠加层隐藏和恢复、外部状态 provider 覆盖、`nullopt` 回退内置策略、provider 隐藏状态与清除回退（含外部/外壳重新显示后下一帧再次隐藏 provider 指定的隐藏窗口），以及 `SetInteractiveRegions` 的菜单内命中/菜单外透传/清空恢复整窗命中；`CaptureExclusion()` 读回与 `Win32OverlayCaptureGroup` 对双层原子执行 `Apply(true/false)` 及 `Effective()` 一致；目标绑定且 `topMost=false` 时断言 `GW_OWNER` 为目标、扩展样式不含 `WS_EX_TOPMOST`。鼠标驱动的目标绑定叠加层设 `activateOnClick=false` 时另断言含 `WS_EX_NOACTIVATE` 且 `WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE`；宿主只设置自己的叠加窗口样式/owner，从不修改目标窗口的样式、owner、启用状态或消息。实测点击菜单后 `GetForegroundWindow` 仍为目标，目标最小化/关闭按钮保持活动外观。
- VioletUI E2E 在真实叠加层 HWND 与 DirectComposition 交换链中运行 `violet_ui::Context`、`MenuState` 与 `DrawMenu`（Text、Switch、Button、状态文本和关闭按钮），D3D11 / D3D12 各六帧完成；Debug 保持显示时做桌面捕获，确认实际产品菜单位于透明叠加层内。核心冒烟另以 Canvas 矩形核对透明区域像素不变、绘制区域半透明混合。这是桌面捕获的快速验证，不是跨 GPU 或多屏组合的人工视觉验收。
- 独立演示构建 `build/overlay-demo-verify` 在 Release 构建 `Target`、D3D11/D3D12 `DirectDemo`、`InjectedDemo`（DLL）与 `Injector`。`BuildDemoPackage.ps1 -IncludeHardwareTests` 用 `/MT` 完整构建、打包、解压并验证 10 个 Release EXE + 1 个叠加层 DLL：四个 WARP 演示、解压后的叠加层 D3D11 直启、D3D12 直启、DLL 注入与停止全部通过。演示会查找 `VioletUI.Overlay.Target.exe` 并自动使用内置目标客户区跟随；目标提供 Win32 `Target Button A/B`、`Reset clicks` 与点击计数，点击透明 HUD/菜单外区域后 `GetWindowText` 读回 `A=1, total=1`。非交互 HUD 与交互菜单各使用独立 `meldra::Runtime`，避免两个平台输入绑定交替清除焦点/指针；HUD 为 `clickThrough=true` 层，用 Canvas 绘制雷达圆、十字线、文本与逐帧运动骨骼；菜单层只用窗口区域保留菜单矩形，`WindowFromPoint` 确认按钮/HUD 命中目标、菜单内命中叠加层。菜单拖动实测使窗口区域从 `(241,115)-(1221,771)` 移到 `(271,161)-(1251,817)`，恢复点击与拖动输入。运行时菜单 `exclude-capture` 开关实测从两层亲和性 `0/0` 同时切换为 `0x11/0x11`，随后 `Graphics.CopyFromScreen` 仅捕获到目标窗口，HUD 线条与菜单全部消失；`CaptureExclusion()` 与 `Win32OverlayCaptureGroup` 双层原子切换/回滚由核心测试覆盖。`GetAsyncKeyState(VK_INSERT)` 边沿切换 `menuVisible`，验证第一次按下菜单窗口隐藏而 HUD 仍可见、第二次恢复；按键可由 `toggleVirtualKey`/`--toggle-key` 自定义。拖动目标标题栏逐次采样 20 帧，两个叠加层可见且与目标客户区偏移始终为 `(0,0)`；顶层移动使用 `SWP_NOZORDER`，目标保持普通窗口以避免 z-order 争抢闪烁。`Graphics.CopyFromScreen` 验证默认直启和 DLL 注入截图只保留目标、不出现叠加层；`--show-in-capture` 截图显示 VioletUI 菜单、HUD 和目标按钮；DLL 叠加层窗口可见且亲和性为 `0x11`。图库新增的可见/排除两张真实捕获已通过 20 张 PNG 校验。该验证使用 GDI 屏幕捕获，不代表硬件采集卡或忽略亲和性的录制工具。
- 独立演示构建 `build/overlay-demo-verify` 在 Release 构建 `Target`、D3D11/D3D12 `DirectDemo`、`InjectedDemo`（DLL）与 `Injector`。`BuildDemoPackage.ps1 -IncludeHardwareTests` 用 `/MT` 完整构建、打包、解压并验证 10 个 Release EXE + 1 个叠加层 DLL：四个 WARP 演示、解压后的叠加层 D3D11 直启、D3D12 直启、DLL 注入与停止全部通过。演示会查找 `VioletUI.Overlay.Target.exe` 并自动使用内置目标客户区跟随；目标提供 Win32 `Target Button A/B`、`Reset clicks` 与点击计数，点击透明 HUD/菜单外区域后 `GetWindowText` 读回 `A=1, total=1`。非交互 HUD 与交互菜单各使用独立 `meldra::Runtime`，避免两个平台输入绑定交替清除焦点/指针；HUD 为 `clickThrough=true` 层，用 Canvas 绘制雷达圆、十字线、文本与逐帧运动骨骼；菜单层只用窗口区域保留菜单矩形，`WindowFromPoint` 确认按钮/HUD 命中目标、菜单内命中叠加层。菜单拖动实测使窗口区域从 `(241,115)-(1221,771)` 移到 `(271,161)-(1251,817)`，恢复点击与拖动输入。`GetAsyncKeyState(VK_INSERT)` 边沿切换 `menuVisible`，验证第一次按下菜单窗口隐藏而 HUD 仍可见、第二次恢复；按键可由 `toggleVirtualKey`/`--toggle-key` 自定义。目标绑定演示设置 `topMost=false`：实测菜单与 HUD 的 `GW_OWNER` 都是目标窗口，扩展样式不含 `WS_EX_TOPMOST`；其他普通窗口盖住目标区域时，菜单/HUD 在遮挡区域内一起不可见，只在未遮挡的目标客户区显示，证明不会绘制到遮挡窗口上方。拖动目标标题栏逐次采样 20 帧，两个叠加层可见且与目标客户区偏移始终为 `(0,0)`；几何移动使用 `SWP_NOZORDER`，目标保持普通窗口以避免 z-order 争抢闪烁。`Graphics.CopyFromScreen` 验证默认直启和 DLL 注入截图只保留目标、不出现叠加层；`--show-in-capture` 截图显示 VioletUI 菜单、HUD 和目标按钮；DLL 叠加层窗口可见且亲和性为 `0x11`。图库新增的可见/排除两张真实捕获已通过 20 张 PNG 校验。该验证使用 GDI 屏幕捕获，不代表硬件采集卡或忽略亲和性的录制工具。
- Skill 重构后 `UpdateUsageSkills.py --check` 检查 146 个生成文件无过期，`UsageSkillsTests.py` 10/10；`VerifyDocs.py` 检查 218 个第一方 Markdown、1198 个本地链接无失败；`ArchitectureTests.py` 3/3、`ExportProductTests.py` 30/30、`DemoPackageTests.py` 11/11、`UpdateReadmeGallery.py --check` 4 份图库文档与 20 张 PNG 无过期。VioletUI 0.14.0 与 SlateUI 0.4.0 的 `source-overlay` Skill 模板对导出包构建成功；VioletUI `static-sdk` 模板对 `tools/binary-package/Build.ps1` 生成的已安装 SDK 构建并运行，输出 `472 vertices`。
- `--with-integrations` 导出的 VioletUI 0.14.0 源码包包含重构后的 Skill、叠加层模块与公共目标、不含内部测试；包外验证工程只通过包内公开的 `VioletUI::VioletUI` 与 `MeldraUI::Hosting::Win32Overlay` 构建并运行 Release 业务示例，6 帧退出码 0。云 CI 默认无 GPU 时按 `BuildRelease.ps1` 排除 `Hosting.Win32Overlay*` 硬件测试，传入 `-IncludeHardwareTests` 才运行；本地 Debug / Release 均已运行。

## 滚动容器回归（2026-12-17）

Windows x64 / Visual Studio 2022，独立构建目录 `build/scroll-area-review`：

- Debug / Release 库、工具与演示布局回归各 39/39；另行串行运行的图形测试各 8/8，合计各 47/47。图形范围包含 DX9、DX11、DX12、Vulkan、DX11/DX12 WARP、Canvas 与 SlateUI。
- 真实指针、点击、拖动和滚轮回归覆盖首帧安全正文尺寸、嵌套控件右边缘点击、正文/轨道滚轮、嵌套边界接续、双轴拐角、显隐/溢出变化、缩放/调整尺寸和极小分配。低层 ScrollArea 的覆盖式行为继续保留并通过既有回归。
- 仅依赖公开产品目标的客户程序验证 96/144/192 DPI 下满宽 Slider 数值区与 Input 不进入轨道区域，Runtime 输入队列可直接驱动正文与轨道滚轮，无须业务容器事件。
- 表格固定列、固定头尾、菜单导航、Tabs 以及演示页面布局通过回归。API/Skill 生成一致性、双语文档链接与图库生成检查通过。
- VioletUI 客户源码 ZIP 的 346 项文件摘要与 MIT 许可校验通过；解压到独立目录后，不依赖工作区构建并运行 Debug / Release 的 Sample 与 Recipes。

上述结果为自动输入、几何和渲染检查，不代表外部客户端或跨显示器的人工视觉验收。

## 已验证范围

2026-12-09，Windows x64 / Visual Studio 2022：

| 范围 | 结果 |
|---|---|
| Debug / Release 库与工具回归 | 各 42/42 |
| 另行运行的图形环境测试 | 各 7/7，合计各 49/49 |
| 安装 SDK 的独立消费者 | Debug / Release 各 2/2 |
| 两产品接入源码 ZIP | 解压后独立构建、运行两个配置的 Sample 与 Recipes |
| 演示包工具 | 11/11，包含中文路径及 CP1252 输出回归 |
| 解压后的 WARP 演示 | VioletUI DX11 / DX12 各 384 帧；Canvas / SlateUI 各 48 帧 |

Windows 自动构建同样通过 42 项回归、SDK 消费者、源码包消费者及四个解压后 WARP 演示。六个演示 EXE 均检查普通与延迟 DLL 导入，演示字体、许可证及文件摘要随包校验。DX9 / Vulkan 的设备运行来自本地环境，不属于云端 WARP 结果。

## 复现

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
cmake --build --preset release --parallel
ctest --preset release
python -B tools/ci/VerifyDocs.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/UpdateReadmeGallery.py --check
python -B tools/shaders/Generate.py --check
```

用 `ctest --test-dir build/vs2022 -C Debug -N` 查看当前配置的测试条目。CTest 条目、可执行文件用例与断言数量分别统计。缺少图形环境时使用[自动构建流程](GitHub-Actions.md)的默认选择；完整设备矩阵需额外提供支持的驱动。

包验证使用库外的新目录，逐文件核对清单，构建时只使用解压的源码或已安装 SDK。运行演示的命令与资源要求见[快速开始](Getting-Started.md)，包生成流程见[发布指南](Publishing.md)。

## 覆盖边界

- 自动化覆盖布局、分页、弹层、输入、生命周期、执行器、平台撤销、着色器契约和交付完整性。
- Win32 叠加层硬件测试依赖 Windows 桌面 GPU/合成会话；云 CI 默认排除，也不属于 WARP 矩阵。
- DX11 / DX12 WARP 验证软件设备路径；它不能证明所有硬件、驱动或系统版本兼容。
- 尚未完成全部控件、四后端与真实混合 DPI 多屏组合的人工视觉验收。
- Linux / macOS 平台宿主、第二套 UI 引擎与任意外部 ImGui 二进制的符号共存未验收。
- 消费方负责 GPU 同步、设备恢复和实际宿主关闭顺序；通用演示不能代替应用联测。
