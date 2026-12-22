# Development standard

[中文](Development-Standards.md) | **English**

This standard applies to shared modules, independent products, examples and delivery tools. Read it together with the [component](Component-Standards.en.md) and [style](Style-Standards.en.md) standards.

## Design and ownership

Prefer clear responsibilities, one-way dependencies and readable source. Use patterns where they solve an existing problem:

| Technique | Intended use | Boundary |
|---|---|---|
| Composition | Containers, controls, forms and pages | No universal Widget base class |
| RAII | Frames, windows, styles, IDs, clipping and resource cleanup | One owner, one end; destructors do not throw |
| PImpl | Runtime, product Context, platform and submission implementation | Small value types and controls need no artificial indirection |
| Values and pure functions | Constraints, rectangles, colors, measurement | No hidden input or business effects |
| Narrow callbacks/strategies | Synchronous slots and real replacement points | No dependency injection container |
| Explicit state machine | Pressed, dragging, idle and cancellation | Reuse engine input ownership |
| Private adapter | Engine and renderer translation | Native types stay behind their boundary |

Avoid service locators, mutable global registries, singleton managers, deep inheritance, cross-product factories and untyped business stores. Extract shared code after its responsibility is stable, rather than adding speculative interfaces.

## Directory and dependency rules

- `shared/Layout`: pure measurement, box model and geometry allocation.
- `shared/UiCore`: neutral input, display, drawing and owned render output.
- `shared/UiRuntime`: public runtime and unstyled mechanisms; narrow private engine protocols.
- `engines/ImGui`: current UI engine implementation, native state and conversion.
- `integration`: optional platform/execution adapters and graphics frame consumers borrowing host objects.
- `integration/hosting`: optional standalone overlay host static library. Its public facade borrows only UiRuntime and hides graphics details behind a private backend contract. The default `MeldraUI::Hosting::Win32Overlay` target uses D3D11; the exclusive `.D3D12` target uses a D3D12 device/command queue/fences with the DX12 submitter; both share the same public API and window/policy layer. Built-in target-follow/visibility policy can be overridden with priority by an external `SetStateProvider`; input regions and Canvas HUD layers are separate. Product UI and default targets do not depend on it.
- `support/demo`: internal window/device/swapchain/frame-loop ownership.
- Product `include/<prefix>`: supported public declarations.
- Product `src/style`, `layout`, `containers`, `widgets`, `components`, `state`: product-specific implementation with those responsibilities.
- Product `examples/component-demo/pages`: independent example state grouped by function. DemoMenu only composes and dispatches.
- `cmake`, `tools`: build, version generation and source delivery.

Shared modules never depend on products. Products never depend on each other or their examples. Product public and implementation source contain no ImGui types, flags, functions or headers. Public product targets propagate UiRuntime, which propagates UiCore and Layout; native dependencies are private. Platform and GPU types belong only to their optional integration packages.

Keep `include/meldra` and each product prefix as stable include namespaces. Include every declaration's direct prerequisites; do not depend on accidental transitive includes. Implementation protocols are not part of a customer's public include path. Tests follow the module that owns their responsibility.

## C++ and APIs

Use C++20, UTF-8 without BOM, LF, four spaces and the repository formatting configuration (110 columns). Types, functions and files use PascalCase; variables and parameters use lowerCamelCase; private fields end in `_`. Namespaces are `meldra` and independent lowercase product prefixes.

Prefer value semantics. Use unique ownership unless resources or immutable render snapshots actually have a shared lifetime. References and raw pointers express borrowing; document their validity. Use `span` and `string_view` for borrowed data; handle null termination explicitly when calling native text APIs.

Controls receive typed caller-owned business values. A bool means activation or an actual value change as documented by that control. Distinct edit/submit/clear events use a small dedicated result. Related options use the control's own Options type. Do not add a universal property bag or event bus.

Catch failures at the application boundary. Cleanup is safe during partial initialization and exceptions. Invalid resources, frame ordering and nonfinite geometry fail explicitly. Comments explain ownership, constraints and reasons, rather than restating code.

## Layout, scale and interaction

Use layout intent and reusable composition rather than repeating cursor arithmetic on every page. Border-box constraints include border/padding; margin is additional. Preferred content and measurement are distinct from outer allocation. Gap applies between direct visible children, padding to inner edges, Spacer to explicit or remaining space. Do not apply the same inset twice.

Measurement is pure and may run multiple times. Visible interaction and each content slot run at most once per frame. Temporary layout nodes do not own input or business state. Hidden items do not occupy space unless explicitly requested. Fixed zero width remains zero; it never silently becomes automatic width.

Save sizes in 96-DPI logical units. The platform supplies current system DPI, client area and work area. Convert once, keep framebuffer scaling separate, rebuild from original values, and invalidate affected measurement caches when display or theme changes. Resolution changes available space: reflow or scroll while keeping text readable. No application-level manual DPI/resolution setting is introduced.

Drawing, clipping and hit testing use the same frame transform. Pure boxes create no windows, input or clipping; compose those mechanisms explicitly. DrawLayout defaults to a margin anchor; already-arranged nested subtrees use Border. See the [box model](Box-Model.en.md).

Movable roots move as a whole; child content remains locally arranged. Movable and resizable are independent. Caller placement persists; preferred dimensions initialize/reset it rather than overriding user interaction. Handle release, focus loss, omitted content, menu disappearance, disabling, display changes and external resets.

Use native engine item ownership for buttons, text selection, sliders, disabled regions and scrollbar interaction. Container events are synchronous target-to-parent semantic notifications; stopping a notification neither rolls back an action nor creates a second raw-input capture system.

## Product controls and visual state

A product may reuse its own drawing helpers. Different products independently implement their visual structure and the shared semantic contract. Keep basic controls independent of Form, Card, Menu and examples. Form and FormItem compose configuration and field decoration; required/help/status do not implement business validation.

Use stable IDs independent of text. Reorderable lists need stable business identities. Context owns temporary animation state and its reclamation; callers own business values. Drawing does not execute file operations, requests or other business commands. Pass background results as caller-managed snapshots.

Reuse engine text editing for IME, selection, clipboard and undo. Native internals stay in explicitly versioned engine bridges. Selected values, hover/press, visible keyboard focus and active editing have separate semantics. Clicking a control is not sufficient to draw a navigation outline; app focus loss hides it without deleting selection or keyboard targets.

Theme belongs to each product Context. Resolve base values, semantic/component overrides and instance options. Native fields and custom drawing consume the same resolution. Replace theme only on the UI thread outside that instance's StyleScopes; validate atomically, restore scopes with RAII and invalidate dependent measurements without resetting values or placement.

## Resources, scrolling and overlays

Runtime owns the UI engine session, input, fonts, images and frames; the host owns window, device, GPU submission and Present. Runtime outlives product and mechanism instances. Same-thread active Runtime frames cannot overlap. FrameScope ends once or cancels on unwinding.

Font registration copies data. Images are neutral Runtime-owned CPU RGBA8 handles, never cast GPU addresses. Canvas/Drawing/ItemRef expire at frame end; RenderFrame owns mesh and texture-version snapshots. Before renderer reset or destruction, the host waits for relevant GPU use to finish.

AutoResizer reports synchronous size; ScrollArea clips/scrolls; common Scrollbar owns geometry, input and hover visibility. Default thickness is 4 LU. Each enabled axis reserves a stable internal rail of thickness + 2 * inset LU (8 LU by default), excluded from content layout, clipping and hit bounds from the first frame. Hover/overflow changes never resize content. Callers need no scrollbar padding; products supply colors. Low-level ScrollArea remains available for explicit overlay composition. Read actual ranges after one content execution, and keep overlays inside parent clipping/window order.

Card and Dialog have fixed header/footer and independently scrolling body. Natural footer sizing may converge on the next frame; cache by instance/stable ID, explain this behavior and never replay slots to measure.

Popover owns its reference/content lifecycle and clears only its own omitted/disabled/clipped/unfocused layers. Tooltip displays text without interactive business content. Dialog keeps open/placement through app focus loss, cancels dragging and constrains itself to the menu. Its modal input scope is the Runtime, not an independent per-menu input system. MessageService is per Context, copies text, runs on the UI thread and keeps at most three latest entries; timing advances only while visible. ConfirmDialog returns a one-frame result rather than storing callbacks.

## Build, delivery and validation

Each product has its own namespace, target, prefix and version. Dependencies are target-scoped. UI-only builds need neither Windows nor a graphics backend at the API level; only Windows x64 is currently verified. The only implemented UI engine is ImGui. Native source-target reuse requires the pinned private ABI and does not accept arbitrary imported binaries.

Source exports use product.json dependency closure and a pinned lock. Default packages contain UI, integrations are optional, demos are opt-in. Packages do not download or fall back to the workspace, include other products or local configuration, or overwrite existing outputs. Stage, hash and verify before committing delivery artifacts.

Product version comes from product.json. Build revision is locked and scoped to a build directory, shared across configurations/backends; relevant source changes increment it, unchanged rebuilds do not. A new build directory starts a new count and a failed build may already reserve a number. The generated private header belongs to Version.cpp, not Runtime. Menu footerText is caller-provided data.

Test according to changed behavior: geometry and fractional wrapping; real input and focus; DPI round trips; public client compilation; dependency boundaries; affected backends; Debug/Release and independent offline packages. Avoid mirrored tests for trivial wrappers. Distinguish implementation, automated checks and manual visual inspection. Compilation is not proof of cross-monitor or cross-backend visual equivalence. Record evidence and limits in [Validation](Validation.en.md).
