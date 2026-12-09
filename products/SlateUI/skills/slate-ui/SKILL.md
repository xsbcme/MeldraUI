---
name: slate-ui
description: Integrate SlateUI C++ menus using its Button, Input, Select, Card and Menu subset, theme, neutral runtime and optional host adapters. Use for SlateUI consumers without assuming a complete component library or unshipped integration targets.
---

# SlateUI usage

Use this skill with the matching SlateUI source package. SlateUI is a small independent light-style architecture sample. It supplies Button, Input, Select, Card and Menu, rather than feature parity with another product. The snapshot version and input digests are in [references/source-manifest.json](references/source-manifest.json).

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
- DrawMenu establishes StyleScope. Standalone widgets need a StyleScope and container. All widget sizes use LU; pixel geometry and framebufferScale are separate. Replace a Theme copy outside active StyleScopes.
- Keep IDs stable and separate from labels. Input buffers are writable, fixed-capacity and zero-terminated. Select uses optional<int>; borrowed labels/spans/slots do not escape their calls.
- Pure layout measurement cannot draw or modify values. Actual controls and content slots execute once. Consume caller-owned save requests outside drawing.
- The headless examples do not open a window. This skill preserves the user's backend/scope and grants no permission to publish, push or perform unrelated external actions.
