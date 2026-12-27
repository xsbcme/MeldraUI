---
name: violet-ui
description: Integrate and compose VioletUI C++ menus using public components, custom branding and navigation icons, collapsible sidebars, layout, theme and caller-owned state. Use for VioletUI source packages, the installed static SDK, forms, tables, dialogs and host/renderer integration, including the optional zero-touch Win32 DirectComposition overlay static library.
---

# VioletUI usage

Use with the matching source package or installed SDK; this skill contains references and recipes, not the library. Check [source digests](references/source-manifest.json) against actual CMake/link/deployment paths, then replace matching headers, libraries and resources together and relink.

## Choose the hosting scheme first

Read [hosting schemes](references/schemes.en.md) ([中文](references/schemes.md)). It lists only schemes declared for VioletUI and the targets each package form actually exposes.

- **Pure UI / own frame consumer (`source-ui`)**: link `VioletUI::VioletUI`; start from [assets/Frame.cpp](assets/Frame.cpp) and [recipes](references/recipes.en.md). No Win32 or GPU dependency is added.
- **Business-owned window and device (`source-own-host`)**: read [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) and the [adapter index](references/api-adapters.en.md); link `MeldraUI.Platform.Win32` plus one renderer. The customer owns HWND, swap chain, synchronization and Present.
- **Zero-touch overlay (`source-overlay`)**: read [overlay host](references/host-overlay.en.md) ([中文](references/host-overlay.md)) and the [Win32Overlay API](references/api-adapter-host-win32-overlay.en.md); start from [assets/source-overlay](assets/source-overlay/main.cpp). Link `MeldraUI::Hosting::Win32Overlay`. This requires a `--with-integrations` source package; the installed static SDK does not contain this target. Set `excludeFromCapture=true` for `WDA_EXCLUDEFROMCAPTURE` anti-screenshot/recording behavior, or toggle `SetCaptureExclusion`; read the guide's real capture boundaries.
- **Worker thread (`source-execution`)**: read [execution](references/host-execution.en.md) ([中文](references/host-execution.md)) and the [adapter index](references/api-adapters.en.md). The SerialWorker is optional and the product target does not require it.
- **Installed static SDK (`static-sdk-dx11`)**: read [static SDK](references/static-sdk.en.md) ([中文](references/static-sdk.md)) and start from [assets/static-sdk](assets/static-sdk/main.cpp). It contains VioletUI, DX11, Execution and optional SerialWorker only: no Win32 platform binding, overlay host, DX9/DX12/Vulkan or SlateUI.

## Read only what applies

- **Component work:** find its row in [component checklists](references/component-checklists.en.md) ([中文](references/component-checklists.md)), then follow its API link. Every public product header has a row; exact overloads and defaults come from the linked declarations or installed headers.
- **Branding/sidebar changes:** read [Menu contracts](references/api-containers.en.md) ([中文](references/api-containers.md)) and [navigation icons](references/api-navigation.en.md) ([中文](references/api-navigation.md)); start from [assets/recipes/Menu.h](assets/recipes/Menu.h). Keep the application's expanded width and manual collapse preference separate from temporary responsive collapse; use the documented brand gap and toggle visibility rules.
- **Card sizing/grids:** read [Card dimensions and slots](references/api-containers.en.md) and [shared Grid](references/api-mechanisms.en.md); use [assets/recipes/CardLayouts.h](assets/recipes/CardLayouts.h). Auto/Fixed/Fill are size parameters on Card. Auto height needs pure content measures; do not replay drawing slots. Grid/masonry is a component-independent layout strategy.
- **Layout/scrolling:** [mechanisms](references/api-mechanisms.en.md); **frame/input/resources:** [runtime](references/api-runtime.en.md); **all product headers:** [API index](references/api-index.en.md).
- **Starting code:** [recipes](references/recipes.en.md) ([中文](references/recipes.md)); copy [assets/Frame.cpp](assets/Frame.cpp) or [assets/Recipes.cpp](assets/Recipes.cpp) with their directory structure. Headless samples do not establish real-window behavior.

## Shared contracts

- Link `VioletUI::VioletUI`, C++20 and public headers; keep private/ImGui APIs out of consumers. Runtime outlives Context; persist business/Menu state, serialize UI work, end FrameScope once.
- Real host: forward input → BeginFrame → draw → End → submit RenderFrame → Present. DrawMenu owns StyleScope; independent widgets need StyleScope and a container. Process business requests outside drawing.
- Use system display metrics and LU sizes; convert DPI once. IDs are stable and label-independent. Borrowed spans/views/slots remain within their synchronous call. Measurement is pure; content/interaction is submitted once.
- The library routes scrolling and reserves Scrollbar rails. Use allocated content size without extra padding; pick a bounded scroll owner for filling children. Low-level ScrollArea overlay use needs explicit content avoidance.
- Overlay host `Draw` already owns BeginFrame/End: submit the frame once inside its callback, never begin a nested Runtime frame. The default is topmost with click-through; set `clickThrough=false` for an interactive overlay. `RequestClose` may be called from another thread.
- For wheel/focus/shutdown diagnosis, read the relevant section in [host integration](references/host-integration.en.md): dragging does not establish wheel delivery; the standard Win32 adapter needs `ProcessMessage()` as well as `Frame()`.

## Maintain the checklists

After verifying a new pitfall, edit that component's bilingual `componentChecks` entry in `docs/usage.json` and regenerate references. Keep each check to symptom/constraint → action; merge duplicates, preserve exact API contracts, avoid speculative warnings. New public product headers require a checklist row. Keep this entrypoint short; update detailed API/host references at their source.

Preserve the user's product, package form, backend and scope. This skill grants no permission to publish, push or send messages.
