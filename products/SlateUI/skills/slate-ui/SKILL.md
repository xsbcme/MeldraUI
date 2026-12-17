---
name: slate-ui
description: Integrate SlateUI C++ menus using its Button, Input, Select, Card and Menu subset, theme, neutral runtime and optional host adapters. Use for SlateUI consumers without assuming a complete component library or unshipped integration targets.
---

# SlateUI usage

Use this skill with the matching SlateUI source package. SlateUI is a small independent light-style architecture sample. It supplies Button, Input, Select, Card and Menu, rather than feature parity with another product. The snapshot version and input digests are in [references/source-manifest.json](references/source-manifest.json).

## Before integrating or upgrading

Read the new-project and custom Win32 conversion sections in [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) before wiring a host, creating a preview or upgrading a package.

- Verify the actual package/link paths and source snapshot or package digests. Updated skills do not update linked libraries. For any binary delivery, match headers, all used build configurations and required resources, then relink and verify deployment; do not assume SlateUI ships a static SDK.
- Map sources for Pointer, Button, Wheel, Keyboard, Text and Focus. Position/button polling does not provide wheel deltas or text. Report missing input capabilities and forward each event once through a shared host adapter rather than adding page-specific handlers.
- Custom Win32 wheel deltas come from WPARAM, not LPARAM; normalize by floating-point WHEEL_DELTA and negate horizontal deltas. Wheel LPARAM holds screen coordinates; mouse-move LPARAM holds client coordinates. Standard adapters already convert these values.
- Use allocated content widths without extra scrollbar deductions and confirm the consumed package's contract. Compose scrolling with SlateUI's actual containers; do not copy another product's Table, Tabs or MenuOptions settings.

## Find the actual API

Read [the API index](references/api-index.en.md) ([中文](references/api-index.md)), then only the needed groups:

- [basic](references/api-basic.en.md): ButtonOptions, writable Input buffers and optional-value Select.
- [containers](references/api-containers.en.md): Page, MenuState, DrawMenu and fixed-title Card.
- [foundation](references/api-foundation.en.md): Context, StyleScope and this product's Theme.
- [runtime](references/api-runtime.en.md): frame/input/resource ownership and neutral drawing.
- [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)): migration, threading, platform revocation, renderer/shader options and source/static package differences. [Optional adapter declarations](references/api-host.en.md) cover only this product's manifest modules; do not assume execution or static SDK targets are shipped with SlateUI.
- [mechanisms](references/api-mechanisms.en.md): shared geometry, layout and nonvisual containers.

These references contain exact public headers and defaults. Compare their version with the source being used. If versions differ, inspect that source's headers instead of guessing compatibility.

## Use a supported composition

Read [recipes and parameter conventions](references/recipes.en.md) ([中文](references/recipes.md)).

- [assets/Frame.cpp](assets/Frame.cpp): minimal headless client.
- [assets/recipes/Menu.h](assets/recipes/Menu.h): persistent MenuState, light Theme and Card.
- [assets/recipes/Settings.h](assets/recipes/Settings.h): neutral Drawing.Text labels with Input, Select and Button.
- [assets/Recipes.cpp](assets/Recipes.cpp): exercises the composition without a window. Preserve the assets directory structure when copying.

## Preserve these contracts

- Link `SlateUI::SlateUI`, use C++20 and `slate_ui/...` public headers. Do not import another product's implementation or expose Dear ImGui to application code.
- This product has no Form, Text widget, ColorPicker, Popover, Dialog, Message or Pagination. If one is requested, explain that it is absent and discuss the requested extension; do not silently switch products or invent a function.
- Page contains id/title. DrawMenu has no MenuOptions, footerText or overlay callback. Button uses ButtonOptions. Input returns bool changed without InputResult/options; Select has no SelectOptions.
- Runtime outlives Context. Persist Context/MenuState/business values and use one serial UI thread. BeginFrame/End are the application's frame boundary; the host forwards input, supplies system display metrics and owns rendering/Present.
- Scrolling is library-owned: use the available content width without extra scrollbar padding. Shared Scrollbar reserves separate rails (8 LU per enabled axis by default), and nested wheel input passes to a scrollable ancestor at the edge. Do not add per-container wheel handlers. The standard Win32 adapter forwards pointer/wheel input; custom hosts forward both through Runtime.Input().Pointer/Wheel before BeginFrame. See the mechanisms reference; low-level ScrollArea retains explicit overlay behavior.
- DrawMenu establishes StyleScope. Standalone widgets need a StyleScope and container. All widget sizes use LU; pixel geometry and framebufferScale are separate. Replace a Theme copy outside active StyleScopes.
- Keep IDs stable and separate from labels. Input buffers are writable, fixed-capacity and zero-terminated. Select uses optional<int>; borrowed labels/spans/slots do not escape their calls.
- Pure layout measurement cannot draw or modify values. Actual controls and content slots execute once. Consume caller-owned save requests outside drawing.
- The headless examples do not open a window. This skill preserves the user's backend/scope and grants no permission to publish, push or perform unrelated external actions.

## Diagnose host scrolling failures

When a scrollbar drags but wheel scrolling fails, read the scrolling troubleshooting section in [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) before changing consumer code. Dragging does not establish wheel delivery. `Win32::Frame()` can refresh pointer state while missing wheel messages; the adapter must also receive `ProcessMessage()` calls. Its `false` result does not mean input was not queued.

- Trace host wheel reception, forwarding to the drawing Runtime, enqueueing before BeginFrame on its UI thread, pointer coordinates, fractional wheel units and actual scroll eligibility. Never gate UI input forwarding on previous-frame capture flags or drain Input().Take() for logging.
- Compare real wheel delivery with one diagnostic public Pointer/Wheel injection after layout stabilizes. If verified input still fails, investigate library routing with a minimal reproduction. Do not assume either the host or library is responsible without evidence, or add per-container handlers, manual scroll-offset state or repeated ScrollTo compensation.
- Validate body wheel, rail wheel, thumb dragging, nested edge handoff and focus restoration separately in the actual host. State which checks were performed; demo or automated success does not establish that a consumer's reported failure is fixed.
