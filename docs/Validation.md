# 验证范围与复现

**中文** | [English](Validation.en.md)

本页记录工作区验证基线与复现方法。测试结果与源码版本、构建选项和运行环境相关；自动构建结果以对应提交的 Actions 记录为准。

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
