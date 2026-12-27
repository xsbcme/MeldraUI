# UiRuntime

[中文](README.md) | **English**


Public target: `MeldraUI.UiRuntime`, publicly exposing UiCore. Runtime owns the UI session, input, resources and frames; the application owns system windows, graphics devices, swap chains and Present. The current implementation is engines/ImGui; public client interfaces contain no native UI types.

## Entry points and responsibilities

| Header path | Capability |
|---|---|
| `meldra/runtime/Runtime.h` | Runtime, FrameInfo, FrameScope, clipboard platform services |
| `meldra/containers/Container.h` | ContainerRuntime, Placement, WindowContainer, ChildContainer, pure MeasureChildSize |
| `meldra/containers/ScrollArea.h` | Nonvisual clipping/scrolling, metrics, low-level bar interaction |
| `meldra/containers/Scrollbar.h` | Reserved-rail scrollbars, color options and pure MeasureScrollbarContent |
| `meldra/layout/AutoResizer.h` | Synchronous available LU size at the current call location |
| `meldra/layout/DrawLayout.h` | Drawing allocated layout rectangles |
| `meldra/overlays/` | FloatingContainer, DialogContainer, OverlayContainer mechanisms |

Link MeldraUI.UiRuntime after the workspace/source-package root defines it. Product users can link the product public target directly. Engine and private capability protocols under internal/meldra/detail are implementation dependencies, not client API.

## Minimal program without a device

```cpp
#include <meldra/containers/Scrollbar.h>
#include <meldra/layout/AutoResizer.h>
#include <meldra/runtime/Runtime.h>

int main()
{
    meldra::Runtime runtime;
    meldra::containers::ContainerRuntime containers(runtime);
    meldra::containers::Placement placement;
    meldra::FrameInfo info{{96, {1280, 800}, {1920, 1080}}};
    meldra::display::ScaleContext scale(info.display.dpi);
    auto frame = runtime.BeginFrame(info);
    {
        meldra::containers::WindowContainer window(containers, "root", placement,
            {.preferred = {640, 480}, .movable = true, .resizable = true},
            meldra::containers::Surface::FromDisplay(info.display, {0, 0}));
        if (window)
        {
            meldra::layout::AutoResizer(scale, [&](meldra::geometry::Size available) {
                if (available.width <= 0 || available.height <= 0)
                    return;
                meldra::containers::Scrollbar(containers, "content", available, scale, [&] {
                    runtime.Draw().Text("Caller-owned content");
                });
            });
        }
    }
    const auto output = frame.End();
    return output.VertexCount() ? 0 : 1;
}
```

This program generates CPU render data without displaying a window. Exit every RAII container before ending the frame. A real platform updates FrameInfo from current system DPI/dimensions, forwards input and submits RenderFrame. Fixed DisplayMetrics above serve only the device-free example. The default font does not imply Chinese glyph coverage.

## Lifetimes and containers

BindPlatformServices returns a movable binding owning host clipboard callbacks; the engine retains only
revocable forwarding functions. Reset, destruction, and move assignment revoke on any thread or inside a
frame without native context access. Revocation waits for active callbacks and allows self-revocation.
Older bindings cannot clear replacements. Serialize access to the binding object itself. Captured
resources are released on the revoking thread; the host schedules release requiring thread affinity.
Unscoped SetPlatformServices callbacks remain owned by Runtime until replacement or destruction;
callback exceptions propagate to the UI call boundary.

Create Runtime first and destroy it last; use dependent Context/ContainerRuntime instances within that lifetime. Access is serial on the UI thread without overlapping two active Runtime frames on one thread. FrameScope cancels unfinished/exceptional frames; End runs once.

The caller retains Placement position and LU size across frames. Reset reinitializes placement by the normal rules. movable/resizable are independent switches. The root moves as a whole while child controls retain their own interactions. Window/Child provide no product background, border, title or resize decorations. A Child may nest but does not independently move or reorder siblings.

Snapshots hold current-frame geometry. Events notify synchronously from target to parent; no callback is retained. This is not a DOM raw-input capture/bubbling bus, and Stop cannot undo an accepted control action.

## Size detection and scrolling

AutoResizer synchronously reports available LU at its call location without a window, ID, observer or footprint. It is not an asynchronous ResizeObserver and does not measure the content subsequently drawn by its callback. Each invocation calls the callback once.
Inside a `DrawLayout` child callback, available size and new lines follow the child border box. Nested layouts apply their own padding once. This local flow does not clip oversized controls.

Scrollbar defaults to vertical, 4 LU thickness, 2 LU inset and a 24 LU minimum thumb. Bars use a separate reserved rail outside the safe content viewport. They paint only for actual overflow on region/descendant hover and stay visible while dragging. Products supply raw RGBA colors; shared drawing applies Alpha once. ScrollbarOptions controls axes, visibility and dimensions. Width 0 fills available width; height must be positive. Each enabled axis reserves thickness + 2 * inset LU (8 LU by default). Available content size and Metrics.viewport exclude the rails from the first frame and remain stable across overflow/visibility changes. No caller padding is needed.

MeasureChildSize resolves an explicit LU allocation to the current engine's effective pixel-rounded extent; MeasureScrollbarContent also deducts scrollbar rails to obtain the body viewport. Neither reads a session, cursor or available space, or creates containers; zero stays zero. Use actual viewport width for wrapping measurements without deducting padding or rails again.

ScrollMetrics viewport/content/offset/maximum use LU; ScrollbarGeometry uses drawing/input pixels. Query current metrics after content. Submit Bar at most once per axis per frame; declare changed hit geometry with PrepareBar before content. Initial overflow hit regions use the previous completed frame and metrics update after submission. ScrollTo applies on the next entry. PaintOverlay only borrows a locally clipped noninteractive layer without extending content or covering unrelated windows.

The library uses the native scroll state for wheel input, nested edge handoff, wheel input over rails, drag capture and DPI conversion. Standard platform adapters forward system wheel events. A custom host only feeds Runtime.Input().Wheel; individual scrolling containers need no event handlers.

## Overlays and validation

Mechanisms paint no product bubble, backdrop, title or buttons. Nonmodal popover-style floats close on focus loss. Dialogs cancel dragging but remain open. A product Dialog is composed in the menu overlay callback; input modality belongs to Runtime, without an independent modal stack for each menu in the same Runtime.

Use ctest --preset release -N in the full workspace for current test names. ContainerTests/ScrollAreaTests use restricted native bridging for real input, nesting, scrolling, clipping, DPI, exceptions and teardown. Source packages may omit internal tests. See [containers](../../docs/Containers.en.md) and [architecture](../../docs/Architecture.en.md).

## Custom drawing and background canvas

Call `Runtime::BackgroundCanvas()` inside an active frame to draw in client-area drawing pixels. It creates no input items and stays below all UI windows and floats regardless of submission order. `Painter()` draws in the current window. Canvases last only their frame; fonts and images belong to that Runtime. Convert theme LU positions and line widths once using the current DPI.

Inside menu, Card or nonvisual-container content, compose custom graphics through `Painter()`: obtain the drawing origin with `Draw().CursorPx()`, then reserve flow space with `ReservePx()`. Canvas does not advance layout or add interaction. See [UiCore custom drawing](../UiCore/README.en.md) for capabilities, a local drawing example and GPU extension boundaries.

`Canvas::MeasureText` returns text-layout dimensions in pixels. Measurement and `AddText` must use the same font handle, pixel size, text range and wrap width. An empty font handle and zero size select the current default font and size. Measure text and desired padding before drawing its background and text. Empty text has zero dimensions; measurement and drawing are valid only in the current frame.
