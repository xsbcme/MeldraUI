---
name: slate-ui
description: Integrate SlateUI C++ menus using its Button, Input, Select, Card and Menu subset, neutral runtime and the chosen hosting scheme, including the optional zero-touch Win32 DirectComposition overlay static library. Use for SlateUI source-package consumers without assuming VioletUI components, a SlateUI static SDK or unshipped targets.
---

# SlateUI usage

Use this skill with the matching SlateUI source package. SlateUI is a small independent light-style architecture sample supplying Button, Input, Select, Card and Menu, without VioletUI feature parity. The snapshot version and input digests are in [references/source-manifest.json](references/source-manifest.json).

## Choose the hosting scheme first

Read [hosting schemes](references/schemes.en.md) ([中文](references/schemes.md)). It lists only the schemes declared for SlateUI: `source-ui`, `source-own-host` and `source-overlay`. SlateUI does not declare an execution module or a static SDK.

- **Pure UI / own frame consumer (`source-ui`)**: link `SlateUI::SlateUI`; start from [assets/Frame.cpp](assets/Frame.cpp) and [recipes](references/recipes.en.md). No Win32 or GPU dependency is added.
- **Business-owned window and device (`source-own-host`)**: read [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) and the [adapter index](references/api-adapters.en.md); link `MeldraUI.Platform.Win32` plus one renderer. The customer owns HWND, swap chain, synchronization and Present.
- **Zero-touch overlay (`source-overlay`)**: read [overlay host](references/host-overlay.en.md) ([中文](references/host-overlay.md)) and the [Win32Overlay API](references/api-adapter-host-win32-overlay.en.md); start from [assets/source-overlay](assets/source-overlay/main.cpp). Link `SlateUI::SlateUI` and `MeldraUI::Hosting::Win32Overlay` from a `--with-integrations` source package. No SlateUI static SDK or overlay binary package exists. Set `excludeFromCapture=true` for `WDA_EXCLUDEFROMCAPTURE` anti-screenshot/recording behavior, or toggle `SetCaptureExclusion`; read the guide's real capture boundaries.

Before integrating, upgrading, wiring a custom host or creating a preview, also read the migration and Win32 conversion sections in [host integration](references/host-integration.en.md). Verify actual package/link paths and source digests; updated skills do not update linked libraries.

## Find the actual API

Read [the API index](references/api-index.en.md) ([中文](references/api-index.md)), then only the needed groups:

- [basic](references/api-basic.en.md): ButtonOptions, writable Input buffers and optional-value Select.
- [containers](references/api-containers.en.md): Page, MenuState, DrawMenu and fixed-title Card.
- [foundation](references/api-foundation.en.md): Context, StyleScope and this product's Theme.
- [runtime](references/api-runtime.en.md): frame/input/resource ownership and neutral drawing.
- [mechanisms](references/api-mechanisms.en.md): shared geometry, layout and nonvisual containers.
- [adapter index](references/api-adapters.en.md): only modules used by SlateUI's declared schemes.

These references contain exact public headers and defaults. Compare their version with the source being used. If versions differ, inspect that source's headers instead of guessing compatibility.

## Use a supported composition

Read [recipes and parameter conventions](references/recipes.en.md) ([中文](references/recipes.md)).

- [assets/Frame.cpp](assets/Frame.cpp): minimal headless client.
- [assets/recipes/Menu.h](assets/recipes/Menu.h): persistent MenuState, light Theme and Card.
- [assets/recipes/Settings.h](assets/recipes/Settings.h): neutral Drawing.Text labels with Input, Select and Button.
- [assets/Recipes.cpp](assets/Recipes.cpp): exercises the composition without a window. Preserve the assets directory structure when copying.
- [assets/source-overlay/main.cpp](assets/source-overlay/main.cpp): Win32 DirectComposition overlay using the real SlateUI menu.

## Preserve these contracts

- Link `SlateUI::SlateUI`, use C++20 and `slate_ui/...` public headers. Do not import another product's implementation or expose Dear ImGui to application code.
- SlateUI has no Form, Text widget, ColorPicker, Popover, Dialog, Message, Pagination or Table. If one is requested, explain that it is absent rather than switching products or inventing a function.
- Page contains id/title. DrawMenu has no MenuOptions, footerText or overlay callback. Button uses ButtonOptions. Input returns bool changed without InputResult/options; Select has no SelectOptions.
- Runtime outlives Context. Persist Context/MenuState/business values and use one serial UI thread. BeginFrame/End are the application's frame boundary; the host forwards input, supplies system display metrics and owns rendering/Present.
- Scrolling is library-owned: use the available content width without extra scrollbar padding. Shared Scrollbar reserves separate rails (8 LU per enabled axis by default), and nested wheel input passes to a scrollable ancestor at the edge. Do not add per-container wheel handlers.
- DrawMenu establishes StyleScope. Standalone widgets need a StyleScope and container. All widget sizes use LU; pixel geometry and framebufferScale are separate. Replace a Theme copy outside active StyleScopes.
- Keep IDs stable and separate from labels. Input buffers are writable, fixed-capacity and zero-terminated. Select uses optional<int>; borrowed labels/spans/slots do not escape their calls.
- Pure layout measurement cannot draw or modify values. Actual controls and content slots execute once. Consume caller-owned save requests outside drawing.
- Overlay host `Draw` already owns BeginFrame/End: submit the frame once inside its callback. It defaults to topmost click-through; set `clickThrough=false` for an interactive overlay. The static SDK and `MeldraUI.Execution` targets do not belong to SlateUI.
- For wheel/focus/shutdown diagnosis, read the relevant section in [host integration](references/host-integration.en.md): dragging does not establish wheel delivery; the standard Win32 adapter needs `ProcessMessage()` as well as `Frame()`.

The headless examples do not open a window. Preserve the user's product, package form, backend and scope. This skill grants no permission to publish, push or perform unrelated external actions.
