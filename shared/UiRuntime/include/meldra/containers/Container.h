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
