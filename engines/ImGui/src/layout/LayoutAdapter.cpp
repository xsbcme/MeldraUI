#include <imgui.h>
#include <meldra/detail/Ui.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/layout/DrawLayout.h>
#include <stdexcept>

namespace meldra::layout
{
void DrawLayout(const display::ScaleContext &scale, Node &root, const DrawChild &drawChild,
                LayoutAnchor anchor)
{
    if (!drawChild)
        throw std::invalid_argument("Layout needs a draw callback");
    if (!root.visible)
        return;
    const auto bounds = anchor == LayoutAnchor::Margin ? root.box.margin : root.box.border;
    const auto origin = ImGui::GetCursorScreenPos();
    const geometry::Transform transform{{origin.x, origin.y}, scale.Factor()};
    {
        struct CursorScope
        {
            ImVec2 origin;
            ~CursorScope()
            {
                ImGui::SetCursorScreenPos(origin);
            }
        } cursor{origin};
        for (size_t i = 0; i < root.children.size(); ++i)
        {
            if (!root.children[i].visible)
                continue;
            const auto &rect = root.children[i].box.border;
            const auto position = transform.ToScreen(geometry::Point{rect.x - bounds.x, rect.y - bounds.y});
            ImGui::SetCursorScreenPos({position.x, position.y});
            const auto extent = scale.Px(rect.width, rect.height);
            ui::flow::AllocationScope allocation(extent);
            drawChild(i, rect, extent);
        }
    }
    ImGui::Dummy(scale.Px(bounds.width, bounds.height));
}
} // namespace meldra::layout
