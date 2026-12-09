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
