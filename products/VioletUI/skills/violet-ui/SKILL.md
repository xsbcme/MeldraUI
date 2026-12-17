---
name: violet-ui
description: Integrate and compose VioletUI C++ menus using public components, layout, theme, caller-owned state and optional host interfaces. Use for VioletUI consumers and examples, including forms, tables, dialogs, threading and renderer integration.
---

# VioletUI usage

Use with the matching source/SDK; this skill contains references and recipes, not the library. Check [source digests](references/source-manifest.json) against actual CMake/link/deployment paths. Replace matching headers, libraries and resources together, then relink.

## Read only what applies

- **Component work:** find its row in [component checklists](references/component-checklists.en.md) ([中文](references/component-checklists.md)), then follow its API link. Every public product header has a row; exact overloads/defaults come from the linked declarations or installed headers.
- **New project, SDK upgrade or custom host:** read [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)); check optional targets in [adapter declarations](references/api-host.en.md).
- **Layout/scrolling:** [mechanisms](references/api-mechanisms.en.md); **frame/input/resources:** [runtime](references/api-runtime.en.md); **all headers:** [API index](references/api-index.en.md).
- **Starting code:** [recipes](references/recipes.en.md) ([中文](references/recipes.md)); copy [assets/Frame.cpp](assets/Frame.cpp) or [assets/Recipes.cpp](assets/Recipes.cpp) with their directory structure. Headless samples do not establish real-window behavior.

## Shared contracts

- Link `VioletUI::VioletUI`, C++20 and public headers; keep private/ImGui APIs out of consumers. Runtime outlives Context; persist business/Menu state, serialize UI work, end FrameScope once.
- Real host: forward input → BeginFrame → draw → End → submit RenderFrame → Present. DrawMenu owns StyleScope; independent widgets need StyleScope and a container. Process business requests outside drawing.
- Use system display metrics and LU sizes; convert DPI once. IDs are stable and label-independent. Borrowed spans/views/slots remain within their synchronous call. Measurement is pure; content/interaction is submitted once.
- The library routes scrolling and reserves Scrollbar rails. Use allocated content size without extra padding; pick a bounded scroll owner for filling children. Low-level ScrollArea overlay use needs explicit content avoidance.

## Scrollbar drags, wheel fails

Read host integration troubleshooting. Dragging/pointer polling does not establish wheel delivery: standard Win32 needs `ProcessMessage()` as well as `Frame()`. Its false return does not mean input was not queued.

- Trace wheel receipt → one forwarding to the drawing Runtime/UI thread before BeginFrame; check pointer drawing coordinates, fractional deltas, focus and actual overflow. Never gate forwarding on previous-frame capture or drain `Input().Take()` to log.
- Custom Win32: WPARAM carries delta; divide by floating-point WHEEL_DELTA, negate horizontal delta. Wheel LPARAM is screen coordinates; mouse-move LPARAM is client coordinates. Standard adapters convert these already.
- Compare real input with one diagnostic Pointer/Wheel injection after layout stabilizes. Verified delivery still failing requires a library reproduction. Do not add per-container handlers, manual offsets or repeated ScrollTo compensation.
- Verify body/rail wheel, thumb drag, nested edge handoff and focus return in the actual host; report automatic checks separately from observed host behavior.

## Maintain the checklists

After verifying a new pitfall, edit that component's bilingual `componentChecks` entry in `docs/usage.json` and regenerate references. Keep each check to symptom/constraint → action; merge duplicates, preserve exact API contracts, avoid speculative warnings. New public product headers require a checklist row. Keep this entrypoint short; update detailed API/host references at their source.

Preserve the user's product/backend/scope. This skill grants no permission to publish, push or send messages.
