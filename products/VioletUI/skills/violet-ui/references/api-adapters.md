# VioletUI 0.14.0 · 可选适配器 API 索引

**中文** | [English](api-adapters.en.md)

[API index](api-index.md) · [Schemes](schemes.md)

这里只列出本产品清单声明的方案实际使用的适配器。出现快照不代表默认源码包或静态 SDK 包含它。

| 适配器 | 模块 | API 快照 | 用于方案 |
|---|---|---|---|
| 执行器与工作线程 | `integration/execution` | [execution](api-adapter-execution.md) | 工作线程与执行器 |
| 零接触 DirectComposition 叠加层 | `integration/hosting/Win32Overlay` | [host-win32-overlay](api-adapter-host-win32-overlay.md) | 零接触叠加层静态库 |
| Win32 平台输入与服务 | `integration/platforms/Win32` | [platform-win32](api-adapter-platform-win32.md) | 业务自建宿主（自己持有 HWND、设备与 Present） |
| DX9 提交器 | `integration/renderers` | [renderer-dx9](api-adapter-renderer-dx9.md) | 业务自建宿主（自己持有 HWND、设备与 Present） |
| DX11 提交器 | `integration/renderers` | [renderer-dx11](api-adapter-renderer-dx11.md) | 业务自建宿主（自己持有 HWND、设备与 Present） |
| DX12 提交器 | `integration/renderers` | [renderer-dx12](api-adapter-renderer-dx12.md) | 业务自建宿主（自己持有 HWND、设备与 Present） |
| Vulkan 提交器 | `integration/renderers` | [renderer-vulkan](api-adapter-renderer-vulkan.md) | 业务自建宿主（自己持有 HWND、设备与 Present） |
