# Architecture

[中文](Architecture.md) | **English** · Documentation index (`docs/README.en.md`, full workspace)

Status: December 22, 2026. UI engine isolation, optional host interface refactoring and the optional Win32 DirectComposition overlay static library are implemented. See [host migration](Host-Integration-Migration.en.md) for integration changes. Validation (`docs/Validation.en.md`, full workspace) records executed checks; [engine isolation](Engine-Isolation-Design.en.md) explains replacement boundaries.

## Products and application ownership

The workspace contains independently deliverable C++ menu products. VioletUI is the full current implementation. SlateUI is a small, independently implemented light-style architecture sample. Each owns its visuals, theme, widgets, composition, and examples, with no dependency on another product.

Applications use product APIs plus neutral Runtime, input events, resource handles, and drawing frames. Runtime owns the UI engine session and frame lifecycle. Applications own business values, windows, devices, swap chains, submission scheduling, synchronization, and Present. Applications do not create or switch Dear ImGui contexts or call native frame functions.

Library contracts describe only UI, platform, rendering and execution integration, without selecting a consumer application or another infrastructure library. Consumers own library composition, business-thread coordination, application configuration and joint acceptance. Internal demos illustrate product usage rather than defining a host business API.

Internalization means public API and compilation dependency isolation. The source remains available in a source package, with its dependency notices. The current implementation still links the pinned ImGui source. Native symbol renaming and a second UI engine are not implemented.

## Source organization

| Directory | Responsibility |
|---|---|
| `products/<Product>/include/<prefix>/` | Public product components, Context, Theme, and composition APIs |
| `products/<Product>/src/widgets/` | Complete product-owned basic widgets, separated by component |
| `products/<Product>/src/containers/` | Styled Menu/Card and scrollbar color entry points |
| `products/<Product>/src/components/` | Form, Select, Popover, Dialog, Pagination, and other compositions |
| `products/<Product>/src/style/` | Product token validation, resolution, and neutral style mapping |
| `products/<Product>/src/state/` | Instance-owned animation, caches, messages, mechanism instances |
| `products/<Product>/src/layout/` | Product layout entry points |
| `products/<Product>/samples/` | Application examples depending only on public APIs |
| `products/<Product>/examples/` | Internal comparison demo content |
| `products/<Product>/tests/` | Public-client and explicitly authorized native regression tests |
| `shared/Layout/` | Pure box geometry, measurement, allocation, and nesting |
| `shared/UiCore/` | Neutral types, display, geometry, input, Canvas/Drawing/RenderFrame |
| `shared/UiRuntime/` | Public runtime and nonvisual container/overlay/layout contracts |
| `engines/ImGui/` | Current session, input, fonts, frame conversion, native mechanism implementations |
| `integration/platforms/Win32/` | Optional system input, DPI, clipboard, IME, and cursor adapter |
| `integration/execution/` | Optional executor contract, host queue, session and separate worker target |
| `integration/renderers/` | Optional DX9/DX11/DX12/Vulkan frame consumers |
| `integration/hosting/Win32Overlay/` | Optional overlay host: public facade + D3D11/D3D12 backends, target-follow/external state policy, input regions |
| `support/demo/` | Internal windows, devices, swap chains, frame loops, and Present |
| `third_party/` | Pinned dependency source, kept unmodified |

`UiCore/internal` contains private drawing target protocols. `UiRuntime/internal/meldra/detail` contains Engine and UI capabilities grouped by responsibility. `engines/ImGui/internal` contains restricted native interop for tests and advanced adapters. Internal paths are exposed only to authorized implementation targets.

```mermaid
flowchart TD
    App[Application] --> Product[Independent product components]
    Product --> Runtime[UiRuntime public API]
    Product -. Private UI capabilities .-> Engine[Selected UI engine]
    Runtime --> Engine
    Product --> Core[UiCore and Layout]
    Engine --> Core
    Runtime --> Frame[RenderFrame]
    App --> Submit[Optional adapter or application renderer]
    Frame --> Submit
```

Product PUBLIC dependencies expose UiRuntime; UiRuntime exposes UiCore; UiCore depends on Layout and the standard library. Product source may privately consume UiProtocol but cannot include native engine headers. Graphics API compilation requirements do not propagate through the product public target.

Optional Executor/HostQueue/UiSession APIs belong to MeldraUI.Execution; the default single-thread worker belongs to MeldraUI.Execution.SerialWorker. Products do not require a worker. Executors retain session cleanup records and hosts drain them at idle and shutdown boundaries. Runtime still requires serialized access on its UI thread. Platform bindings independently revoke host callbacks, and renderer options accept programs, resources and function sources. See the bilingual READMEs in integration/execution and integration/renderers in packages containing integrations.

MeldraUI.Hosting.Win32Overlay is an optional static library separate from product UI and internal demos, structured as a policy-free presentation surface plus a built-in default policy with external state override. The public `Win32Overlay` facade owns the overlay window, redirection-free surface and private Win32 platform binding; it borrows the caller's `Runtime` and neutral display types only, exposes no D3D, DirectComposition or engine headers, and hides graphics implementations behind a private backend contract. The default `MeldraUI::Hosting::Win32Overlay` target uses a D3D11 device, immediate context, composition swap chain and DX11 submitter. The mutually exclusive `MeldraUI::Hosting::Win32Overlay.D3D12` target uses a D3D12 device, direct command queue, RTV/SRV descriptor heaps, command lists/allocators, fences and the DX12 submitter. Both expose the same public API and window/policy layer and differ only in graphics backend.

The built-in policy has no product-UI dependency. With `targetWindow`, it computes the target client area or extended frame in physical screen pixels every frame and follows movement/resizing; `hideWithTarget` handles hidden, minimized and DWM-cloaked targets. A target-bound overlay with `topMost=false` is created as a Win32 owned window of the target without `WS_EX_TOPMOST`, sits directly above it and is covered together with the target by other normal windows. Without a target it falls back to an independent floating window movable through built-in `draggable` or `BeginWindowDrag()`. Business code can install `SetStateProvider` returning `optional<Win32OverlaySurfaceState>` to override geometry/visibility with priority; `nullopt` falls back to the built-in policy. External geometry providers, occlusion policies and target trackers stay outside the low-level presentation surface.

Input and rendering layers are separate. `clickThrough=true` is the zero-touch mode with a redirection-free surface, layered pointer passthrough and premultiplied-alpha composition. `clickThrough=false` accepts product input, and `SetInteractiveRegions` restricts clickable product rectangles through a window region while other transparent pixels pass to the target. Non-interactive HUD drawing (Canvas graphics, text, moving markers) belongs in a separate `clickThrough=true` layer; every `Win32Overlay` that owns a platform/input binding uses its own `meldra::Runtime` so two frame loops cannot overwrite each other's focus/pointer state. Function-menu visibility is business state; the host owns no hotkey or menu state. Business also owns runtime privacy/configuration: the host exposes `SetCaptureExclusion`/`CaptureExclusion`, and the thin `Win32OverlayCaptureGroup` applies changes atomically with rollback across overlay layers. The support/demo/overlay-demo project demonstrates menu toggling, Canvas HUD, target-button passthrough and target binding; see the bilingual README in integration/hosting/Win32Overlay for API, limits and test boundaries.

Module-private CompositionSurface owns the common swap-chain parameters, DirectComposition target/visual binding, Resize and Present; devices, queues, targets and GPU synchronization remain backend-specific. Hidden/minimized surfaces advance empty frames through the same Runtime to cancel input, skip product callbacks/submission, and wait for messages for up to the remainder of 10 ms based on this instance's call interval; presentation indices are unchanged. Window-region caches commit only after successful Win32 application; regions and Fence events have explicit RAII ownership.

Target observation lives in the host-private TargetState implementation. A bound target is sampled during construction and once before the provider in each Draw; placement, visibility and the public TargetState() getter share the value snapshot. Floating mode performs no target observation. detectTargetState defaults to enabled; disabling it skips additional foreground/monitor queries while retaining baseline tracking and visibility. WindowFrame binding also skips extra client measurement. Optional foregroundOnly uses root-owner membership and requests its foreground query as needed; an explicit external state still wins. PartialMonitor/CoversMonitor describe client/monitor geometry without claiming exclusive fullscreen or independent flip; unavailable queries remain unknown. Observation itself performs no heap allocations. There is no in-process integration, ETW, background thread, screen capture or global target cache. Both graphics backends reuse the same observation/policy implementation.

## Design choices

- **Composition** keeps basic widgets independent of Card, Form, Menu, and examples. Styles may implement different geometry without sharing a complete widget base class.
- **PImpl** hides Runtime/Context/StyleScope implementation state; small widgets remain typed functions and value objects.
- **RAII** pairs frame, style, ID, container, and clipping scopes, including exception paths.
- **Pure functions and value objects** handle geometry, color calculations, measurement, and theme resolution.
- **Narrow strategies and adapters** are reserved for real variation points: engine lifecycle, drawing targets, input conversion, and frame submission.
- Engine capabilities are divided into flow, appearance, interaction, overlay, and paint. Binding occurs at build time; there is no runtime service locator or global Runtime registry.

Business data and stable IDs belong to the caller. Layout Nodes are transient geometry, not retained DOM objects. There is no CSS parser, reactive business model, Widget inheritance tree, or application event bus.

## Layout, containers, and style

Layout implements Row/Column/Box, Auto/Fixed/Fill dimensions, weights, shrinking, min/max constraints, wrapping, alignment, and margin/border/padding/gap/Spacer. Dimensions describe border boxes; Measure/Arrange external footprints include margin. See the [box model](Box-Model.en.md).

Measurement is pure and may run more than once; interactive content slots execute at most once per frame. Layout does not read engine sessions or product themes.

ContainerRuntime, FloatingRuntime, and DialogRuntime explicitly borrow Runtime and must be destroyed first. Product Context owns normal mechanism instances. Root menus move as a whole; movement and resizing are independent. Child containers provide local layout, clipping, and scrolling. Semantic notifications travel synchronously from registered target to parent; they do not replay input or reverse completed operations.

Public containers draw no background, border, or resize decoration. Products draw those surfaces. Shared Scrollbar reuses geometry, input, overlay painting, and visibility; products supply colors. Its default is 4 LU with a stable internal 8 LU rail outside the content viewport, visible on region/descendant hover and during dragging. AutoResizer reports available size synchronously without a DOM observer.

Card/Dialog use fixed header/footer sections and a flexible scrolling body. Popover/Select/Dropdown use nonmodal floating mechanisms. Dialogs open centered inside the menu and remain constrained there; losing application focus cancels dragging but preserves the open dialog and its data. Temporary nonmodal popovers close on focus loss.

Theme remains within each product: foundation values → semantic/component overrides → explicit instance Options. Replacement is validated on the UI thread outside that Context's StyleScope, with atomic rejection on invalid data. Scope exit restores styles, fonts, and nested scale state.

All saved dimensions are 96-DPI LU. The host reports actual window DPI, client area, and work area. Conversion happens once. Resolution changes available space, not an additional size multiplier; framebufferScale is a separate rendering concern.

## Frames and resources

Runtime is used serially on its UI thread. Two active Runtime frames cannot overlap on one thread. FrameScope.End executes once; abandoning the scope or throwing cancels the frame.

Fonts are copied into Runtime outside active frames. An entirely empty FontHandle selects the default. Images are registered from CPU RGBA8 bytes and use Runtime-scoped, generation-aware handles; a GPU address cannot be cast into an ImageHandle.

Canvas/Drawing are valid only in the owning frame; ItemRef expires with that frame. RenderFrame owns vertices, uint32 indices, batches, clipping, image identities, and texture-version snapshots. It can outlive subsequent frames or the originating Runtime. Native GPU image import, asynchronous font updates, and a separate text-shaping extension are not implemented.

Product drawing, table row decoration and local scrollbar layers reuse the owning Runtime's Painter target for each frame and DrawList. Explicit native interop retains its separate entry point; there is no current-Runtime registry. Old Canvas instances are never rebound in a later frame. ItemRef validation uses the frame's contiguous issued-ID range, retains owner/frame checks and rejects ID overflow.

Optional renderers borrow devices/command objects and own their texture caches, not application windows or swap chains. DX12 descriptor allocation/freeing is supplied by the host. Before resource reset or renderer destruction, the host waits for relevant GPU work. Adapters do not guess fences or automatically retire resources still in use. Applications with many dynamic images can reset caches at an explicitly synchronized point.

The supplied adapters privately reuse upstream ImGui submission code with a separate submission-only session. They consume neutral RenderFrame data, not the product UI session. Removing ImGui from the final link also requires replacing these private submission implementations. The shared NativeFrame retains CPU draw lists and buffer capacity per submitter, submits only active lists, and releases lists on ResetResources. GPU synchronization and resource release requirements remain unchanged. At frame end, Runtime collects, sorts and deduplicates image slots from actual draw batches, retaining only referenced immutable texture versions without scanning registration history.

Layout measurement reuse belongs to one Measure/Arrange operation, keyed by node and effective content width. Recursive arrangement shares these results; they are destroyed when the operation ends, without public state or cross-frame caching.

## Build and delivery

Disabling demos permits a UI-only build without a graphics-system dependency. `MELDRA_UI_UI_ENGINE` currently accepts only `ImGui`; another name is rejected until its implementation exists.

ExportProduct.py follows product.json to select one product, shared modules, engine, pinned dependencies, and documentation. Default export is UI-only; `--with-integrations` adds formal integrations; `--with-demos` also adds comparison demos. Source packages exclude other products and internal tests and build using bundled files without workspace fallback or downloads.

## Include prefixes and module ownership

`include/meldra` is the shared libraries' stable include prefix. Layout, UiCore, and UiRuntime supply their portions through target include roots. Product prefixes remain separate. Directory naming does not enforce privacy; private CMake dependencies do.

Container and scrolling tests belong to `shared/UiRuntime/tests`, with their README in that module. UiCore documentation covers neutral foundation types and drawing data. Public Context headers do not carry container/overlay dependencies needed only by their PImpl; Menu, Dialog, and Popover include the public contracts they actually use.

## Operation-local performance boundaries

Grid shares one measurement context across shortest-column placement, natural measurement and arrangement. Results are keyed by node and effective content width; moving subtrees transfers only root measurement identity without adding a cache to Node. Table indexes its entry selection snapshot. Its own selection interactions refresh the index; user content callback writes to caller selection appear on the next invocation.
Built-in text rows, or pure height measures for every custom column, provide a single product-owned row-height/offset plan. The private Grid adapts visible/native navigation ranges, cursors and scroll extent, shared by the body and pins. Unmeasured custom content retains complete submission without guessed heights or replayed drawing.
Runtime exchanges reusable owning event buffers with InputQueue; Engine borrows events synchronously during Begin only. Font atlas updates fill new owned RGBA snapshot storage directly and transfer it into texture records. RenderFrame still retains immutable pixel versions; reuse never overwrites an earlier frame.
