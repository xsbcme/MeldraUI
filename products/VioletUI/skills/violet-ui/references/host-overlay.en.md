# Win32 DirectComposition overlay host

[中文](host-overlay.md) | **English**

`MeldraUI.Hosting.Win32Overlay` is an optional Windows static library that gives a business application an independent, hardware-accelerated, transparent top-level overlay. It owns its HWND, GPU device, DirectComposition target, composition swap chain and private Win32 platform binding. The business application only lends an existing `meldra::Runtime` and submits product components or `Canvas` drawing in a per-frame callback.

The default `MeldraUI::Hosting::Win32Overlay` target uses the D3D11 backend. `MeldraUI::Hosting::Win32Overlay.D3D12` exposes the same public API through a D3D12 device, command queue, composition swap chain, fences and DX12 submitter. Link one of the two targets to switch backends without changing application source.

This is not a public dependency of product UI, nor the internal `support/demo` host. Default UI builds, product targets and the `RenderFrame` contract contain no Win32, D3D or DirectComposition types. Only a business project that explicitly links this target receives the capability.

## Build and link

Requires Windows 10 or later, Direct3D 11 feature level 10_0 or later, C++20 and CMake 3.24. A single-product source package exported with `--with-integrations` includes this module and its root build adds it automatically:

```cmake
add_subdirectory(path/to/package violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI MeldraUI::Hosting::Win32Overlay)
```

The same target name is available directly in the workspace. The default MSVC library is `MeldraUI.Hosting.Win32Overlay.lib` and the D3D12 library is `MeldraUI.Hosting.Win32Overlay.D3D12.lib`; directories follow the parent build's archive output setting (`lib/<Config>/` for the workspace root build). The public link interface propagates only `MeldraUI.UiRuntime`; the platform binding, matching DX11/DX12 submitter, `d3d11`/`d3d12`, `dxgi`, `dcomp`, `dwmapi`, `ole32` and `user32` are private dependencies. Link exactly one graphics backend target.

## Minimal use

```cpp
#include <meldra/hosting/Win32Overlay.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>

meldra::Runtime runtime;
violet_ui::Context ui(runtime);
violet_ui::MenuState menu;
bool enabled = true;
const violet_ui::Page pages[] = {{"general", "General", "Settings"}};

meldra::hosting::Win32OverlayOptions options;
options.title = L"Inventory HUD";
options.x = 80;
options.y = 80;
options.width = 480;
options.height = 180;
meldra::hosting::Win32Overlay overlay(runtime, options);

while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
    violet_ui::DrawMenu(ui, "hud", pages, menu, frame.display, [&](auto &context, int) {
        violet_ui::Switch(context, "enabled", enabled);
    });
}))
{
}
```

`Draw` has already called `BeginFrame`; the callback only submits this frame and must not start or end another Runtime frame. `Win32OverlayFrame` supplies `runtime`, `display`, `deltaSeconds` and a zero-based incrementing `index`. An empty callback, or a frame in which no control emits geometry, still clears to fully transparent and presents.

`Runtime` must be constructed before `Win32Overlay` and destroyed after it. The overlay, `Runtime` and product contexts are used serially on one UI thread. `Draw`, `Pump` and destruction must not race. `RequestClose` may be called from any thread; the next `Pump` or `Draw` consumes the close message and returns `false`.

The public header does not include `Windows.h`, so it can be included in either order with product headers without introducing `small` or other Windows macros. When the native window handle is needed, call `NativeWindowHandle()` for the integer `HWND` value (zero after destruction), include `Windows.h` in the caller and cast it there.

## Options

| Field | Default | Meaning |
|---|---|---|
| `title` | `L"MeldraUI Overlay"` | Window title, copied on construction; caller storage is not borrowed |
| `x`, `y` | `0` | Physical screen-pixel position; used only with explicit width and height, and may be negative for secondary monitors |
| `width`, `height` | `0` | Physical client pixels; when both are `0` the overlay covers the primary monitor work area and ignores `x/y`; only one zero or a value above `32767` is rejected |
| `topMost` | `true` | Global topmost band. Standalone floating HUDs may keep `true`; a target-bound overlay sets `false`, is created owned by the target without `WS_EX_TOPMOST`, sits directly above it and is covered together with the target by other normal windows |
| `clickThrough` | `true` | Zero-touch pointer passthrough; `false` allows click activation and mouse, keyboard, text and IME input through the private Win32 binding |
| `excludeFromCapture` | `false` | Windows 10 2004+ `WDA_EXCLUDEFROMCAPTURE` display affinity: physical screens show the overlay while capture tools honoring the affinity omit it; construction fails if the OS rejects the call |
| `SetCaptureExclusion(bool)` / `CaptureExclusion()` | — | Runtime switch/readback of display affinity; `CaptureExclusion()` returns `true` (excluded), `false` (`WDA_NONE`) or `nullopt` (gone/unsupported/other affinity) |
| `targetWindow` | `0` | Optional target HWND integer; nonzero enables built-in target tracking by default |
| `targetBinding` | `ClientArea` | Built-in target binding: `ClientArea`, `WindowFrame` or `None` (independent floating HUD); no effect when `targetWindow=0` |
| `hideWithTarget` | `true` | Hide while the target is hidden, minimized or DWM-cloaked; an external provider can override |
| `draggable` | `false` | Floating mode (`targetBinding=None` or no target): `Alt + left-drag` moves the native window; call `BeginWindowDrag()` from a custom drag region |
| `activateOnClick` | `true` | Whether an interactive layer activates itself on click. A target-bound mouse menu/HUD sets `false`: adds `WS_EX_NOACTIVATE` and returns `MA_NOACTIVATE` for `WM_MOUSEACTIVATE`, still receives mouse messages, but keeps the target active so its title-bar drag and minimize/close buttons keep normal appearance. Keep `true` when keyboard/text input is required |
| `foregroundOnly` | `false` | Target binding only: show while the target owner family or this overlay is foreground; unknown foreground hides. Independent of `hideWithTarget`; an explicit provider result still wins |
| `detectTargetState` | `true` | Collect additional foreground membership, monitor bounds and coverage geometry. Set `false` for the minimal query path, retaining baseline tracking/visibility. Explicit `foregroundOnly` still collects the foreground observation required by that policy |

Every window uses `WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW` and stays out of the taskbar. `clickThrough=true` additionally uses `WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE` and calls `SetLayeredWindowAttributes(..., 255, LWA_ALPHA)` once. Those styles govern cross-process hit testing and activation only; every visible pixel comes from the premultiplied-alpha swap chain.

## Built-in policy and external state

`Win32Overlay` has a built-in placement policy. With `targetWindow`, it computes the target's physical screen rect every frame according to `targetBinding`, follows movement/resizing and applies hidden/minimized/DWM-cloaked visibility when `hideWithTarget=true`. Without a target it is a fixed-size floating window; `draggable=true` enables `Alt + left-drag` for moving the native window. A target-bound overlay does not drag its HWND: product menus move inside the overlay, avoiding a fight with target geometry.

External code installs a UI-thread callback with `SetStateProvider(...)`:

```cpp
overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
    return meldra::hosting::Win32OverlaySurfaceState{x, y, width, height, visible};
});
```

- A returned state completely overrides the built-in target/floating policy for that frame: this is the extension point for external geometry, visibility and occlusion decisions.
- `std::nullopt` falls back to the built-in policy; `SetStateProvider({})` restores default-only behavior.
- One policy owns the frame. A provider reads `TargetState()` to reuse the same target geometry/state sample.
- `Win32OverlaySurfaceState` is only physical-screen `x/y/width/height` plus `visible`; it carries no HWND, product, UI or GPU type.

### Non-invasive target state and fullscreen geometry

`TargetState()` returns an `optional<Win32OverlayTargetState>` value snapshot. A bound target is sampled during construction and once before the provider in each `Draw`, including hidden frames. Neither the getter nor `Pump()` queries again. No target, or `targetBinding=None`, returns `nullopt`; an invalid bound HWND still returns a sample with `valid=false`. Closing retains the last sample, which does not establish continued target validity. The target can change between queries; this is not an atomic cross-process transaction.

| Information | Meaning |
|---|---|
| `valid` / `visible` / `minimized` | Window existence, visible style and minimization at sampling time; `visible` does not establish absence of occlusion |
| `cloaked` | DWM cloak state; a failed query stays `nullopt`, rather than fabricating an uncloaked result |
| `foreground` | Foreground is the target, this overlay or shares the target root owner. Unrelated windows in the same process do not qualify. Not requested, no system foreground window or a failed owner query returns `nullopt` |
| `bounds` | Physical screen rectangle selected by `targetBinding`; absent on query failure or nonpositive dimensions |
| `monitorBounds` / `geometry` | Full bounds of the monitor with the largest client-area intersection, including taskbar space; `Unknown`, `PartialMonitor` and `CoversMonitor` describe client geometry only |

`CoversMonitor` means the client fully covers its selected monitor; spanning windows may qualify. It does not prove exclusive fullscreen, borderless styling or actual pixel visibility. Minimized, zero-size or wholly offscreen clients have `Unknown` geometry. `WindowFrame` placement uses the frame while coverage still uses the client area. Full-monitor geometry does not automatically hide the overlay as unsupported.

```cpp
options.targetWindow = targetHandle; // Caller-supplied native HWND integer.
options.topMost = false;
options.foregroundOnly = true;
meldra::hosting::Win32Overlay overlay(runtime, options);
overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
    const auto target = overlay.TargetState(); // Same sample used by built-in placement.
    if (!menuVisible)
        return meldra::hosting::Win32OverlaySurfaceState{0, 0, 0, 0, false};
    // Read target for diagnostics or a caller-specific policy; nullopt keeps every built-in rule.
    (void)target;
    return std::nullopt;
});
```

The built-in policy hides an invalid target or unavailable bounds. `hideWithTarget` handles visible style, minimization and known cloaking; unknown cloaking preserves existing behavior. `foregroundOnly=true` requires known foreground membership and hides on unknown. An explicit provider state overrides all of these rules, including visibility; returning `nullopt` keeps them. Observation does not enumerate processes, read target memory, inject DLLs, install hooks, rewrite the target window or switch its fullscreen mode. A destroyed target does not trigger a guessed replacement HWND.

Performance boundary: existing per-frame target queries are reused. Placement, visibility, providers and drawing share one sample; observation itself performs no heap allocations. `detectTargetState=true` additionally collects foreground membership and monitor geometry by default. Performance-sensitive callers can set this before construction:

```cpp
options.detectTargetState = false;
```

This still refreshes `valid/visible/minimized/cloaked/bounds` for following, hiding and restoring. `monitorBounds` is absent, `geometry=Unknown`, and `foreground` is queried only when `foregroundOnly=true`; otherwise it is absent. `WindowFrame` binding also skips the client-area measurement that is no longer needed. This disables additional detection rather than all target queries and does not resolve exclusive-fullscreen composition limitations.

No ETW/PresentMon, background thread, screen capture, GPU readback or per-frame z-order reshuffling is added. Each overlay instance samples independently without a global cross-instance cache; the getter copies a fixed-size value. Unchanged window geometry skips `SetWindowPos`, and unchanged backend dimensions skip swap-chain recreation. Rendering continues through the same RenderFrame/submitter pipeline. CPU-query cost and whole-frame GPU/Present cost are evaluated separately; zero performance impact in every environment is not promised.

An interactive overlay (`clickThrough=false`) receives input over the whole window by default. `SetInteractiveRegions(...)` takes physical client-pixel rectangles: only those regions participate in window hit testing and receive input; transparent pixels outside them pass directly to the target beneath. An empty list restores full-window interaction; zero-touch `clickThrough=true` overlays ignore the list. The host updates visible interactive rectangles per frame; the region also clips overlay drawing, so non-interactive decoration that must remain visible has to be included.

Region updates validate and build a candidate before calling Win32; only a successful OS application commits the cache. Nonpositive rectangles are ignored; an empty filtered list restores full-window interaction. Rectangle endpoints must fit the signed 27-bit Win32 region coordinate range. Invalid rectangles or OS creation/combination/application failures throw, retain the previous region and allow the same request to be retried. RAII owns each region until a successful call transfers it to the window.

To draw a non-interactive HUD (graphics, text, moving markers) alongside an interactive menu, use two same-thread `Win32Overlay` instances: a lower `clickThrough=true` HUD layer covers the target client area and draws with `Canvas`; an upper interactive layer keeps only the menu rectangle through `SetInteractiveRegions`. Both bind to the same `targetWindow`; creation order establishes a stable topmost order. **Each overlay owns its own platform/input binding, so give each a separate `meldra::Runtime`**: sharing one Runtime lets the HUD frame overwrite the menu's focus/pointer input and breaks buttons and dragging. Zero-touch HUD input always passes through, and the menu layer hits only inside its own region.

### Visibility and menu-toggle ownership

The overlay host does not interpret "is the function menu shown" and has no built-in `Insert` key: `DrawMenu` is an immediate, stateless call and the caller decides whether to execute it this frame. Menu visibility is business state; the demo toggles `menuVisible` on the `GetAsyncKeyState(VK_INSERT)` edge by default and allows `SceneOptions::toggleVirtualKey` / `--toggle-key` customization. While hidden, business can return a `visible=false` state from `SetStateProvider` to hide the interactive window while the HUD and host loop keep running. The shell may hide/restore an owned window automatically when its owner minimizes/restores; every frame rechecks `IsWindowVisible` while the provider reports hidden and calls `ShowWindow(SW_HIDE)` again, so business-hidden state wins over owner restoration. The library owns only window/surface visibility, not menu business state, so custom keys, settings, business conditions or an external input system never require changing the component library.

While hidden or minimized, Draw advances an empty frame through the same Runtime without invoking content, submitting GPU work or advancing Win32OverlayFrame::index. Entering suspension releases this window's mouse capture and uses the existing focus-loss path to cancel held input, pending fast clicks and text. Restoration accepts fresh input; business values and menu placement remain caller-owned. When presentation is unavailable, the host waits for messages for up to the remainder of 10 ms since this instance's previous Draw returned. If another layer or the caller already supplied that interval, no delay is added, so a hidden menu does not impose a second limit on a visible HUD. The caller must keep calling Draw/Pump on its layers; the host does not dispatch other windows' messages.

With a target and `topMost=false`, the overlay is created with `targetWindow` as its Win32 owner and placed directly above that owner; it never floats above unrelated normal windows. When another window fully covers the target, the overlay is covered with it, so HUD graphics cannot appear painted onto the covering window. When the target is activated or raised, its owned overlays stay above it; when it is minimized/hidden, the built-in policy hides them. `topMost=true` remains for independent floating HUDs without a target.

Geometry updates for multiple overlays or a moving target use `SWP_NOZORDER` and never re-rank the z-order; owned-window creation order gives a stable HUD-below-menu order. Clicking the target or transparent regions does not let the target cross its overlays and cause tearing.

## Screenshot and recording exclusion

`options.excludeFromCapture = true` applies the `WDA_EXCLUDEFROMCAPTURE` display affinity after window creation; `SetCaptureExclusion(true/false)` toggles it on the UI thread. Setting and reading it do not go through user32's `SetWindowDisplayAffinity` / `GetWindowDisplayAffinity`: on x64 the module reads the service numbers of `NtUserSetWindowDisplayAffinity` / `NtUserGetWindowDisplayAffinity` at runtime from the running build's `win32u.dll` stubs (never hard-coded) and issues them through its own syscall gate. The path is x64-only (other architectures fail at compile time); at run time a missing `win32u.dll` or export, an unrecognised stub shape (hooked or changed build), a service number outside the win32k range or a failed gate allocation makes `SetCaptureExclusion` return `false` with no silent fallback, and constructs with `excludeFromCapture=true` throw an exception naming the specific reason. `WDA_EXCLUDEFROMCAPTURE` does not paint the window region black: physical displays still show the overlay, while screenshots/recording that honor Windows display affinity omit this window and reveal the normal target pixels beneath.

The legacy `WDA_MONITOR` is not used because it turns the whole window region black in captures instead of producing "normal target, no overlay". If `excludeFromCapture=true` and the OS rejects the affinity, construction throws with the `GetLastError` text instead of silently degrading.

Real boundaries:

- Requires Windows 10 version 2004 (build 19041) or later; older systems reject `WDA_EXCLUDEFROMCAPTURE` and the requested option fails.
- Affects only Windows capture paths that honor `SetWindowDisplayAffinity`, such as Snipping Tool, Windows Graphics Capture, screen recorders using that interface and GDI screen capture. Hardware capture cards, cameras filming the screen, kernel/remote drivers or software ignoring the affinity are not controlled.
- It hides only this overlay window; it does not stop the target application from being captured or recorded, nor memory/DLL/window-content inspection.
- Some remote desktop, virtual display driver or restricted desktop sessions reject display affinity; `SetCaptureExclusion` returns `false` and the constructor option throws. Verify with the actual capture and recording tools used by the target.

## Internal path and performance boundary

The common window layer creates a `WS_POPUP` window with `WS_EX_NOREDIRECTIONBITMAP` and no GDI redirection surface. The linked target chooses the graphics backend:

- **D3D11 (default target):** hardware D3D11 device/immediate context + `CreateSwapChainForComposition` + DComp + `MeldraUI.Renderer.Dx11`.
- **D3D12 (`.D3D12` target):** `ID3D12Device` + direct command queue + composition swap chain (created from the queue) + RTV/SRV descriptor heaps + command lists/allocators + fence + `MeldraUI.Renderer.Dx12`. Each frame closes/executes the list, presents, signals the fence and reuses a slot only after its fence completes; Resize and destruction wait for in-flight GPU work.

Both backends share the module-private CompositionSurface for swap-chain description, DirectComposition target/visual binding, Resize and Present. Devices/queues, render targets and GPU synchronization remain backend-specific. Pixels follow the existing Runtime → RenderFrame → renderers::Dx11/Dx12 → NativeFrame pipeline, without a separate Canvas, font or texture uploader. The DX12 Fence event is an RAII member and closes even if later initialization fails; normal destruction waits for the GPU before releasing the renderer and its dependencies.

Both use `DXGI_FORMAT_B8G8R8A8_UNORM`, double buffering, `DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL`, `DXGI_ALPHA_MODE_PREMULTIPLIED`, clear to `(0, 0, 0, 0)` and `Present(1, 0)`. Size changes are recorded and applied before the next `Draw`; there is no CPU readback or GDI copy. D3D11 is the compatible default; D3D12 uses a hardware device only and has no WARP fallback.

## Known boundaries

- Ordinary external windows cannot guarantee stable coverage of true exclusive fullscreen. Fullscreen optimizations and independent flip also cannot be identified from window geometry alone. The snapshot reports no DXGI presentation mode and does not treat global notification state as target-specific exclusive state. Applications may integrate external diagnostics; the host contains no ETW implementation. Desktop, ordinary-window and borderless-fullscreen drawing use the existing window-composition path.
- D3D11 and D3D12 hardware backends are implemented; there is no automatic WARP fallback or device-loss recovery. `Draw` throws an exception carrying the HRESULT/Win32 error when creation, submission or Present fails, to be caught at the business run boundary.
- Without a target or external provider, position and size are a construction-time physical-pixel snapshot. Built-in target tracking reads the target's physical rect every frame; an external provider can fully replace geometry. Display-topology/DPI changes are reflected when target tracking, a provider or the caller updates state; window DPI, client area and time still come from per-frame platform snapshots.
- `clickThrough=false` exposes the full input path; with `draggable=true` the default floating gesture is `Alt + left-drag`, and a custom title region can call `BeginWindowDrag()`. Target-bound overlays leave HWND movement alone and product menu dragging stays inside the overlay.
- A mouse-driven target-bound menu should use `activateOnClick=false`: it never steals the target's active state, avoiding inactive-grey target captions. The host never rewrites the target's styles, owner, enabled state or messages; it only sets owner/extended styles on its own overlay windows.
- `SetInteractiveRegions` uses a window region for per-region hit testing: transparent pixels outside pass to the target, while the region also clips overlay drawing, so non-interactive decoration that must remain visible has to be included.
- Put non-interactive HUD in a separate `clickThrough=true` overlay instead of the interactive layer's window region; stable z-order across layers avoids flicker while dragging the target or clicking through.
- No waitable frame-latency object or tearing presentation is implemented; pacing is synchronised `Present(1, 0)`.

## Tests and viewing the result

- `MeldraUI.Hosting.Win32Overlay.TargetState.Tests` needs no D3D device. It covers native-window visibility, minimization, full-monitor and zero-width clients, mirrored coordinates, frame binding and owner-family membership, plus negative coordinates, edge/spanning geometry, unknown state and visibility policies. D3D11/D3D12 hosting regressions additionally check one snapshot, provider precedence, initially hidden targets, hidden-frame refresh and foreground policy.

- MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests needs no GPU: real Win32 region union/clear, coordinate rejection, retaining/retrying regions after OS failure, and event-handle cleanup during exception unwinding. Invalid HWND calls exercise OS failure without a production injection API.
- Both backend core tests cover hidden empty frames, queue consumption, held-input/capture cancellation, restoration, hidden-loop waiting and closing while hidden. Engine.InputLifecycle additionally checks native trickled click/key/text/wheel cancellation on focus loss and fresh input after restoration.

- `MeldraUI.Hosting.Win32Overlay.Tests`: core smoke covering invalid-dimension rejection, zero-touch and non-passthrough extended window styles, frame indices, four/two presented frames, `RequestClose` and `Pump` after close. It requires a Windows desktop GPU and DWM composition session.
- The same tests are also built as `MeldraUI.Hosting.Win32Overlay.D3D12.Tests` and `...D3D12.VioletE2E`, exercising the D3D12 device/queue/swap-chain/fence backend and real VioletUI menu E2E. Both cores cover built-in target following, minimize/hide, external provider precedence, `nullopt` fallback and state visibility.
- `MeldraUI.Hosting.Win32Overlay.VioletE2E`: runs `violet_ui::Context` and `DrawMenu` inside a real overlay with Text, Switch, Button, status text and a close button. It closes after six frames by default; pass milliseconds to keep the interactive window open, for example `MeldraUI.Hosting.Win32Overlay.VioletE2E.exe 30000` shows it for 30 seconds, and clicking `Close overlay` exits earlier.
- Core tests check the actual `GetWindowDisplayAffinity` value after `SetCaptureExclusion(true/false)` and `options.excludeFromCapture=true`; `VioletE2E.exe 30000 --exclude-capture` runs the E2E with exclusion enabled.
- Workspace build: `cmake --build build/overlay-verify --config Release --target MeldraUI.Hosting.Win32Overlay.Tests MeldraUI.Hosting.Win32Overlay.VioletE2E`, then run the two EXEs under `build/overlay-verify/bin/Release/`. Hosted CI does not assume a desktop GPU by default: `BuildRelease.ps1` excludes `Hosting.Win32Overlay*` unless `-IncludeHardwareTests` is passed.
- A persistent business integration sample lives in each product Skill's `assets/source-overlay/`; it is an interactive template that closes on `Close overlay` or Alt+F4.
