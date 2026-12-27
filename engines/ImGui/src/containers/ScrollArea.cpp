#include "ImGuiBridge.h"
#include <meldra/containers/ScrollArea.h>
#include <meldra/engine/NativeAccess.h>

namespace meldra::containers
{
struct ScrollArea::Impl
{
    ImGuiContext *owner;
    Runtime *runtime;
};
ScrollArea::ScrollArea(ContainerRuntime &runtime, const char *id, geometry::Size sizeLU,
                       const display::ScaleContext &scale, ScrollAreaOptions options)
    : child_(runtime, id, sizeLU, scale, ChildOptions{false, options.horizontal, false, true}),
      impl_(std::make_unique<Impl>(ImGui::GetCurrentContext(), &runtime.Owner())), scale_(scale.Factor())
{
    detail::BeginScrollArea(options, scale_);
    const auto &child = child_.Snapshot();
    snapshot_ = detail::Snapshot(child.parent, child.root, scale_, child.contentVisible);
    snapshot_.geometry.visibleScreen =
        geometry::Intersect(child.geometry.visibleScreen, snapshot_.geometry.visibleScreen);
}
ScrollArea::~ScrollArea()
{
    // No throwing checks on the unwind path; ChildContainer subsequently ends the scope.
    detail::FinishScrollArea();
}
const ContainerSnapshot &ScrollArea::Snapshot() const
{
    return snapshot_;
}
ScrollMetrics ScrollArea::Metrics() const
{
    detail::CheckScrollArea(impl_->owner, Snapshot().id);
    return detail::ScrollAreaMetrics(scale_);
}
ScrollbarGeometry ScrollArea::Bar(ScrollAxis axis, float thicknessLU, float insetLU, float minimumThumbLU)
{
    detail::CheckScrollArea(impl_->owner, Snapshot().id);
    return detail::ScrollAreaBar(axis, scale_, thicknessLU, insetLU, minimumThumbLU);
}
void ScrollArea::PrepareBar(ScrollAxis axis, float thicknessLU, float insetLU, float minimumThumbLU)
{
    detail::CheckScrollArea(impl_->owner, Snapshot().id);
    detail::PrepareScrollAreaBar(axis, scale_, thicknessLU, insetLU, minimumThumbLU);
}
void ScrollArea::ScrollTo(geometry::Point logicalOffset)
{
    detail::CheckScrollArea(impl_->owner, Snapshot().id);
    detail::ScrollAreaTo(logicalOffset, scale_);
}
void ScrollArea::PaintOverlay(const std::function<void(graphics::Canvas &)> &paint)
{
    detail::CheckScrollArea(impl_->owner, Snapshot().id);
    if (paint && Snapshot().contentVisible)
        detail::PaintScrollAreaOverlay([&](ImDrawList &) {
            auto canvas = impl_->runtime->Painter();
            paint(canvas);
        });
}
} // namespace meldra::containers
