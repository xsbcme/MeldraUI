#pragma once
#include <imgui.h>
#include <meldra/containers/Container.h>
#include <meldra/containers/ScrollArea.h>

namespace meldra::containers::detail
{
struct NativeMove
{
    ContainerId root = 0, source = 0;
};
using FrameCallback = void (*)(void *user, bool endFrame);
struct HookRegistration
{
    ImGuiContext *owner = nullptr;
    ImGuiID beginHook = 0, endHook = 0, shutdownHook = 0;
    FrameCallback callback = nullptr;
    void *user = nullptr;
};

void InstallHooks(HookRegistration &registration);
void RemoveHooks(HookRegistration &registration);
NativeMove MovingWindow();
ContainerId WindowId(const char *name);
bool WindowPosition(ContainerId id, geometry::Point &position);
void CancelNativeMove(ContainerId root);
bool IsNativeResizing(ContainerId root);
void CancelNativeResize(ContainerId root);
void BoundNativeResize(ContainerId root, ImGuiSizeCallbackData &data, geometry::Rect availableScreen);
void AllowBackgroundMove(bool allowed);
ContainerSnapshot Snapshot(ContainerId parent, ContainerId root, float scale, bool visible);
bool InFrame();
bool LastItemEnabled();
bool LastItemVisible();
bool PopupOpen(ImGuiID id, bool anyLevel);
void CloseOwnedPopup(ImGuiID id);
geometry::Size PopupAutoFitSize(ImGuiID id, geometry::Size fallback);
bool BeginFloatingPopup(ImGuiID id);
bool BeginDialogPopup(ImGuiID id, bool movable);
bool DialogEscapePressed(ImGuiID id);
bool BeginOverlayWindow(const char *id, geometry::Rect bounds, bool interactive);
void CheckScrollArea(ImGuiContext *owner, ContainerId id);
void PrepareNativeScrollAreaScale(const char *id, float scale);
void BeginScrollArea(ScrollAreaOptions options, float scale);
geometry::Size ScrollbarViewportSize(float scale, bool horizontal, bool vertical, float thickness,
                                     float inset);
void UseScrollbarShell();
void FinishScrollArea();
ScrollMetrics ScrollAreaMetrics(float scale);
void PrepareScrollAreaBar(ScrollAxis axis, float scale, float thickness, float inset, float minimumThumb);
ScrollbarGeometry ScrollAreaBar(ScrollAxis axis, float scale, float thickness, float inset,
                                float minimumThumb);
void ScrollAreaTo(geometry::Point offset, float scale);
void PaintScrollAreaOverlay(const std::function<void(ImDrawList &)> &paint);
void CancelNativeScroll(ContainerId id);
void EndNativeScrollFrame(ContainerId id);
void RouteNativeScrollWheel();
} // namespace meldra::containers::detail
