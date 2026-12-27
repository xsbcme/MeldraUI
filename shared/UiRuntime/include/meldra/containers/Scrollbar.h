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
