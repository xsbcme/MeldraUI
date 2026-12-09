#include "../containers/ImGuiBridge.h"
#include <cmath>
#include <meldra/overlays/OverlayContainer.h>
#include <stdexcept>
namespace meldra::overlays
{
OverlayContainer::OverlayContainer(const char *id, geometry::Rect bounds, bool interactive)
{
    if (!containers::detail::InFrame())
        throw std::logic_error("Overlay requires an ImGui frame");
    if (!id || !*id || !std::isfinite(bounds.x) || !std::isfinite(bounds.y) || !std::isfinite(bounds.width) ||
        !std::isfinite(bounds.height) || bounds.width <= 0 || bounds.height <= 0)
        throw std::invalid_argument("Overlay needs a stable ID and finite positive bounds");
    visible_ = containers::detail::BeginOverlayWindow(id, bounds, interactive);
}
OverlayContainer::~OverlayContainer()
{
    ImGui::End();
}
} // namespace meldra::overlays
