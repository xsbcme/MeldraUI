# UiCore

[中文](README.md) | **English**


Public target: `MeldraUI.UiCore`, depending on Layout. It provides neutral types, display, geometry, input and drawing data without creating windows/UI engine sessions or implementing product widgets.

## Public interfaces

| Header path | Content |
|---|---|
| `meldra/core/Types.h` | Vec2, Color, FontHandle/ImageHandle, ItemRef |
| `meldra/display/Display.h` | DisplayMetrics, ScaleContext |
| `meldra/geometry/Geometry.h` | Points, rectangles, constraints, transforms |
| `meldra/input/Input.h` | InputQueue, Key, HostEffects |
| `meldra/graphics/Canvas.h` | Current-frame shapes, text, images and meshes |
| `meldra/graphics/Drawing.h` | Content flow, reservation, text, ID/disabled helpers |
| `meldra/graphics/RenderFrame.h` | Owning meshes, batches, texture snapshots and host effects |

Link MeldraUI.UiCore after the workspace/source-package root defines it. To generate frames, link UiRuntime or a product public target; these already expose the necessary UiCore headers. internal/ contains implementation adapters, not client API.

## DPI and input

```cpp
#include <meldra/display/Display.h>
#include <meldra/input/Input.h>

float ContentWidthLU(const meldra::display::DisplayMetrics& systemMetrics)
{
    const meldra::display::ScaleContext scale(systemMetrics.dpi);
    return scale.Lu(systemMetrics.clientSizePx.x);
}

void QueuePointer(meldra::input::InputQueue& input, meldra::Vec2 clientPixels)
{
    input.Pointer(clientPixels);
    input.Button(0, true);
    input.Button(0, false);
}
```

DisplayMetrics must come from the host's current system window data: DPI, client pixels and work-area pixels. Store sizes in 96-DPI LU and convert once with ScaleContext. Do not additionally scale by screen resolution or repeatedly multiply an already scaled theme; reflow/scroll when space is insufficient. The input function above only illustrates queue operations. A real host forwards actual pointer transitions rather than generating clicks.

Forward input through Runtime.Input() before BeginFrame. Text is UTF-8 and its payload is owned by the queue. The platform handles focus, keys, modifiers, wheel, text and IME integration. After End, apply the capture intent, cursor and IME information from RenderFrame.hostEffects. Capture intent does not itself prevent the host from processing input.

InputQueue::Take() returns independently owned events. Take(destination) exchanges storage with a reusable caller buffer and discards its previous events while preserving event order and owned text. Runtime uses the reusable path internally; hosts continue to enqueue input before BeginFrame.

## Drawing and ownership

Runtime.Painter()/Draw() return current-frame Canvas/Drawing interfaces. Neither these nor ItemRef may be used across frames. Canvas positions, clipping and line widths use drawing pixels; Drawing APIs with Px suffixes also use drawing pixels. Layout/component dimensions normally use LU. framebufferScale maps to the physical framebuffer without changing menu logical dimensions a second time.

RenderFrame owns meshes, textures and hostEffects and may outlive later frames or Runtime destruction. DrawBatch specifies clipPx, image and vertex/index ranges. TextureSnapshot retains immutable CPU RGBA8 storage and a revision. A custom renderer must process meshes, indices, clipping and texture versions without inspecting engine-private objects.

FontHandle/ImageHandle belong to their Runtime; never cast GPU pointers into them. Font registration copies memory; images are registered/updated using CPU RGBA8. The host/submitter owns GPU uploads, caches, completion waits and disposal. Retaining an old CPU frame does not automatically wait for GPU cache disposal.

## Custom drawing

Canvas is the public custom-drawing entry point. Compose lines, circles, rectangles, gradients, text and images, or triangulate arbitrary shapes and submit them through `AddTriangles(image, vertices)`. Vertices contain drawing-pixel positions, UVs and colors. Custom content shares RenderFrame, texture snapshots and the official renderers with product components; no second render loop is required.

| Location | Entry point and layout |
|---|---|
| Content inside the current menu, Card or other container | `runtime.Painter()` inherits the current window's drawing clip; reserve flow space with `runtime.Draw().ReservePx()` |
| Client-area background | `runtime.BackgroundCanvas()` stays below all UI windows without reserving layout or creating input items |
| Local decoration above scrolling content | `ScrollArea::PaintOverlay()` clips to its region without extending content dimensions |

Run this fragment inside container content during an active Runtime frame. Obtain `scale` from the current window DPI and provide sufficient container space:

```cpp
auto flow = runtime.Draw();
const auto origin = flow.CursorPx();
const auto size = scale.Px(120, 40);
flow.ReservePx(size);
auto canvas = runtime.Painter();
canvas.AddRectFilled(origin, {origin.x + size.x, origin.y + size.y},
                     meldra::Rgba8(80, 90, 160), scale.Px(6));
canvas.AddText({origin.x + scale.Px(8), origin.y + scale.Px(8)},
               meldra::Rgba8(255, 255, 255), "Custom drawing");
```

Canvas does not advance layout or automatically provide buttons, dragging, focus or input capture. New interactive widgets must reuse the owning engine's interaction mechanisms. Public drawing callbacks are not a general interactive-widget extension API; do not build a competing input stack. Balance `PushClipRect` / `PopClipRect`; their drawing clip alone does not establish interaction clipping.

Canvas/Drawing last only their frame. Existing interfaces do not provide client-defined shaders, native GPU command callbacks or GPU texture import. Consuming the full RenderFrame with a custom renderer is a separate integration path. See [UiRuntime](../UiRuntime/README.en.md) for the frame entry points and background-canvas contract.

## Reading and validation

See [UiRuntime](../UiRuntime/README.en.md) and a product Frame.cpp for a runnable flow, and the [architecture](../../docs/Architecture.en.md) for platform/renderer integration. Backend choice does not change the public component API.

Actual input/resource session regressions live in engine and UiRuntime tests rather than entirely in UiCore. Use ctest --preset release -N to inspect current full-workspace tests. Source packages may omit internal tests. Source isolation alone does not establish validation on every platform/driver.
