# 快速开始

**中文** | [English](Getting-Started.en.md) · [文档目录](README.md)

本文说明整个工作区的本地构建。产品嵌入应用请继续阅读 [VioletUI 接入](../products/VioletUI/docs/Integration.md)或 [SlateUI 接入](../products/SlateUI/docs/Integration.md)。

## 环境要求

| 依赖 | 用途 |
|---|---|
| C++20 编译器 | 当前验证为 Visual Studio 2022 / MSVC x64 |
| CMake 3.24+ | 配置、构建和 CTest；根预设使用 VS 2022 生成器 |
| Windows SDK | Windows 演示和可选图形接入；随 VS C++ 桌面工作负载安装 |
| Python 3，可选 | 源码导出及工具测试；无 Python 时 CMake 不注册 Python 检查 |
| 图形驱动 | 对应演示后端；DX11/DX12 可使用 WARP，Vulkan 需要可用 Vulkan 驱动 |

第三方源码和演示字体已经包含。普通构建不需要联网、包管理器或额外 Vulkan SDK。其他操作系统的纯 UI 构建可以作为移植起点，但当前没有随仓库提供并验收的 Linux/macOS 宿主。

## 项目命名与构建目录

| 层次 | 当前命名 |
|---|---|
| 工作区目录、根 CMake project | `MeldraUI` |
| 公共头文件前缀、C++ 命名空间 | `meldra/...`、`meldra` |
| 公共 CMake 目标 | `MeldraUI.Layout`、`MeldraUI.UiCore`、`MeldraUI.UiRuntime` |
| 构建配置项 | `MELDRA_UI_*`，例如 `MELDRA_UI_BUILD_DEMOS` |
| 产品 API | 保持 `violet_ui/...` / `violet_ui` 和 `slate_ui/...` / `slate_ui` |

例如公共入口为 `#include <meldra/runtime/Runtime.h>` 和 `meldra::Runtime`。更换工作区路径后需从新路径重新配置 CMake；不要复用绑定旧绝对路径的 CMakeCache 或生成工程。产品名称和第三方 Dear ImGui 引擎名称独立于工作区品牌。

## 构建全部演示

PowerShell 中进入仓库根目录：

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
```

Release：

```powershell
cmake --build --preset release --parallel
ctest --preset release
```

也可使用 `Build.cmd` / `Build.cmd Release`。生成的解决方案为 `build/vs2022/MeldraUI.sln`，默认启动目标为 `VioletUI.Demo.Dx11`。可执行文件位于 `build/vs2022/bin/Debug/` 或 `Release/`，字体由构建步骤复制到同目录 `assets/`。

## 运行和页面参数

```powershell
.\RunDemo.cmd Dx11 Debug
.\RunDemo.cmd Dx9 Release
.\RunDemo.cmd Dx12 Release
.\RunDemo.cmd Vulkan Release
.\RunAllDemos.cmd Release
```

脚本参数为“后端、配置”；省略时为 Dx11、Debug。要传额外参数请直接运行程序：

```powershell
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=0
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=2
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=7
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --warp
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx12.exe --warp
```

`--page=N` 对应[15 页目录](Component-Demos.md)。`--warp` 适用于 DX11/DX12。`--smoke-test` 按演示目录遍历页面、滚动和缩放宿主后退出，不是日常交互模式。`--frames=N` 可限制运行帧数。

SlateUI 的独立验证演示为 `build/vs2022/bin/Debug/SlateUI.Demo.Dx11.exe`，不提供完整的 VioletUI 组件目录。

## 常用配置

| CMake 选项 | 默认值 / 含义 |
|---|---|
| `MELDRA_UI_BUILD_DEMOS` | `ON`，构建工作区演示；纯产品可关闭 |
| `BUILD_TESTING` | 根 CTest 默认 `ON`；源码交付包关闭内部测试 |
| `MELDRA_UI_DEMO_VULKAN` | `ON`，是否构建 Vulkan 演示 |
| `MELDRA_UI_BUILD_SAMPLES` | `OFF`，开启公开 API 无设备客户示例 |
| `MELDRA_UI_UI_ENGINE` | `ImGui`，当前唯一实现；其他值明确报错 |
| `MELDRA_UI_RENDERER_VULKAN` | 可选正式接入模块中的 Vulkan 提交器开关，默认 `ON` |
| `MELDRA_UI_IMGUI_TARGET` | 高级源码目标复用入口；需匹配私有 ABI，不是任意二进制兼容接口 |

关闭 Vulkan 演示时，演示宿主也会关闭它使用的 Vulkan 正式提交模块。独立添加 `integration/renderers` 时使用后者自己的 `MELDRA_UI_RENDERER_VULKAN` 开关。

## UI-only 与公开 API 示例

```powershell
cmake -S . -B build/ui-only -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/ui-only --config Release
.\build\ui-only\bin\Release\VioletUI.Sample.exe
.\build\ui-only\bin\Release\SlateUI.Sample.exe
```

示例只生成并检查绘制帧，不弹出图形窗口。根工作区仍包含两个产品；若只构建一套，可使用 `cmake -S products/VioletUI -B build/violet-only`，或者使用[导出的独立源码包](Publishing.md)。单产品目录的输出位置依生成器和配置决定，不沿用根脚本的 `bin` 路径。

## 静态运行库构建

Windows 测试程序可使用 MSVC 静态运行库。与普通构建分开保存，避免混合 `/MD` 与 `/MT` 产物：

```powershell
cmake -S . -B build/release-static -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>' -DBUILD_TESTING=ON
cmake --build build/release-static --config Release --parallel
ctest --test-dir build/release-static -C Release --output-on-failure
```

`/MT` 只说明 C/C++ 运行库链接方式；图形系统、驱动和运行资源仍有各自依赖。发送演示时保留同目录 `assets/` 和随依赖携带的许可说明。不要仅发送一个 exe 后期待中文字体自动出现。

## 接下来阅读

- 使用产品：[接入](../products/VioletUI/docs/Integration.md)、[组件](../products/VioletUI/docs/Components.md)、[主题](../products/VioletUI/docs/Theme.md)。
- 开发组件：[架构](Architecture.md)、[组件标准](Component-Standards.md)、[样式标准](Style-Standards.md)。
- 排查问题：[FAQ](FAQ.md)、[验证范围](Validation.md)。
- 准备交付：[发布与源码导出](Publishing.md)。
