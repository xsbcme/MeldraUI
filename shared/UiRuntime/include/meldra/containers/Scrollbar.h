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
// Size and metrics use LU. Width 0 fills available width; height must be positive.
// Content runs synchronously once, including when clipped. Bars overlay content;
// optional clearance for right/bottom content is the caller's layout decision.
// Colors fall back to the current scope palette; no product palette is referenced.
ScrollbarResult Scrollbar(ContainerRuntime &runtime, const char *id, geometry::Size size,
                          const display::ScaleContext &scale, const std::function<void()> &content,
                          const ScrollbarOptions &options = {});
} // namespace meldra::containers
