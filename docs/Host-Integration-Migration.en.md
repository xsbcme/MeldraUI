# Host interface refactor and migration

[中文](Host-Integration-Migration.md) | **English**

This describes implemented interfaces as of December 8, 2026. It explains migrating from demo-host integration to library interfaces and may accompany product sources and usage skills. Actual package targets and public headers determine availability; equal product versions do not establish binary compatibility between development snapshots from different dates.

## What changed

Products own components, themes and UI state mechanisms; Runtime owns UI sessions, input and render frames. Hosts supply scheduling, platform services and graphics environments through interfaces. Demos create windows and devices as consumer examples. The library names no particular consumer application or other infrastructure library.

| Previous integration habit | Current interface | Owner |
|---|---|---|
| Treat demo Host as the library entry point | Link the product target and explicitly create Runtime/Context | Application owns business state and frame loop |
| Call native ImGui frame/resource APIs | Use FrameScope, RenderFrame and FontHandle/ImageHandle | Engine implementation stays in engines/ImGui |
| Depend on demo threads or destroy Runtime from arbitrary threads | Optional Executor + UiSession, or direct Runtime access on one UI thread | Caller chooses and maintains the execution thread |
| End platform callbacks only with Runtime | BindPlatformServices returns a separate PlatformBinding | Binding can be revoked; host still owns platform resources |
| Require runtime shader compilation | Default offline programs; public options accept compatible host programs | Library checks interfaces; host validates actual devices |
| Implicit graphics function/resource sources | Vulkan function/pool/program and DX device/program options | Host owns windows, swapchains, synchronization and Present |

## Directories, targets and packages

| Directory | Target or interface | Purpose |
|---|---|---|
| products/<Product> | VioletUI::VioletUI / SlateUI::SlateUI | Independent components and themes |
| shared/Layout, UiCore, UiRuntime | MeldraUI.Layout / MeldraUI.UiCore / MeldraUI.UiRuntime | Nonvisual layout, input, resources, Runtime |
| engines/ImGui | Private engine implementation | Ordinary applications include no native engine headers |
| integration/execution | MeldraUI.Execution | Executor, HostQueue, UiSession |
| integration/execution | MeldraUI.Execution.SerialWorker | Separately linked library worker |
| integration/platforms/Win32 | MeldraUI.Platform.Win32 | Optional window messages and platform services |
| integration/renderers | MeldraUI.Renderer.Dx9 / MeldraUI.Renderer.Dx11 / MeldraUI.Renderer.Dx12 / MeldraUI.Renderer.Vulkan | Optional RenderFrame adapters |
| support/demo | Demo host | Windows, devices, swapchains and complete demo loops |

Default product source packages contain pure UI. `--with-integrations` selects integration sources; `--with-demos` selects demos too. Product manifests determine the actual modules: do not assume every package includes execution or every renderer.

The current static SDK is Windows x64 / MSVC VioletUI, imported with `find_package(VioletUI CONFIG REQUIRED)`. It includes the product, DX11, Execution and optional SerialWorker, without Win32, DX9, DX12 or Vulkan adapter targets. Build other adapters from source. Match the package compiler, architecture and /MDd or /MD configuration; static libraries do not imply a static MSVC runtime. The product target does not force the worker dependency. Compilable skill assets target source packages and are not installation examples for the static SDK.

## Before integrating or upgrading a project

Establish the actual product, source or static package location, input sources and scroll ownership before composing pages. These rules apply to standalone windows, embedded panels and preview tools. Check every entry point: shared drawing code does not establish shared input integration.

| Common omission | Integration contract |
|---|---|
| New skill with an old library | A skill supplies usage guidance; it does not update the library linked by a consumer. Record actual CMake package directories and link inputs, checking the product version plus source commit or package digests. Equal version strings do not establish that a fix is present. Update matching headers, Debug/Release libraries and required runtime resources together, relink consumers and verify deployed artifacts. Replacing only headers or skills is not a library upgrade. |
| Polling only pointer position and buttons | Position/button sampling with `GetCursorPos` / `GetAsyncKeyState` produces neither wheel deltas nor text input. Map sources for Pointer, Button, Wheel, Keyboard, Text and Focus according to interface capabilities. Wheel input needs host events, window messages or an integrated device event stream. Report a missing source explicitly; never infer wheel input from position, button state or frame time, or assume the UI library supplies it. |
| Duplicate delivery paths | Assign one effective forwarding path per event type. Polling may supply position/buttons while an event stream supplies wheel input, but never queue a physical event twice. Keep host business-input consumption separate from complete UI delivery; frame results such as `wantsPointer` must not enable or disable the UI input source. |
| Separate preview conversions | Reuse neutral input conversion or verify the same contract across previews, production windows and embedded entry points. Check wheel sources, window/client coordinates, thread ownership and delivery before frame start in each. A preview that renders or supports dragging does not validate wheel delivery in another host. |
| Competing page and component scrolling | Ordinary long pages may scroll as a whole. Independent scrolling components with fixed toolbars, headers and footers should receive a bounded body region and own body scrolling. Choose scroll options per page composition rather than disabling every long page. Check product-specific public APIs; never assume another product provides Table, Tabs or MenuOptions. |
| Mixing old and new scrollbar contracts | Current shared Scrollbar reserves separate rails per enabled axis; layout, clipping and hit testing use the remaining content region. Do not subtract rail width again or add avoidance padding in pages. Direct low-level ScrollArea overlay use requires explicit avoidance. Verify the consumed package's contract first. Prefer upgrading old overlay implementations; document any temporary compensation's applicable snapshot and review its removal after upgrading. |

### Custom Win32 parameter and unit conversion

These examples use standard window callback names: `UINT message, WPARAM wParam, LPARAM lParam`. With alternate names such as `key` / `bits`, follow parameter types and semantics rather than guessing from names. Apply these rules only when converting input yourself instead of using the standard Win32 adapter.

| Message | Data location and conversion |
|---|---|
| `WM_MOUSEWHEEL` | Delta is in `wParam`: `Wheel({0.f, GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA)})`. Positive Y scrolls up; negative Y scrolls down. |
| `WM_MOUSEHWHEEL` | Delta is in `wParam`: `Wheel({-GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA), 0.f})`. Win32's positive rightward delta becomes Runtime's negative X. |
| `lParam` for either wheel message | Contains pointer screen coordinates, not a delta. If updating pointer position from it, extract signed coordinates and convert to the UI's client-area drawing pixels. Never apply `GET_WHEEL_DELTA_WPARAM` to `lParam`. |
| `lParam` for `WM_MOUSEMOVE` | Contains coordinates in the receiving window's client area, unlike wheel messages' screen coordinates. Keep embedded-region origins consistent, preserve negative coordinates and avoid a second DPI conversion. |

Preserve fractional deltas: a quarter notch is `0.25`, without preceding integer division. Do not multiply by frame time or DPI. With the standard Win32 adapter, do not convert or enqueue again. Minimum conversion checks cover positive/negative vertical notches and fractional deltas, both horizontal directions, and correct targeting after pointer movement.

## Scrollbar dragging works, but the mouse wheel does not

Thumb dragging and wheel scrolling use different input paths. Successful dragging establishes only that some pointer, button and scroll state works; it does not establish wheel delivery. The standard Win32 adapter's `Frame()` refreshes pointer position and modifiers, while wheel input depends on `ProcessMessage()` receiving `WM_MOUSEWHEEL` / `WM_MOUSEHWHEEL`. Constructing the adapter, binding platform services or calling `Frame()` does not install a host message hook or recover missed wheel messages.

With the standard adapter, call `platform.ProcessMessage(message, wParam, lParam)` from the associated window's message handler. Each frame, dispatch pending messages before `platform.Frame()` and `BeginFrame()` on the same Runtime. Forward to `ProcessMessage()` before applying host business-input filters. Its `true` result means a specific platform service message was handled; `false` does not mean input was not queued. Do not manually forward the same wheel event again when it returns `false`.

Check these boundaries in order and record actual delivery rather than inferring the cause from dragging:

| Boundary | Evidence and action |
|---|---|
| Host reception | Count wheel events and record their direction and delta at the window-message or host-input callback entry. Check the actual input window, child windows and earlier interceptors. If no event arrives here, fix host reception or dispatch first. |
| Delivery to the drawing Runtime | The standard adapter needs `ProcessMessage()` calls; custom integration forwards through `Runtime.Input().Wheel()`. Check for a different Runtime or a branch forwarding only movement/buttons while omitting wheel input. |
| Timing, thread and input policy | Queue on the Runtime's owning UI thread before the target `BeginFrame()`; cross-thread hosts first post to that thread. Do not gate forwarding on the previous frame's `hostEffects.wantsPointer`, drain `Input().Take()` for logging or recreate Runtime every frame. Events queued after frame start can only be consumed by a subsequent frame. |
| Pointer coordinates and wheel units | Use the same client-area drawing-pixel coordinates as the UI, not screen coordinates, LU or a second DPI conversion; embedded regions need a consistent origin. Custom Win32 conversion divides by `WHEEL_DELTA` as floating point and preserves fractional device deltas, without frame-time or DPI scaling; positive Y is up, negative Y down, positive X left and negative X right; negate the Win32 horizontal wheel sign. The standard adapter already converts wheel direction and units; do not convert again. |
| Eligible scroll target | Keep the pointer over a scrollable body or its rail with overflow on the intended axis and a bounded height. Check the actual scrolling container's `scrollWithWheel` and product scroll options; a fixed outer shell disabling wheel input does not imply its inner body is disabled. Check application focus, modifier state, overlays, modal layers and controls that consume wheel input. |
| Host delivery versus library routing | In the actual host, first set the correct `Pointer()` inside the target body and render until layout and hover targeting stabilize. Confirm the vertical offset is not at its lower edge, then inject exactly one `Wheel({0.f, -1.f})` before a frame and observe the offset in subsequent frames. If injection works but physical wheel input does not, prioritize host reception, conversion and forwarding. If injection also fails after the preceding conditions are verified, preserve a minimal reproduction and investigate library routing rather than assigning blame to consumer code. |

Log alongside reception or enqueueing without creating another queue consumer. Injection is diagnostic only. Normal integration forwards each physical event once and keeps no per-container wheel callbacks, second scroll-offset state or per-frame `ScrollTo()` compensation. The library owns target selection, boundary handoff and thumb interaction.

Validate wheel input over the body, wheel input over the rail, thumb dragging, nested edge handoff and focus restoration separately in the actual host. Passing automated container tests or the demo host does not validate wheel integration in the consuming host. Without actual event evidence, do not claim this symptom is fixed or its owner established.

## Threads and shutdown

Runtime still requires serial access on its owning UI thread. Direct use in the host frame loop remains supported. For asynchronous submission, link Execution and create UiSession on the executor thread. Implement Executor for an existing host thread, or create and continuously Pump/Drain HostQueue there. Link and create SerialWorker only when a library worker is desired. Runtime does not automatically create a worker.

A custom Executor's TryPost must never run inline. Accepted tasks run exactly once, serially and in posting order; rejection or throwing means not accepted. Implement IsCurrentThread and noexcept ReportFailure. Call DrainCleanups() at idle boundaries after accepted work finishes and with no active transaction/frame; call DrainCleanups(true) before thread exit to release every dependent session. Cleanup and error callbacks must not reenter draining.

Submit/Close futures represent completed transactions or release. Do not wait for queued work from the executor thread. Closing rejects new transactions; Close on a closed session succeeds. Retain a session to retry rejected close. If abandoned, its executor retains cleanup records and releases Runtime at a subsequent idle drain, so the executor must remain alive and running.

HostQueue::Close rejects new tasks; subsequent Pump/Drain runs accepted work and closes sessions at idle. Drain and destroy queues on their owning thread. Destroying a queue with pending tasks or cleanup records on another thread terminates the process. SerialWorker::Shutdown drains and joins off-worker; calls on-worker cannot wait for that same worker to exit. Library execution does not make host graphics devices safe for arbitrary threads.

## Platform services and resources

Use Runtime::BindPlatformServices for clipboard, cursor, IME and related services, retaining the returned PlatformBinding. Reset/destruction revokes callbacks from any thread, including within a frame, and waits for active callbacks. An older binding cannot clear its replacement. Access to the binding object itself remains serialized. This guarantee covers callback revocation; platform and graphics objects retain their own thread obligations.

On the host UI thread, finish the active frame, revoke platform bindings, end Context/mechanism objects referencing Runtime, then finish Runtime or UiSession shutdown. The host waits for related GPU work before destroying renderers. Devices, windows, callback captures and other borrowed resources remain valid through their use. AddFont copies font data outside frames; an empty FontHandle selects that Runtime's default font.

## Renderers and bytecode

Dx11Options::shaders and Dx12Options::shaders accept host vertex/pixel bytecode pairs and copy bytes during construction. Empty options select embedded offline programs. There is no runtime D3DCompile, D3DReflect or automatic compilation fallback.

| Adapter | Default and external contract 1 programs | Minimum device capability |
|---|---|---|
| DX11 | FXC DXBC, vs_4_0 / ps_4_0 | feature level 10_0 |
| DX12 | FXC DXBC, vs_5_0 / ps_5_0 | feature level 11_0 |

Never mix programs between these adapters. External programs retain ISGN/OSGN/RDEF and the accompanying public HLSL signatures, b0 column-major 64-byte matrix, t0 texture and s0 sampler. DXIL, higher profiles and additional interfaces are outside the current contract. Insufficient device capabilities or incompatible programs report failure; changing operating systems does not establish compatibility. Embedded programs have explicit capability baselines, which do not replace target-system, driver and host acceptance.

VulkanOptions::loadFunction accepts host resolution; empty options use the system loader. Addresses and devices remain valid for the adapter's lifetime. descriptorPool borrows a host pool supporting individual set release, or the adapter creates and releases its own; pipelineCache is always borrowed. Vertex/fragment SPIR-V are supplied together, copied and checked against contract 1. apiVersion must reflect the instance/device version actually enabled by the host. Public Vulkan.h, the corresponding source adaptation and packaged renderer guide define the full interface and limits.

Public RenderFrame also allows hosts to implement their own adapters. Bounded program checks assess interface compatibility, not complete bytecode validity or security for untrusted programs. Preserve creation diagnostics. Stop rendering after failed Recreate and resume only after successful retry; replace the adapter when changing devices.

## Migration acceptance

Check available public targets, Runtime thread ownership, input/display metrics, normal frame output, rejected-close retry or drain, platform revocation and GPU resource release. Custom executors especially need shutdown/thread-exit tests. External shaders need interface-rejection, device-failure and recovery tests. Passing component/headless recipes does not validate a host graphics loop.

Local Windows Debug/Release regressions and graphics compatibility tests exist. The repository validation guide maintains exact counts and reproduction commands. This page claims no acceptance across all systems/drivers, Linux/macOS or arbitrary consumers. Revalidate target environments after upgrades and refresh usage skills together with the source snapshot.
