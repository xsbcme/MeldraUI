# SlateUI 0.4.0 · Hosting schemes

[中文](schemes.md) | **English**

[API index](api-index.en.md)

Only schemes declared by this product manifest are listed. Source packages and the installed static SDK expose different targets; never infer an unlisted target.

| Scheme | Package | Targets | References | Template |
|---|---|---|---|---|
| **Pure UI / consume RenderFrame**<br>`source-ui` | Default source package without graphics integrations | `SlateUI::SlateUI` | — | [assets/](../assets/CMakeLists.txt) |
| **Business-owned host (owns HWND, device and Present)**<br>`source-own-host` | Source package with --with-integrations | `SlateUI::SlateUI`<br>`MeldraUI.Platform.Win32`<br>`MeldraUI.Renderer.Dx9`<br>`MeldraUI.Renderer.Dx11`<br>`MeldraUI.Renderer.Dx12`<br>`MeldraUI.Renderer.Vulkan` | [host-integration](host-integration.en.md) · [adapters](api-adapters.en.md) | — |
| **Zero-touch overlay static library**<br>`source-overlay` | Source package with --with-integrations | `SlateUI::SlateUI`<br>`MeldraUI::Hosting::Win32Overlay`<br>`MeldraUI::Hosting::Win32Overlay.D3D12` | [host-overlay](host-overlay.en.md) · [adapters](api-adapters.en.md) | [assets/source-overlay/](../assets/source-overlay/CMakeLists.txt) |

### Pure UI / consume RenderFrame (`source-ui`)

Link only the product target and supply the window/device/RenderFrame consumer around Runtime; no Win32 or GPU dependency is added.

### Business-owned host (owns HWND, device and Present) (`source-own-host`)

The customer creates the window, D3D/Vulkan device and swap chain and owns Present; link the Win32 platform binding and one renderer as needed.

### Zero-touch overlay static library (`source-overlay`)

Link the optional overlay host; the default target uses D3D11 and the .D3D12 target uses a D3D12 device, command queue, fences and DX12 submitter with the same public API. The current static SDK includes neither target.
