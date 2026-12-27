# Integrating VioletUI source

[中文](Integration.md) | **English**

VioletUI 0.15.0 provides an independent menu, controls and layout. Runtime owns the UI session and frames; customers own windows, devices, commands and Present. Ordinary integration includes no imgui.h and calls no native frame functions.

## Build

Use C++20 and CMake 3.24+. Delivered sources include the pinned engine and dependencies and build offline. Linking the product does not propagate Windows/DX/Vulkan headers, macros or libraries.

```cmake
add_subdirectory(path/to/package violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
# If this application's source contains Chinese literals under MSVC:
target_compile_options(MyApplication PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
```

In the development workspace disable MELDRA_UI_BUILD_DEMOS and BUILD_TESTING for UI-only usage. Enable MELDRA_UI_BUILD_SAMPLES to build VioletUI.Sample. Its samples/Frame.cpp uses public APIs and obtains a render frame without creating a GPU device.

## Minimal frame contract

The following is an integration fragment: metrics, deltaSeconds and forwarded system input come from your host. Initialize persistent objects once, then repeat only the frame block.

```cpp
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>

meldra::Runtime runtime;
violet_ui::Context ui(runtime);
violet_ui::MenuState menu;
bool enabled = true;
const violet_ui::Page pages[] = {{"general", "General", "Settings"}};

// Each frame, after forwarding input:
auto frame = runtime.BeginFrame({metrics, deltaSeconds});
violet_ui::DrawMenu(ui, "main", pages, menu, metrics,
    [&](auto& context, int) {
        violet_ui::Switch(context, "enabled", enabled);
    });
auto output = frame.End();
// Submit output using your renderer; the host then presents.
```

Before BeginFrame, feed runtime.Input(): Pointer uses client-area drawing pixels, Button uses 0..4, Wheel uses wheel deltas, Keyboard uses neutral Key, Text uses UTF-8 and Focus reports application focus. Forward all input; do not discard it based on previous-frame capture. Use output.hostEffects to decide whether host business input should continue, and to apply cursor/IME effects.

Use Runtime, Context and adapters on one UI thread. Runtime outlives them. Active frames from two Runtimes cannot overlap on the same thread. End executes once; FrameScope cancels an unfinished frame during exception unwinding. Catch exceptions at the host boundary. Do not reconstruct Context or MenuState every frame.

## Optional platform and renderers

Default source packages are UI only. --with-integrations adds Win32 and four official adapters; --with-demos also adds internal hosts. Exported root CMake adds the selected modules. A workspace host can add the corresponding integration subdirectories explicitly.

Link MeldraUI.Platform.Win32 plus the chosen MeldraUI.Renderer.Dx9/Dx11/Dx12/Vulkan target. This DX11 fragment borrows existing host objects:

```cpp
#include <meldra/platforms/Win32.h>
#include <meldra/renderers/Dx11.h>

meldra::platforms::Win32 platform(runtime, hwnd);
meldra::renderers::Dx11 renderer(device, commands);
// WndProc forwards platform.ProcessMessage(message, wParam, lParam).

auto info = platform.Frame();
auto frame = runtime.BeginFrame(info);
// DrawMenu(..., info.display, ...);
auto output = frame.End();
platform.Apply(output.hostEffects);
// Host binds the target and prepares commands before Render.
renderer.Render(output);
// Host presents and handles resize/device recovery.
```

DX9 borrows a device and supports Invalidate/Recreate. DX11 borrows device/context. DX12 receives device, queue, SRV heap, target format, frames-in-flight and descriptor callbacks; Render borrows a command list. Vulkan receives instance/device/queue, compatible render pass and image count; Render borrows a command buffer. Exact parameters are defined in each adapter's public header. Adapters do not create the host swapchain.

DX11/DX12 default to embedded precompiled bytecode and accept host-supplied program pairs. Vulkan supports an external descriptor pool, SPIR-V and per-instance function sources. See `integration/renderers/README.en.md` in packages with integration modules. Host queues, the optional library worker and shutdown draining are described in `integration/execution/README.en.md`.

Adapters consume neutral RenderFrame and privately reuse upstream submission code. A custom renderer can depend on UiCore, upload texture.pixels and submit vertex/index batches with clips and offsets. Indices are uint32; colors are straight-alpha RGBA8. Apply framebufferScale separately to target/clips. There is no borrowed native draw pointer or arbitrary GPU callback in the product API.

Before ResetResources, DX9 Invalidate/Recreate or renderer destruction, wait for related GPU use to finish. Reset dynamic image caches only at a safe synchronization point. Host scheduling and adapter framesInFlight constrain concurrent frames; demos do not implement a universal customer fence system.

## Optional standalone overlay static library

`--with-integrations` also delivers the `MeldraUI.Hosting.Win32Overlay` static library for business projects that want an independent transparent HUD. Projects that do not link it keep just the UI and Runtime dependency closure. It owns a top-level HWND, D3D11 device, DirectComposition swap chain and DX11 submitter, borrowing the caller's Runtime:

```cpp
#include <meldra/hosting/Win32Overlay.h>

meldra::hosting::Win32OverlayOptions options;
options.title = L"Inventory HUD";
options.x = 80;
options.y = 80;
options.width = 480;
options.height = 180;
meldra::hosting::Win32Overlay overlay(runtime, options); // runtime outlives the overlay
while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
    // Draw already owns the Runtime frame; submit this frame with frame.runtime and frame.display.
}))
{
}
```

The defaults are `topMost=true` and `clickThrough=true`: `WS_EX_NOREDIRECTIONBITMAP` removes the GDI redirection surface, the layered styles only handle cross-process pointer passthrough, and DWM composites the premultiplied-alpha swap chain. Zero width and height cover the primary monitor work area. `options.clickThrough=false` allows activation and input through the private Win32 binding; an empty callback still presents a transparent frame. `RequestClose()` may be called from another thread. The current backend is D3D11 hardware only, without automatic WARP fallback or device-loss recovery, and an ordinary top-level window cannot cover true exclusive fullscreen. See the [overlay host guide](../../../integration/hosting/Win32Overlay/README.en.md) for every option, synchronization rule and boundary.

## Units, fonts and images

Component sizes and Card sizeLU use 96-DPI LU. DrawLayout Rect is LU but its size argument is drawing pixels; convert with ui.Scale().Lu() before passing that size to Card. Canvas uses drawing pixels. System DPI preserves readable size; resolution affects space, not an extra scale multiplier.

Register a font outside a frame using runtime.AddFont(fontBytes, 15); memory is copied. Pass its FontHandle as the optional Context constructor argument. Chinese needs a font containing Chinese glyphs; VioletUI includes NotoSansSC and its OFL notice. Font/image handles belong to one Runtime.

```cpp
auto image = runtime.AddImage(width, height, rgbaBytes);
violet_ui::Avatar(ui, "avatar", "AB", {.texture = image});
runtime.UpdateImage(image, updatedBytes);
runtime.RemoveImage(image);
```

The host supplies CPU RGBA8 bytes. Old completed frames retain their texture versions after update/removal. Canvas/Drawing/ItemRef are valid only in their frame; RenderFrame owns mesh/texture snapshots and may outlive Runtime. Native GPU texture import is not implemented.

Custom drawings can live inside menu or Card content: `Painter()` draws in the current window and `Draw().ReservePx()` reserves layout space; use `BackgroundCanvas()` for the client-area background. Logo/menu icons have their own drawing slots. Primitive composition and `AddTriangles()` meshes share the existing submission path; Canvas does not automatically add clicking, dragging or focus. See the bundled [UiCore custom drawing](../../../shared/UiCore/README.en.md) and [UiRuntime](../../../shared/UiRuntime/README.en.md) for examples, units and extension boundaries.

Standalone controls run in a FrameScope and StyleScope, optionally composed with ContainerRuntime and WindowContainer/ChildContainer. They do not require DrawMenu. See [containers](../../../docs/Containers.en.md).

## Components, theme and overlays

IDs are separate from visible text; dynamic lists use stable business IDs. Callers retain business values. InputResult separates edit, submit and clear; buffers are writable and zero-terminated. Form configures layout/disabling, FormItem decorates a field without registering a global model. Measurement is pure and slots execute once.

ColorPicker edits inline without a completion button: dragging applies immediately; HEX/channel drafts validate on Enter or blur. ColorField composes a visible current-value field and popup; see [color parameters](Colors.en.md). Popover width includes padding; ContentWidth returns LU. Card/Dialog have fixed head/foot and separately scrolling bodies. Scrollbar defaults to 4 LU and hover visibility, with a stable internal 8 LU rail outside content; callers need no extra padding.

Message APIs may queue outside drawing on the UI thread; retain at most three newest entries. DrawMenu draws them once. Submit Dialog in the final menu overlay callback: it opens centered within the menu, can move and survives application focus loss. Modal input belongs to the Runtime, not independently to each menu. Pagination owns no data fetching and switches to simple mode when the full row does not fit.

GetTheme returns the current configuration; copy, edit and SetTheme outside that instance's StyleScopes on the UI thread. Applying after DrawMenu lets the next frame use the new configuration. See [components](Components.en.md), [theme](Theme.en.md), [messages/dialogs](Overlays.en.md) and [pagination](Pagination.en.md).

## Migration, layout and version

From 0.9: Context(font) becomes Context(runtime, fontHandle); RegisterFont becomes runtime.AddFont; native vectors/colors become Vec2/Color/Rgba8; native textures become AddImage/ImageHandle; Card dimensions become LU. Remove native context/NewFrame/Render calls and use FrameScope plus neutral drawing. Do not submit the same UI through two frame loops.

Advanced MELDRA_UI_IMGUI_TARGET reuse resolves CMake aliases and configures a matching source target for the private ABI. Arbitrary imported prebuilt cores are rejected. Symbol coexistence with any unrelated external ImGui binary is not guaranteed. This is unnecessary for normal integration.

The [box model](../../../docs/Box-Model.en.md) uses border-box constraints, Spec.box margin/border/padding and four Node.box rectangles. Measure returns outer occupancy; Arrange receives that occupancy. Migrate Spec.padding to Spec.box.padding and Node.rect to Node.box.border. Use LayoutAnchor::Border for already-positioned nested subtrees. Do not add a component's internal padding again externally.

GetBuildInfo in violet_ui/Version.h returns immutable version/revision/label, e.g. v0.15.0+3. The base comes from product.json; relevant source changes increment the build-directory revision, unchanged rebuilds do not. Configurations/backends share the count within that build directory; a new directory starts a new count. MenuOptions.footerText is borrowed for the call; empty hides it. The demo shows version and Build on two fixed sidebar-footer lines. Exported CMake generation needs no Python.

## Export

From the workspace:

```text
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.15.0
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.15.0-integrations --with-integrations
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.15.0-demos --with-demos
```

Outputs must not exist. Packages contain one product and its pinned closure, source-manifest.json and a verified ZIP; no workspace fallback or dependency download. Only the ImGui UI engine exists today. See [engine isolation](../../../docs/Engine-Isolation-Design.en.md) for replacing the UI engine versus graphics submission.
