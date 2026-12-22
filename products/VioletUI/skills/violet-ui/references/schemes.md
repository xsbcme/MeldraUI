# VioletUI 0.14.0 · 宿主接入方案

**中文** | [English](schemes.en.md)

[API index](api-index.md)

这里只列出本产品清单声明的方案。源码包与已安装静态 SDK 暴露的目标不同，不要推断未列出的目标存在。

| 方案 | 包形态 | 目标 | 参考 | 模板 |
|---|---|---|---|---|
| **纯 UI / 自行消费 RenderFrame**<br>`source-ui` | 默认源码包，不含图形接入 | `VioletUI::VioletUI` | — | [assets/](../assets/CMakeLists.txt) |
| **业务自建宿主（自己持有 HWND、设备与 Present）**<br>`source-own-host` | 源码包 --with-integrations | `VioletUI::VioletUI`<br>`MeldraUI.Platform.Win32`<br>`MeldraUI.Renderer.Dx9`<br>`MeldraUI.Renderer.Dx11`<br>`MeldraUI.Renderer.Dx12`<br>`MeldraUI.Renderer.Vulkan` | [host-integration](host-integration.md) · [adapters](api-adapters.md) | — |
| **零接触叠加层静态库**<br>`source-overlay` | 源码包 --with-integrations | `VioletUI::VioletUI`<br>`MeldraUI::Hosting::Win32Overlay`<br>`MeldraUI::Hosting::Win32Overlay.D3D12` | [host-overlay](host-overlay.md) · [adapters](api-adapters.md) | [assets/source-overlay/](../assets/source-overlay/CMakeLists.txt) |
| **工作线程与执行器**<br>`source-execution` | 源码包 --with-integrations | `MeldraUI.Execution`<br>`MeldraUI.Execution.SerialWorker` | [host-execution](host-execution.md) · [adapters](api-adapters.md) | — |
| **已安装 Windows 静态 SDK**<br>`static-sdk-dx11` | VioletUI Windows x64 / MSVC 静态 SDK | `VioletUI::VioletUI`<br>`MeldraUI.Renderer.Dx11`<br>`MeldraUI.Execution`<br>`MeldraUI.Execution.SerialWorker` | [static-sdk](static-sdk.md) | [assets/static-sdk/](../assets/static-sdk/CMakeLists.txt) |

### 纯 UI / 自行消费 RenderFrame (`source-ui`)

只链接产品目标并自己提供 Runtime 所在的窗口、设备与绘制帧消费；不建立任何 Win32 或 GPU 依赖。

### 业务自建宿主（自己持有 HWND、设备与 Present） (`source-own-host`)

客户创建窗口、D3D/Vulkan 设备与交换链并负责 Present；按需链接 Win32 平台绑定和一个渲染提交器。

### 零接触叠加层静态库 (`source-overlay`)

链接可选叠加层宿主；默认目标使用 D3D11，.D3D12 目标使用 D3D12 设备、命令队列、Fence 与 DX12 提交器，公开 API 相同。当前静态 SDK 不包含这两个目标。

### 工作线程与执行器 (`source-execution`)

可选执行器、宿主队列、UiSession 与独立串行工作线程；只有产品清单声明该模块时才生成此方案。

### 已安装 Windows 静态 SDK (`static-sdk-dx11`)

通过 find_package 导入；只含 DX11、Execution 与可选 SerialWorker，不含 Win32 平台绑定、叠加层宿主、DX9/DX12/Vulkan 或另一产品。
