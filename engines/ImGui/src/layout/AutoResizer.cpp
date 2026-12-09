#include <algorithm>
#include <imgui.h>
#include <meldra/layout/AutoResizer.h>

namespace meldra::layout
{
void AutoResizer(const display::ScaleContext &scale, const std::function<void(geometry::Size)> &content)
{
    if (!content)
        return;
    const auto available = ImGui::GetContentRegionAvail();
    content({scale.Lu(std::max(0.f, available.x)), scale.Lu(std::max(0.f, available.y))});
}
} // namespace meldra::layout
