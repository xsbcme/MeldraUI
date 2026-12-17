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
