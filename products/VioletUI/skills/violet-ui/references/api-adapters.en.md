# VioletUI 0.14.0 · Optional adapter API index

[中文](api-adapters.md) | **English**

[API index](api-index.en.md) · [Schemes](schemes.en.md)

Only adapters used by schemes declared in this product manifest are listed. Adapter snapshots do not mean the default source package or static SDK contains them.

| Adapter | Module | API snapshot | Used by |
|---|---|---|---|
| Execution and worker thread | `integration/execution` | [execution](api-adapter-execution.en.md) | Worker thread and execution |
| Zero-touch DirectComposition overlay | `integration/hosting/Win32Overlay` | [host-win32-overlay](api-adapter-host-win32-overlay.en.md) | Zero-touch overlay static library |
| Win32 platform input and services | `integration/platforms/Win32` | [platform-win32](api-adapter-platform-win32.en.md) | Business-owned host (owns HWND, device and Present) |
| DX9 renderer | `integration/renderers` | [renderer-dx9](api-adapter-renderer-dx9.en.md) | Business-owned host (owns HWND, device and Present) |
| DX11 renderer | `integration/renderers` | [renderer-dx11](api-adapter-renderer-dx11.en.md) | Business-owned host (owns HWND, device and Present) |
| DX12 renderer | `integration/renderers` | [renderer-dx12](api-adapter-renderer-dx12.en.md) | Business-owned host (owns HWND, device and Present) |
| Vulkan renderer | `integration/renderers` | [renderer-vulkan](api-adapter-renderer-vulkan.en.md) | Business-owned host (owns HWND, device and Present) |
