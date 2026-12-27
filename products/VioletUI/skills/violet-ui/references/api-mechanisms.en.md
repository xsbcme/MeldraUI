# VioletUI 0.16.0 · Shared layout, containers and scrolling

[中文](api-mechanisms.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Row/Column/Box measure pure geometry. Node.measure may run repeatedly: never draw widgets or change business values. DrawLayout interaction slots execute once.
- width/height describe border-box sizes, with external margin and gap between visible direct children. DrawLayout supplies LU Rect and drawing-pixel sizeScreen; use Border for positioned nested children.
- AutoResizer synchronously reports current available LU space, rather than observing a DOM. WindowContainer movement/resizing are independent; callers persist Placement.
- ScrollArea handles clipping/scrolling; Scrollbar allocates safe content viewports and separate rails and paints shared bars with product colors. Nonvisual mechanisms do not paint Cards, titles, backdrops or product surfaces.
- The library routes wheel input to the container under the pointer and hands it to a scrollable ancestor at a nested boundary. Business code needs no per-container wheel handler or scroll-offset state. The standard Win32 adapter forwards pointer and wheel input; custom hosts must forward both through Runtime.Input().Pointer/Wheel before BeginFrame.
- Scrollbar stably reserves thickness + 2 * inset LU per enabled axis (8 LU by default). Content availability, clipping and hit testing exclude the rails; use the available width without additional scrollbar compensation. Low-level ScrollArea overlay use requires explicit content avoidance.
- Grid purely composes Row/Column: Rows stretch within each row and left-align partial rows; Masonry assigns source items to the shortest column, leftmost on ties. Content width, minimumColumnWidth, maximumColumns and gap choose columns; rebuild after width/content changes. MeasureScrollbarContent purely measures the rail-safe viewport, including the engine minimum in tiny allocations.

## meldra/layout/BoxModel.h

```cpp
#pragma once

namespace meldra::layout
{
struct Size
{
    float width = 0, height = 0;
};
struct Rect
{
    float x = 0, y = 0, width = 0, height = 0;
};
struct Insets
{
    float left = 0, top = 0, right = 0, bottom = 0;
    static Insets Uniform(float value)
    {
        return {value, value, value, value};
    }
    float Horizontal() const
    {
        return left + right;
    }
    float Vertical() const
    {
        return top + bottom;
    }
};
// All edges are nonnegative LU. Border is reserved geometry; products own its visual appearance.
// Width/height and min/max always describe the border box. Margin is additional outer occupation.
struct BoxModel
{
    Insets margin, border, padding;
};
struct BoxRects
{
    Rect margin, border, padding, content;
};
// Pure geometry. Insets saturate within the supplied bounds; never produce negative extents.
// Invalid/nonfinite bounds or edges throw. ResolveBox receives the allocated MARGIN box.
Rect Inset(Rect bounds, Insets edges);
void Validate(const BoxModel &model);
BoxRects ResolveBox(Rect marginBounds, const BoxModel &model);
} // namespace meldra::layout
```

## meldra/layout/Layout.h

```cpp
#pragma once
#include <functional>
#include <limits>
#include <meldra/layout/BoxModel.h>
#include <optional>
#include <vector>

namespace meldra::layout
{
enum class Kind
{
    Leaf,
    Row,
    Column,
    Box
};
enum class Sizing
{
    Auto,
    Fixed,
    Fill
};
enum class Align
{
    Start,
    Center,
    End,
    Stretch
};
enum class Justify
{
    Start,
    Center,
    End,
    SpaceBetween
};
struct Dimension
{
    Sizing sizing = Sizing::Auto;
    float value = 0;
    float min = 0;
    float max = std::numeric_limits<float>::infinity();
    float shrink = 1;
    static Dimension Fixed(float value)
    {
        return {Sizing::Fixed, value};
    }
    // value is grow weight; preferred size supplies the basis.
    static Dimension Fill(float weight = 1, float min = 0)
    {
        return {Sizing::Fill, weight, min};
    }
};
struct Spec
{
    Dimension width, height;
    BoxModel box;
    float gap = 0;
    bool wrap = false;
    Align align = Align::Stretch;
    std::optional<Align> alignSelf;
    Justify justify = Justify::Start;
};
struct Node
{
    Kind kind = Kind::Leaf;
    Spec spec;
    Size preferred; // Natural CONTENT size; fixed dimensions describe the border box instead.
    bool visible = true;
    // Leaf-only pure measurement of CONTENT at the supplied content width, all in LU.
    // May run multiple times for flex/wrap; never submit controls or modify business state here.
    // Identical content-width queries may be reused within one Measure/Arrange operation.
    std::function<Size(float)> measure;
    std::vector<Node> children;
    BoxRects box;
    bool overflow = false;
};
// Available width and returned size include margin. Measurement never submits real content.
Size Measure(const Node &node, float availableWidth);
// Bounds allocate the margin box. Minimum border sizes survive flex shrink; inspect root.overflow.
void Arrange(Node &node, Rect bounds);
Node Row(std::vector<Node> children, Spec spec = {});
Node Column(std::vector<Node> children, Spec spec = {});
Node Box(Node child, Spec spec = {});
Node Spacer(float length, bool horizontal = true);
Node FlexibleSpacer(float weight = 1, bool horizontal = true);
} // namespace meldra::layout
```

## meldra/layout/Grid.h

```cpp
#pragma once
#include <cstddef>
#include <meldra/layout/Layout.h>

namespace meldra::layout
{
enum class GridMode
{
    Rows,   // Equal height within each row; an incomplete row stays left aligned.
    Masonry // Source-order assignment to the shortest column; ties choose the leftmost.
};
struct GridOptions
{
    float minimumColumnWidth = 280;
    std::size_t maximumColumns = 0; // Zero means no limit. Narrow space still gets one column.
    float gap = 16;
    GridMode mode = GridMode::Rows;
    BoxModel box;
};
struct GridLayout
{
    Node root;
    // root.children are rows or columns; their children map to original item indices.
    std::vector<std::vector<std::size_t>> indices;
    std::size_t columns = 0;
};
// Pure composition of Row/Column and the existing box model, measured and arranged at natural height.
// Rebuild for a different width/content. Width includes the grid's margin; hidden items leave no slot.
// Grid controls cell width, preserving item boxes and min/max constraints. Measurements may repeat.
GridLayout Grid(std::vector<Node> items, float availableWidth, const GridOptions &options = {});
} // namespace meldra::layout
```

## meldra/containers/Container.h

```cpp
#pragma once
#include <cstdint>
#include <functional>
#include <meldra/display/Display.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
#include <span>

namespace meldra::containers
{
using ContainerId = std::uint32_t;

// Pure effective border extent for an explicitly allocated child, in LU. Positive sizes use the
// engine's pixel rounding/minimum; zero remains zero here (it never reads native fill/available space).
// Does not apply padding or submit a container. Useful before width-dependent content measurement.
geometry::Size MeasureChildSize(geometry::Size allocated, const display::ScaleContext &scale);

struct Surface
{
    geometry::Rect available;
    geometry::Transform toScreen;
    static Surface FromDisplay(const display::DisplayMetrics &metrics, Vec2 viewportOrigin);
};

// Caller-owned, logical coordinates relative to the surface. Resetting initializes at center again.
struct Placement
{
    geometry::Point position;
    bool initialized = false;
    // Zero size uses WindowSpec.preferred. Actual logical size is written back after Begin.
    geometry::Size size;
    void Reset()
    {
        initialized = false;
        size = {};
    }
};

struct WindowSpec
{
    geometry::Size preferred;
    bool movable = true;
    bool resizable = false;
    geometry::Size minimum{1, 1};
    geometry::Size maximum{1000000, 1000000};
    bool scrollWithWheel = true;
};

struct ContainerGeometry
{
    geometry::Transform localToScreen;
    // Includes native padding and scrolling exactly once. This is the content origin at Begin.
    geometry::Transform contentToScreen;
    geometry::Rect visibleScreen;
    geometry::Size size;
};

struct ContainerSnapshot
{
    ContainerId id = 0, parent = 0, root = 0;
    ContainerGeometry geometry;
    bool contentVisible = false;
};

enum class EventType
{
    DragStarted,
    DragMoved,
    DragEnded,
    DragCancelled
};
enum class CancelReason
{
    None,
    FocusLost,
    Disappeared,
    DisplayChanged,
    Disabled,
    Interrupted,
    PlacementChanged
};
struct ContainerEvent
{
    EventType type;
    ContainerId target = 0, source = 0;
    geometry::Point position, delta;
    CancelReason reason = CancelReason::None;
};
enum class EventReply
{
    Continue,
    Stop
};
using EventHandler = std::function<EventReply(ContainerId receiver, const ContainerEvent &event)>;

struct ChildOptions
{
    bool padding = false;
    bool horizontalScroll = false;
    bool showNativeScrollbar = true;
    bool scrollWithWheel = true;
};

class WindowContainer;
class ChildContainer;

// Borrows a Runtime. Construct after it and destroy before it.
// No platform/backend, widgets, business data, frame ownership or saved settings live here.
class ContainerRuntime
{
  public:
    explicit ContainerRuntime(Runtime &runtime);
    ~ContainerRuntime();
    ContainerRuntime(const ContainerRuntime &) = delete;
    ContainerRuntime &operator=(const ContainerRuntime &) = delete;

    // Current-frame semantic events. Read after the relevant draw, or FrameScope::End for end/cancel.
    // The view expires at the next BeginFrame, mechanism destruction, or another emitted event.
    std::span<const ContainerEvent> Events() const;
    // Synchronous target-to-parent notifications. No handler is retained; Stop only stops this route.
    // Dispatch copies the route first, and never cancels an already accepted native widget action.
    void Dispatch(const ContainerEvent &event, const EventHandler &handler) const;
    bool IsDragging(ContainerId target) const;
    bool IsResizing(ContainerId target) const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    ContainerSnapshot BeginWindow(const char *id, Placement &placement, const WindowSpec &spec,
                                  const Surface &surface);
    ContainerSnapshot BeginChild(const char *id, geometry::Size size, ChildOptions options,
                                 const display::ScaleContext *externalScale = nullptr);
    void EndWindow(ContainerId id);
    void EndChild(ContainerId id);
    friend class WindowContainer;
    friend class ChildContainer;
    friend class ScrollArea;
    Runtime &Owner() const;
};

// The whole native container is movable, subject to child-item ownership. No drag handle is required.
class WindowContainer
{
  public:
    WindowContainer(ContainerRuntime &runtime, const char *id, Placement &placement, const WindowSpec &spec,
                    const Surface &surface);
    ~WindowContainer();
    WindowContainer(const WindowContainer &) = delete;
    WindowContainer &operator=(const WindowContainer &) = delete;
    explicit operator bool() const
    {
        return snapshot_.contentVisible;
    }
    const ContainerSnapshot &Snapshot() const
    {
        return snapshot_;
    }

  private:
    ContainerRuntime &runtime_;
    ContainerSnapshot snapshot_;
};

// A nested native content/scroll container. It inherits the root's scale and move ownership.
// It does not move independently or reorder siblings. Even when clipped, EndChild is automatic.
class ChildContainer
{
  public:
    ChildContainer(ContainerRuntime &runtime, const char *id, geometry::Size size, ChildOptions options = {});
    // Explicit scale permits use inside a caller-owned native window with no registered root.
    // Existing registered parents retain their scale (must match). Native host movement stays host-owned.
    ChildContainer(ContainerRuntime &runtime, const char *id, geometry::Size size,
                   const display::ScaleContext &externalScale, ChildOptions options = {});
    ~ChildContainer();
    ChildContainer(const ChildContainer &) = delete;
    ChildContainer &operator=(const ChildContainer &) = delete;
    explicit operator bool() const
    {
        return snapshot_.contentVisible;
    }
    const ContainerSnapshot &Snapshot() const
    {
        return snapshot_;
    }

  private:
    ContainerRuntime &runtime_;
    ContainerSnapshot snapshot_;
};
} // namespace meldra::containers
```

## meldra/containers/ScrollArea.h

```cpp
#pragma once
#include <functional>
#include <meldra/containers/Container.h>
#include <meldra/graphics/Canvas.h>

namespace meldra::containers
{
enum class ScrollAxis
{
    Horizontal,
    Vertical
};
struct ScrollMetrics
{
    geometry::Size viewport, content;
    geometry::Point offset, maximum;
};
struct ScrollbarGeometry
{
    // Screen drawing/input pixels (not framebuffer pixels).
    geometry::Rect track, thumb;
    bool visible = false, hovered = false, held = false;
};
struct ScrollAreaOptions
{
    bool horizontal = false;
    bool vertical = true;
};

// Unstyled native child. Padding belongs to the caller; bars overlay, never consume a gutter.
// Use Scrollbar for the default safe content viewport with internally reserved rails.
// Scope methods require this child to be current in the borrowed context. Drawing is optional
// when Snapshot().contentVisible is false; destruction always balances the native child.
class ScrollArea
{
  public:
    ScrollArea(ContainerRuntime &runtime, const char *id, geometry::Size sizeLU,
               const display::ScaleContext &scale, ScrollAreaOptions options = {});
    ~ScrollArea();
    ScrollArea(const ScrollArea &) = delete;
    ScrollArea &operator=(const ScrollArea &) = delete;
    const ContainerSnapshot &Snapshot() const;
    // Read-only LU query; content is the extent submitted so far (possibly empty before drawing).
    // Clipped/skipped children retain their last completed extent. Native ItemSize excludes trailing
    // ItemSpacing from CursorMaxPos: it must not be subtracted again here.
    ScrollMetrics Metrics() const;
    // Call once per axis AFTER content. Native interaction only; no drawing or layout occupation.
    ScrollbarGeometry Bar(ScrollAxis axis, float thicknessLU = 6, float insetLU = 2,
                          float minimumThumbLU = 24);
    // For custom/dynamically changed geometry, call before content using the same Bar parameters.
    // Defaults and the previous frame's Bar parameters are reserved automatically at Begin.
    // Like native scrollbars, pre-content hit reservation uses the last completed content extent.
    void PrepareBar(ScrollAxis axis, float thicknessLU = 6, float insetLU = 2, float minimumThumbLU = 24);
    // Native pending scroll target only. Applied/clamped at the next native Begin.
    void ScrollTo(geometry::Point logicalOffset);
    // Drawing only, after content: a clipped, input-transparent local layer above descendants.
    // Does not occupy layout or cover foreign windows/popups. Callback must not submit items.
    void PaintOverlay(const std::function<void(graphics::Canvas &)> &paint);

  private:
    ChildContainer child_;
    ContainerSnapshot snapshot_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
    float scale_;
};
} // namespace meldra::containers
```

## meldra/containers/Scrollbar.h

```cpp
#pragma once
#include <functional>
#include <meldra/containers/ScrollArea.h>
#include <optional>

namespace meldra::containers
{
enum class ScrollbarVisibility
{
    Hover,
    Always
};
struct ScrollbarOptions
{
    bool horizontal = false;
    bool vertical = true;
    float thickness = 4;
    float inset = 2;
    float minimumThumb = 24;
    // Hover includes descendant content; a held thumb remains shown outside the area.
    ScrollbarVisibility visibility = ScrollbarVisibility::Hover;
    // Unscaled RGBA palette values; ancestor alpha is applied once by the shared renderer.
    std::optional<Color> trackColor, thumbColor, hoveredColor, activeColor;
};
struct ScrollbarResult
{
    ScrollMetrics metrics;
    ScrollbarGeometry horizontal, vertical;
    // Geometry.visible reports overflow; these report this frame's actual painting.
    bool horizontalShown = false, verticalShown = false;
};
// Pure LU viewport size for an allocated shell. Does not read a session/cursor or submit content.
// Includes the engine's minimum child extent in tiny allocations; size may be zero on either axis.
geometry::Size MeasureScrollbarContent(geometry::Size size, const display::ScaleContext &scale,
                                       const ScrollbarOptions &options = {});
// Size and metrics use LU. Width 0 fills available width; height must be positive.
// Content runs synchronously once, including when clipped. Each enabled axis reserves a stable
// rail of thickness + 2 * inset LU outside the content viewport, even without overflow or hover.
// Available content size and metrics exclude those rails; callers need no scrollbar padding.
// Allocations too small for a rail beside content are clipped and omit that rail.
// Colors fall back to the current scope palette; no product palette is referenced.
ScrollbarResult Scrollbar(ContainerRuntime &runtime, const char *id, geometry::Size size,
                          const display::ScaleContext &scale, const std::function<void()> &content,
                          const ScrollbarOptions &options = {});
} // namespace meldra::containers
```

## meldra/layout/AutoResizer.h

```cpp
#pragma once
#include <functional>
#include <meldra/display/Display.h>
#include <meldra/geometry/Geometry.h>

namespace meldra::layout
{
// Synchronously delivers the caller's current available size in LU once per invocation/frame.
// This measures the caller location, not the callback's subsequently drawn content. No native
// window, ID, item, observer, or layout space is added. An empty callback is a no-op.
void AutoResizer(const display::ScaleContext &scale, const std::function<void(geometry::Size)> &content);
} // namespace meldra::layout
```

## meldra/layout/DrawLayout.h

```cpp
#pragma once
#include <functional>
#include <meldra/display/Display.h>
#include <meldra/layout/Layout.h>

namespace meldra::layout
{
using DrawChild = std::function<void(size_t index, const Rect &arranged, Vec2 sizeScreen)>;
enum class LayoutAnchor
{
    Margin, // Standalone root: cursor is the outer allocation, including its margins.
    Border  // Nested child: parent callback has already positioned its border box.
};
// Positions each callback at its child's border box and supplies the border extent in pixels.
// Available space and line starts are local to that allocation until the callback returns.
// Pure box geometry creates no window, clip or input item. Contents submit real controls once.
// Use Border when recursively drawing an already positioned child; margins are then counted once.
// Reserves only the selected root box after drawing; callbacks may throw without leaking a scope.
void DrawLayout(const display::ScaleContext &scale, Node &root, const DrawChild &drawChild,
                LayoutAnchor anchor = LayoutAnchor::Margin);
} // namespace meldra::layout
```

## meldra/overlays/DialogContainer.h

```cpp
#pragma once
#include <meldra/containers/Container.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace meldra::overlays
{
struct DialogOptions
{
    geometry::Size size{480, 320}; // LU; reduced to the owning surface if necessary.
    bool movable = true;
    bool closeOnEscape = true;
};
class DialogContainer;
class DialogRuntime
{
  public:
    explicit DialogRuntime(Runtime &runtime);
    ~DialogRuntime();
    DialogRuntime(const DialogRuntime &) = delete;
    DialogRuntime &operator=(const DialogRuntime &) = delete;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend class DialogContainer;
};
// Unstyled modal popup. Native input/focus/popup stack; no background, dimming or decorations.
// open and placement are borrowed only for this scope. First open centers; dragging stays bounded.
// Application focus loss cancels dragging and preserves the modal's open state and placement.
// Input modality covers the owning UI Runtime; geometry belongs to the supplied surface.
class DialogContainer
{
  public:
    DialogContainer(DialogRuntime &, const char *id, bool &open, containers::Placement &placement,
                    geometry::Rect boundsScreen, const display::ScaleContext &, const DialogOptions & = {});
    ~DialogContainer();
    DialogContainer(const DialogContainer &) = delete;
    DialogContainer &operator=(const DialogContainer &) = delete;
    explicit operator bool() const
    {
        return begun_;
    }
    void Close();
    const containers::ContainerSnapshot &Snapshot() const
    {
        return snapshot_;
    }

  private:
    DialogRuntime *runtime_;
    bool *open_;
    std::uint32_t id_ = 0;
    bool begun_ = false;
    containers::ContainerSnapshot snapshot_;
};
} // namespace meldra::overlays
```

## meldra/overlays/FloatingContainer.h

```cpp
#pragma once
#include <meldra/display/Display.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/runtime/Runtime.h>
#include <memory>

namespace meldra::overlays
{
enum class Side
{
    Top,
    Right,
    Bottom,
    Left
};
enum class Alignment
{
    Start,
    Center,
    End
};
// Screen-coordinate snapshot of the last submitted native item. Capture in the reference's window.
struct Anchor
{
    geometry::Rect rectScreen, workAreaScreen;
    std::uint32_t viewport = 0;
    bool visible = false, enabled = false;
};
Anchor CaptureAnchor();

struct FloatingOptions
{
    Side side = Side::Bottom;
    Alignment alignment = Alignment::Start;
    float width = 280, maxHeight = 480; // Outer dimensions in LU; height fits content up to maxHeight.
    float gap = 0, boundaryPadding = 0;
};
class FloatingContainer;
// Borrows a Runtime. Owns submission tracking; the selected engine owns popup/input state.
// Omitted anchors/owners close at EndFrame; disabled, clipped and unfocused anchors close immediately.
class FloatingRuntime
{
  public:
    explicit FloatingRuntime(Runtime &runtime);
    ~FloatingRuntime();
    FloatingRuntime(const FloatingRuntime &) = delete;
    FloatingRuntime &operator=(const FloatingRuntime &) = delete;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend class FloatingContainer;
};

// Out-of-flow, nonmodal native popup with no background, border or resize/move decoration.
// Inherits caller padding/content styles. Native auto-fit may need its hidden initial sizing frame;
// content is submitted once per frame, never invoked again for measurement.
class FloatingContainer
{
  public:
    FloatingContainer(FloatingRuntime &runtime, const char *id, const Anchor &anchor, bool activate,
                      const display::ScaleContext &scale, const FloatingOptions &options = {});
    ~FloatingContainer();
    FloatingContainer(const FloatingContainer &) = delete;
    FloatingContainer &operator=(const FloatingContainer &) = delete;
    explicit operator bool() const
    {
        return begun_;
    }
    // Safe during this scope, even after a nested popup has been submitted. Closes this and descendants.
    void Close();
    bool IsOpen() const;

  private:
    std::uint32_t id_ = 0;
    bool begun_ = false;
};
} // namespace meldra::overlays
```

## meldra/overlays/OverlayContainer.h

```cpp
#pragma once
#include <meldra/geometry/Geometry.h>
namespace meldra::overlays
{
// Unstyled out-of-flow window placed above its owning root's descendants and below unrelated
// windows already above that root. It never takes focus, moves or changes the owner's layout.
class OverlayContainer
{
  public:
    OverlayContainer(const char *id, geometry::Rect boundsScreen, bool interactive = false);
    ~OverlayContainer();
    OverlayContainer(const OverlayContainer &) = delete;
    OverlayContainer &operator=(const OverlayContainer &) = delete;
    explicit operator bool() const
    {
        return visible_;
    }

  private:
    bool visible_;
};
} // namespace meldra::overlays
```
