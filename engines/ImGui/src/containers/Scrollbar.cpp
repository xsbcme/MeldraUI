#include "ImGuiBridge.h"
#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <meldra/containers/Scrollbar.h>
#include <stdexcept>

namespace meldra::containers
{
namespace
{
ImU32 Color(const std::optional<ImU32> &overrideColor, ImGuiCol fallback)
{
    if (!overrideColor)
        return ImGui::GetColorU32(fallback);
    auto value = ImGui::ColorConvertU32ToFloat4(*overrideColor);
    value.w *= ImGui::GetStyle().Alpha;
    return ImGui::ColorConvertFloat4ToU32(value);
}
void Paint(graphics::Canvas &draw, const ScrollbarGeometry &bar, const ScrollbarOptions &options)
{
    if (!bar.visible)
        return;
    const auto track = bar.track, thumb = bar.thumb;
    const float radius = std::min(track.width, track.height) * 0.5f;
    draw.AddRectFilled({track.x, track.y}, {track.x + track.width, track.y + track.height},
                       Color(options.trackColor, ImGuiCol_ScrollbarBg), radius);
    const ImU32 color = bar.held      ? Color(options.activeColor, ImGuiCol_ScrollbarGrabActive)
                        : bar.hovered ? Color(options.hoveredColor, ImGuiCol_ScrollbarGrabHovered)
                                      : Color(options.thumbColor, ImGuiCol_ScrollbarGrab);
    draw.AddRectFilled({thumb.x, thumb.y}, {thumb.x + thumb.width, thumb.y + thumb.height}, color, radius);
}
} // namespace
geometry::Size MeasureScrollbarContent(geometry::Size size, const display::ScaleContext &scale,
                                       const ScrollbarOptions &options)
{
    if (!std::isfinite(size.width) || size.width < 0 || !std::isfinite(size.height) || size.height < 0 ||
        !std::isfinite(options.thickness) || options.thickness <= 0 || !std::isfinite(options.inset) ||
        options.inset < 0 || !std::isfinite((options.thickness + 2 * options.inset) * scale.Factor()))
        throw std::invalid_argument(
            "Scrollbar measurement needs finite nonnegative sizes and valid rail dimensions");
    size = MeasureChildSize(size, scale);
    const float minimum = 4.f / scale.Factor();
    const float rail = options.thickness + 2 * options.inset;
    return MeasureChildSize(
        {std::max(std::min(minimum, size.width), size.width - (options.vertical ? rail : 0)),
         std::max(std::min(minimum, size.height), size.height - (options.horizontal ? rail : 0))},
        scale);
}
ScrollbarResult Scrollbar(ContainerRuntime &runtime, const char *id, geometry::Size size,
                          const display::ScaleContext &scale, const std::function<void()> &content,
                          const ScrollbarOptions &options)
{
    if (!id || !*id)
        throw std::invalid_argument("Scrollbar requires a stable nonempty ID");
    if (!detail::InFrame())
        throw std::logic_error("Scrollbar requires an active UI frame");
    if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height <= 0 ||
        !std::isfinite(options.thickness) || options.thickness <= 0 || !std::isfinite(options.inset) ||
        options.inset < 0 || !std::isfinite(options.minimumThumb) || options.minimumThumb <= 0)
        throw std::invalid_argument("Scrollbar requires finite size and positive bar dimensions");
    if (!std::isfinite((options.thickness + 2 * options.inset) * scale.Factor()) ||
        !std::isfinite(options.minimumThumb * scale.Factor()))
        throw std::invalid_argument("Scrollbar dimensions overflow the display scale");
    ImGui::PushID(&runtime);
    ImGui::PushID(id);
    struct RestoreId
    {
        ~RestoreId()
        {
            ImGui::PopID();
            ImGui::PopID();
        }
    } restoreId;
    // A non-scrolling shell owns the caller's full allocation. Its child owns the only scroll
    // state, and receives its final safe width before content is submitted even on the first frame.
    ImGui::SetNextWindowScroll({0, 0});
    ChildContainer shell(runtime, "##ScrollbarShell", size, scale, {false, false, false, false});
    const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows |
                                                ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    const auto viewport = detail::ScrollbarViewportSize(scale.Factor(), options.horizontal, options.vertical,
                                                        options.thickness, options.inset);
    ScrollArea area(runtime, id, viewport, scale, {options.horizontal, options.vertical});
    detail::UseScrollbarShell();
    area.PrepareBar(ScrollAxis::Horizontal, options.thickness, options.inset, options.minimumThumb);
    area.PrepareBar(ScrollAxis::Vertical, options.thickness, options.inset, options.minimumThumb);
    if (content)
        content();
    ScrollbarResult result;
    result.horizontal =
        area.Bar(ScrollAxis::Horizontal, options.thickness, options.inset, options.minimumThumb);
    result.vertical = area.Bar(ScrollAxis::Vertical, options.thickness, options.inset, options.minimumThumb);
    const bool show =
        area.Snapshot().contentVisible && (options.visibility == ScrollbarVisibility::Always || hovered ||
                                           result.horizontal.held || result.vertical.held);
    result.horizontalShown = show && result.horizontal.visible;
    result.verticalShown = show && result.vertical.visible;
    if (result.horizontalShown || result.verticalShown)
        area.PaintOverlay([&](graphics::Canvas &draw) {
            Paint(draw, result.horizontal, options);
            Paint(draw, result.vertical, options);
        });
    result.metrics = area.Metrics();
    return result;
}
} // namespace meldra::containers
