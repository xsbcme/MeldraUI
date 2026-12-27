<p align="center">
  <img src="docs/assets/brand/meldraui-banner.svg" alt="MeldraUI — 可组合的 C++ UI" width="100%">
</p>

<p align="center"><strong>中文</strong> · <a href="README.en.md">English</a></p>
<p align="center"><strong>独立的风格产品，可组合的组件，自由选择的渲染器。</strong></p>
<p align="center">
  <a href="#preview">运行预览</a> · <a href="#quick-start">快速开始</a> · <a href="#components">组件范围</a> · <a href="#architecture">架构</a> · <a href="docs/README.md">完整文档</a>
</p>

MeldraUI 是面向独立风格菜单的 C++20 组件工作区。每套产品拥有自己的控件实现、视觉与主题，复用无视觉布局、容器、运行和中立绘制帧。当前 Dear ImGui 引擎封装在内部，使用者通过项目自己的 C++ API 绘制界面。库独立于业务工程；消费方持有业务状态，并通过可选接口提供线程、窗口和图形环境。

| VioletUI | SlateUI |
|---|---|
| 深色紫调组件库，提供 **16 页可交互演示**。[查看完整产品 →](products/VioletUI/README.md) | 独立浅色实现，用少量组件验证产品隔离。[查看架构样例 →](products/SlateUI/README.md) |

> **许可**：项目自有代码采用 [MIT](LICENSE)；依赖和字体保留各自许可。详见[第三方说明](THIRD_PARTY_NOTICES.md)。

<!-- gallery:start -->
<a name="preview"></a>

## 运行预览

以下均为 Windows x64 / DX11 / Release 的真实运行截图，点击可查看原图。截图展示演示程序，不代表四后端已完成逐像素一致性验收。

<a href="docs/assets/screenshots/violet-style.png"><img src="docs/assets/screenshots/violet-style.png" alt="样式标准" width="100%"></a>

<table>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-containers.png"><img src="docs/assets/screenshots/violet-containers.png" alt="内容容器" width="100%"></a>
      <br><strong>内容容器</strong><br><sub>尺寸检测、安全滚动区域与固定头尾</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-colors.png"><img src="docs/assets/screenshots/violet-colors.png" alt="颜色面板" width="100%"></a>
      <br><strong>颜色面板</strong><br><sub>HSV 选色、透明度与通道输入</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-pagination.png"><img src="docs/assets/screenshots/violet-pagination.png" alt="分页" width="100%"></a>
      <br><strong>分页</strong><br><sub>条数、跳页与窄宽自动简约</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-popover-color.png"><img src="docs/assets/screenshots/violet-popover-color.png" alt="气泡中的颜色选择器" width="100%"></a>
      <br><strong>气泡中的颜色选择器</strong><br><sub>Popover 与 ColorPicker 组合的展开状态</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-dialog.png"><img src="docs/assets/screenshots/violet-dialog.png" alt="可拖动居中弹窗" width="100%"></a>
      <br><strong>可拖动居中弹窗</strong><br><sub>固定头尾、滚动正文与操作区</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/overlay-capture-visible.png"><img src="docs/assets/screenshots/overlay-capture-visible.png" alt="DirectComposition 叠加层 + Canvas HUD" width="100%"></a>
      <br><strong>DirectComposition 叠加层 + Canvas HUD</strong><br><sub>VioletUI 菜单、Canvas 雷达/文字/动态骨骼与目标按钮同屏；INSERT 控制菜单，HUD 与菜单外区域点击透传</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/overlay-capture-excluded.png"><img src="docs/assets/screenshots/overlay-capture-excluded.png" alt="反截图 / 反录屏" width="100%"></a>
      <br><strong>反截图 / 反录屏</strong><br><sub>开启 WDA_EXCLUDEFROMCAPTURE 后捕获只保留带交互按钮的目标窗口，菜单与 HUD 均被排除</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/slate-components.png"><img src="docs/assets/screenshots/slate-components.png" alt="SlateUI · 独立浅色样例" width="100%"></a>
      <br><strong>SlateUI · 独立浅色样例</strong><br><sub>少量独立组件的架构验证，非完整第二组件库</sub>
    </td>
  </tr>
</table>

[浏览 VioletUI 全部 15 页、SlateUI 样例与 Win32 叠加层演示 →](docs/Screenshots.md)

<!-- gallery:end -->

## 当前状态

| 项目 | 当前范围 |
|---|---|
| VioletUI `0.15.0` | 完整的当前组件实现；16 页组件、布局与组合演示 |
| SlateUI `0.4.0` | Button、Input、Select、Card、Menu 的独立风格架构验证 |
| 工作区 `0.8.0`（待发布） | 多产品构建、公共机制、可选接入、D3D11/D3D12 透明叠加层和单产品源码导出 |
| UI 引擎 | 已实现 Dear ImGui `1.92.5-docking`；未实现第二套 UI 引擎 |
| 演示后端 | Windows x64：Direct3D 9 / 11 / 12、Vulkan |
| 客户接口 | C++20，`Runtime` / `FrameScope` / 产品组件 / `RenderFrame` |

当前验证环境为 Windows x64 + Visual Studio 2022。纯 UI 目标不强制链接 Windows 或图形系统，但不据此宣称已完成 Linux/macOS 平台接入或实机验收。

## 能做什么

- **独立产品**：不同视觉风格分别实现，可按产品导出源码及必要依赖，不依赖其他产品。
- **组件组合**：基础控件、Card、Form/FormItem、导航、分页、Popover、Dialog 和消息保持清晰职责。
- **弹性布局与盒模型**：Row/Column/Box、伸展与收缩、换行、对齐、嵌套、margin/border/padding/gap/Spacer。
- **自动显示适配**：96 DPI 逻辑单位，使用系统窗口 DPI；分辨率改变可用空间，空间不足时重排或滚动。
- **菜单交互**：整个菜单移动，移动/调整大小独立开关；弹窗在菜单内居中并受其边界约束。
- **统一样式配置**：产品内基础色板、语义颜色、间距、字号、圆角、边框、动效和组件覆盖。
- **滚动容器**：默认 4 LU，内部固定预留 8 LU 轨道区域，正文自动避让，悬停显示、拖动保持，产品提供颜色。
- **渲染解耦**：相同产品源码生成中立绘制帧，交给可选提交器或应用自己的渲染实现。
- **自定义绘制**：Canvas 支持图元、文字、图片及自定义三角网格，可嵌入容器或绘制客户区背景；布局占位与交互机制各自组合，见 [UiCore 用法](shared/UiCore/README.md)。
- **Win32 透明叠加层**：可选静态库 `MeldraUI::Hosting::Win32Overlay`，同一公开 API 可链接 D3D11 默认后端或 `.D3D12` 后端；无策略呈现表面 + 内置目标几何/可见性策略 + 外部 `SetStateProvider` 优先覆盖。绑定目标且 `topMost=false` 时以目标为 owner（高于目标但随目标被普通窗口覆盖），支持点击区域透传、独立零接触 Canvas HUD、内置/自定义菜单开关、`WDA_EXCLUDEFROMCAPTURE` 反截图/反录屏（运行时可从功能菜单切换，`CaptureExclusion` 读回实际状态，`Win32OverlayCaptureGroup` 协调 HUD/菜单多层并失败回滚），以及独立 EXE、D3D12 直启与注入 DLL 演示。
- **按产品 Skill 接入**：VioletUI / SlateUI 各自提供可独立复制的 Skill，先按交付包与宿主方案选择矩阵，再加载对应 API 与可编译模板。

这是一套即时模式 C++ UI，不实现浏览器 DOM、CSS 解析、Vue 响应式模型或应用业务框架。更换图形提交器与更换 UI 引擎是两个独立工程任务。

<a name="quick-start"></a>

## 快速运行

只想体验界面：在 Releases 下载对应已发布版本的 `MeldraUI-<version>-demos-windows-x64.zip`，完整解压后双击 `Start.cmd`。包内包含完整组件演示、Canvas、SlateUI，以及透明叠加层的直启 EXE、D3D12 直启、注入 DLL 与注入器，共十个 Release EXE 和一个 DLL，附字体和许可证，无需安装开发工具或 VC++ 运行库。默认 DX11；`Start-WARP.cmd` 使用软件渲染；`Start-Overlay-Direct.cmd`、`Start-Overlay-D3D12.cmd`、`Start-Overlay-Injected.cmd` 直接体验透明叠加层。Vulkan 演示需要系统驱动，叠加层需要桌面 GPU 与 DWM。详情见[自动发布说明](docs/GitHub-Actions.md)。

从源码构建：

需要 Visual Studio 2022 的“使用 C++ 的桌面开发”工具和 CMake 3.24+。第三方源码、Vulkan 头文件及演示字体已放在仓库内，正常构建不下载依赖。Python 3 用于源码导出和 Python 检查；普通产品构建无需 Python。

在仓库根目录运行：

```powershell
.\Build.cmd
.\RunDemo.cmd Dx11
```

选择其他后端或同时对比：

```powershell
.\RunDemo.cmd Dx9
.\RunDemo.cmd Dx12
.\RunDemo.cmd Vulkan
.\RunAllDemos.cmd
```

默认构建/运行 Debug。Release 使用 `Build.cmd Release` 与 `RunDemo.cmd Dx11 Release`。Vulkan 演示需要可用的 Vulkan 驱动，无需额外安装 Vulkan SDK。

也可以直接使用 CMake：

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
```

默认打开“设计 · 样式标准”，页面参数从 0 开始：

```powershell
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=2
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=7
```

完整 16 页入口见[组件演示目录](docs/Component-Demos.md)，依赖、构建选项、WARP 与故障排查见[快速开始](docs/Getting-Started.md)。

## 只使用产品库

关闭演示和内部测试，按需开启无图形设备客户示例：

```powershell
cmake -S . -B build/ui-only -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/ui-only --config Release
.\build\ui-only\bin\Release\VioletUI.Sample.exe
```

该示例生成绘制数据，不打开图形窗口。实际显示需要宿主提交 `RenderFrame` 并执行 Present。

从源码包接入应用：

```cmake
add_subdirectory(path/to/VioletUI-source violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

使用整个工作区时，先关闭 `MELDRA_UI_BUILD_DEMOS` 和 `BUILD_TESTING`；只需要一个产品时优先使用单产品包或产品独立 CMake 入口。若源文件含中文等 UTF-8 字符，MSVC 客户目标也应配置 `/utf-8`。

业务状态属于应用；Runtime 管理 UI 会话、输入、资源与帧，应用拥有窗口、设备、交换链、GPU 同步和 Present。具体代码见 [VioletUI 接入指南](products/VioletUI/docs/Integration.md)及[公开 API 示例](products/VioletUI/samples/Frame.cpp)。

<a name="components"></a>

## 组件范围

| 分类 | VioletUI 组件 |
|---|---|
| 操作与输入 | Button、IconButton、CloseButton、Switch、Input、Textarea、InputNumber、Slider |
| 数据选择 | Checkbox/CheckboxGroup、Radio/RadioGroup、Segmented、Select、ColorPicker |
| 只读展示 | Text、Icon、Avatar、Tag、Badge、Divider、Progress |
| 组织与导航 | Card、Form/FormItem、Tabs/TabPane、Collapse/CollapseItem、NavigationMenu/NavigationGroup、Dropdown |
| 反馈与浮层 | Tooltip、Popover、Spinner、Loading、Empty、Alert、Message、Dialog、DialogActions、ConfirmDialog |
| 分页 | Pagination、纯测量、页码与范围计算、窄宽自动简约 |
| 无视觉公共机制 | 布局、Window/Child 容器、AutoResizer、ScrollArea、浮层与模态容器 |

组件名称与边界见[组件规范](docs/Component-Standards.md)。SlateUI 仅实现前述子集，不能视为与 VioletUI 功能对等。

<a name="architecture"></a>

## 目录与依赖

```mermaid
flowchart TB
    V["VioletUI · independent product"] --> R["Shared runtime + neutral drawing frames"]
    S["SlateUI · independent product"] --> R
    R --> L["Layout + box model"]
    R --> E["Private UI engine · current: ImGui"]
    R --> F["RenderFrame"]
    F --> D["DX9 / DX11 / DX12 / Vulkan / application renderer"]
    F -. 可选叠加层 .-> O["Win32Overlay 门面"]
    O --> B11["D3D11 后端 + Renderer.Dx11"]
    O --> B12["D3D12 后端 + Renderer.Dx12"]
    B11 -. DirectComposition .-> T["目标窗口或其上方的 owned 透明层"]
    B12 -. DirectComposition .-> T
```

```text
products/            各产品的公开 API、独立实现、资源、示例和文档
shared/Layout/       无视觉纯布局与盒模型
shared/UiCore/       中立类型、显示、输入和绘制数据
shared/UiRuntime/    运行入口及无视觉容器/浮层机制契约
engines/ImGui/       当前 UI 引擎的私有实现
integration/platforms/Win32/   可选系统输入、DPI、剪贴板、IME 和光标
integration/execution/         可选执行协议、宿主队列和独立执行线程
integration/renderers/         可选 DX9/DX11/DX12/Vulkan 提交器
integration/hosting/Win32Overlay/
  include/meldra/hosting/      公开门面 Win32Overlay、SurfaceState、provider 与目标/输入选项（无 D3D 头）
  src/Win32Overlay.cpp         窗口、默认目标跟随/可见性策略、外部 provider 覆盖、输入区域与拖拽
  src/OverlayGraphicsBackend.h 私有后端契约，隔离设备/交换链/提交细节
  src/backends/D3D11/          默认目标：D3D11 设备/上下文 + composition + Renderer.Dx11
  src/backends/D3D12/          互斥目标：D3D12 设备/队列/描述符/Fence + composition + Renderer.Dx12
  tests/                       核心冒烟与 VioletUI E2E（D3D11、D3D12 各一套）
support/demo/                  内部演示窗口、设备、交换链和帧循环
support/demo/overlay-demo/     透明叠加层直启/D3D12/注入 DLL 演示与交互式目标窗口
third_party/         锁定的依赖源码及许可文件
cmake/ tools/        构建、版本生成、源码导出与检查
```

`include/meldra/...` 是稳定的公共库引用前缀，不表示公开 Dear ImGui API。产品使用各自的 `violet_ui/...` 或 `slate_ui/...` 前缀；实现头通过私有目标隔离。详细关系见[架构](docs/Architecture.md)。

依赖边界：

- `VioletUI` / `SlateUI` 互不依赖；产品 PUBLIC 只传播 `UiRuntime → UiCore → Layout`，不依赖任何演示宿主或叠加层。
- `MeldraUI::Hosting::Win32Overlay` PUBLIC 只借用 `MeldraUI.UiRuntime`；`MeldraUI.Platform.Win32`、D3D/DXGI/DComp/DWM 及对应提交器都是私有依赖。
- D3D11 与 D3D12 是两个互斥的编译目标：`MeldraUI::Hosting::Win32Overlay`（默认 D3D11）与 `MeldraUI::Hosting::Win32Overlay.D3D12`。公开 API 相同，各自只链接自己的 `Renderer.Dx11` / `Renderer.Dx12`，不同时携带两套设备实现。
- 叠加层宿主只依赖 UiRuntime/平台/提交器，不依赖产品 UI。菜单内容由业务以 `RenderFrame` 提交，HUD 可用独立 `clickThrough=true` 叠加层绘制 Canvas；每个拥有平台输入绑定的叠加层使用自己的 `Runtime`。
- 静态 SDK 只包含 VioletUI、DX11、Execution 与可选 SerialWorker；叠加层、其他渲染器和 SlateUI 需从源码或 `--with-integrations` 包构建，独立演示宿主不进入 SDK 依赖。

## 单产品源码导出

```powershell
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.15.0-source
python -B tools/ExportProduct.py VioletUI --with-integrations --output dist/VioletUI-0.15.0-integrations
python -B tools/ExportProduct.py VioletUI --with-demos --output dist/VioletUI-0.15.0-demos
```

每个输出路径必须尚不存在。结果为独立源码目录、同名 ZIP 和目录内的 SHA-256 清单；不是预编译 SDK。默认仅带本产品、公共层、当前引擎和必要依赖；可选加入正式接入和演示，不复制另一套产品或内部测试。源码包保留项目与依赖的许可证。

## 文档与开发

- [AI 使用与模板](docs/AI-Usage.md)：各产品独立 Skill、完整参数索引和可编译组合。
- [宿主接口重构与迁移](docs/Host-Integration-Migration.md)：目录/目标调整、执行器、平台撤销、渲染器注入和源码/静态包接入。
- [VioletUI API](products/VioletUI/docs/api/index.md) · [SlateUI API](products/SlateUI/docs/api/index.md)。

- [文档索引](docs/README.md)：按使用者、组件开发者和维护者组织阅读路线。
- [快速开始](docs/Getting-Started.md) · [架构](docs/Architecture.md) · [布局盒模型](docs/Box-Model.md) · [容器](docs/Containers.md)。
- [VioletUI](products/VioletUI/README.md) · [SlateUI](products/SlateUI/README.md)。
- [开发规范](docs/Development-Standards.md) · [组件规范](docs/Component-Standards.md) · [样式规范](docs/Style-Standards.md)。
- [贡献指南](CONTRIBUTING.md) · [验证范围](docs/Validation.md) · [常见问题](docs/FAQ.md)。
- [发布指南](docs/Publishing.md) · [第三方说明](THIRD_PARTY_NOTICES.md)。
- [GitHub 自动构建与 Releases](docs/GitHub-Actions.md)：普通提交生成 Actions 产物，工作区版本标签通过验收后自动发布。

版本测试基线与复现方法见[验证说明](docs/Validation.md)，包含宿主重构、布局与四后端运行检查。自动检查不等于所有驱动、全部控件、真实混合 DPI 多屏的视觉验收；验证记录注明了实际范围。GitHub 工作流的实际运行结果以对应提交的 Actions 记录为准。

<!-- project-boundaries -->
项目职责和文档归属见[项目边界](docs/Project-Boundaries.md)。消费方接入不形成库对业务工程的依赖；各版本能力以对应提交的公开头、源码和验证记录为准。
