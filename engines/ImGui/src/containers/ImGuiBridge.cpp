#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGuiBridge.h"
#include <cmath>
#include <imgui_internal.h>
#include <meldra/containers/Scrollbar.h>
#include <stdexcept>

// This is the only UiCore adapter that depends on private ImGui APIs, including native popups.
// Compatibility contract: pinned Dear ImGui 1.92.5-docking; changes require interaction regression tests.
static_assert(IMGUI_VERSION_NUM == 19250, "Revalidate the UiCore container bridge for this ImGui version");

namespace meldra::containers::detail
{
namespace
{
void OnFrame([[maybe_unused]] ImGuiContext *context, ImGuiContextHook *hook)
{
    auto &registration = *static_cast<HookRegistration *>(hook->UserData);
    if (hook->Type == ImGuiContextHookType_Shutdown)
    {
        registration.owner = nullptr;
        return;
    }
    IM_ASSERT(context == registration.owner);
    registration.callback(registration.user, hook->Type == ImGuiContextHookType_EndFramePost);
}
ImGuiID AddHook(HookRegistration &registration, ImGuiContextHookType type)
{
    ImGuiContextHook hook;
    hook.Type = type;
    hook.Callback = OnFrame;
    hook.UserData = &registration;
    return ImGui::AddContextHook(registration.owner, &hook);
}
} // namespace
void InstallHooks(HookRegistration &registration)
{
    registration.owner = ImGui::GetCurrentContext();
    registration.beginHook = AddHook(registration, ImGuiContextHookType_NewFramePost);
    registration.endHook = AddHook(registration, ImGuiContextHookType_EndFramePost);
    registration.shutdownHook = AddHook(registration, ImGuiContextHookType_Shutdown);
}
void RemoveHooks(HookRegistration &registration)
{
    if (!registration.owner)
        return;
    ImGui::RemoveContextHook(registration.owner, registration.beginHook);
    ImGui::RemoveContextHook(registration.owner, registration.endHook);
    ImGui::RemoveContextHook(registration.owner, registration.shutdownHook);
}
NativeMove MovingWindow()
{
    auto *window = GImGui->MovingWindow;
    if (!window)
        return {};
    return {window->RootWindowDockTree->ID, window->ID};
}
ContainerId WindowId(const char *name)
{
    return ImHashStr(name);
}
bool WindowPosition(ContainerId id, geometry::Point &position)
{
    if (auto *window = ImGui::FindWindowByID(id))
    {
        position = {window->Pos.x, window->Pos.y};
        return true;
    }
    return false;
}
void CancelNativeMove(ContainerId root)
{
    auto &context = *GImGui;
    if (context.MovingWindow && context.MovingWindow->RootWindowDockTree->ID == root)
    {
        const auto moveId = context.MovingWindow->MoveId;
        ImGui::StopMouseMovingWindow();
        if (context.ActiveId == moveId)
            ImGui::ClearActiveID();
    }
}
bool IsNativeResizing(ContainerId root)
{
    auto *window = ImGui::FindWindowByID(root);
    if (!window || !GImGui->ActiveId)
        return false;
    for (int i = 0; i < 4; ++i)
        if (GImGui->ActiveId == ImGui::GetWindowResizeCornerID(window, i) ||
            GImGui->ActiveId == ImGui::GetWindowResizeBorderID(window, static_cast<ImGuiDir>(i)))
            return true;
    return false;
}
void CancelNativeResize(ContainerId root)
{
    if (IsNativeResizing(root))
        ImGui::ClearActiveID();
}
void BoundNativeResize(ContainerId root, ImGuiSizeCallbackData &data, geometry::Rect availableScreen)
{
    auto *window = ImGui::FindWindowByID(root);
    if (!window)
        return;
    const auto active = GImGui->ActiveId;
    const bool left = active == ImGui::GetWindowResizeCornerID(window, 1) ||
                      active == ImGui::GetWindowResizeCornerID(window, 2) ||
                      active == ImGui::GetWindowResizeBorderID(window, ImGuiDir_Left);
    const bool right = active == ImGui::GetWindowResizeCornerID(window, 0) ||
                       active == ImGui::GetWindowResizeCornerID(window, 3) ||
                       active == ImGui::GetWindowResizeBorderID(window, ImGuiDir_Right);
    const bool top = active == ImGui::GetWindowResizeCornerID(window, 2) ||
                     active == ImGui::GetWindowResizeCornerID(window, 3) ||
                     active == ImGui::GetWindowResizeBorderID(window, ImGuiDir_Up);
    const bool bottom = active == ImGui::GetWindowResizeCornerID(window, 0) ||
                        active == ImGui::GetWindowResizeCornerID(window, 1) ||
                        active == ImGui::GetWindowResizeBorderID(window, ImGuiDir_Down);
    const float width = left    ? data.Pos.x + data.CurrentSize.x - availableScreen.x
                        : right ? availableScreen.x + availableScreen.width - data.Pos.x
                                : availableScreen.width;
    const float height = top      ? data.Pos.y + data.CurrentSize.y - availableScreen.y
                         : bottom ? availableScreen.y + availableScreen.height - data.Pos.y
                                  : availableScreen.height;
    data.DesiredSize.x = ImMin(data.DesiredSize.x, ImMax(0.f, width));
    data.DesiredSize.y = ImMin(data.DesiredSize.y, ImMax(0.f, height));
}
void AllowBackgroundMove(bool allowed)
{
    auto *window = ImGui::GetCurrentWindow();
    if (allowed)
        window->BgClickFlags |= ImGuiWindowBgClickFlags_Move;
    else
        window->BgClickFlags &= ~ImGuiWindowBgClickFlags_Move;
}
ContainerSnapshot Snapshot(ContainerId parent, ContainerId root, float scale, bool visible)
{
    auto *window = ImGui::GetCurrentWindow();
    const auto cursor = ImGui::GetCursorScreenPos();
    const auto size = ImGui::GetWindowSize();
    const auto clip = window->InnerClipRect;
    ContainerSnapshot snapshot;
    snapshot.id = window->ID;
    snapshot.parent = parent;
    snapshot.root = root ? root : window->ID;
    snapshot.geometry = {{{window->Pos.x, window->Pos.y}, scale},
                         {{cursor.x, cursor.y}, scale},
                         {clip.Min.x, clip.Min.y, ImMax(0.f, clip.GetWidth()), ImMax(0.f, clip.GetHeight())},
                         {size.x / scale, size.y / scale}};
    snapshot.contentVisible = visible;
    return snapshot;
}
bool InFrame()
{
    return GImGui && GImGui->WithinFrameScope;
}
bool LastItemEnabled()
{
    return (GImGui->LastItemData.ItemFlags & ImGuiItemFlags_Disabled) == 0;
}
bool LastItemVisible()
{
    // A skipped/clipped window may leave LastItemData from another window unchanged.
    return !ImGui::GetCurrentWindow()->SkipItems && ImGui::IsItemVisible();
}
bool PopupOpen(ImGuiID id, bool anyLevel)
{
    return ImGui::IsPopupOpen(id, anyLevel ? ImGuiPopupFlags_AnyPopupLevel : ImGuiPopupFlags_None);
}
void CloseOwnedPopup(ImGuiID id)
{
    for (int level = 0; level < GImGui->OpenPopupStack.Size; ++level)
        if (GImGui->OpenPopupStack[level].PopupId == id)
        {
            ImGui::ClosePopupToLevel(level, true);
            return;
        }
}
geometry::Size PopupAutoFitSize(ImGuiID id, geometry::Size fallback)
{
    char name[20];
    ImFormatString(name, IM_ARRAYSIZE(name), "##Popup_%08x", id);
    if (auto *window = ImGui::FindWindowByName(name))
    {
        const auto size = ImGui::CalcWindowNextAutoFitSize(window);
        return {size.x, size.y};
    }
    return fallback;
}
bool BeginDialogPopup(ImGuiID id, bool movable)
{
    return ImGui::BeginPopupEx(id, ImGuiWindowFlags_Modal | ImGuiWindowFlags_NoTitleBar |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoScrollWithMouse |
                                       (movable ? 0 : ImGuiWindowFlags_NoMove));
}
bool BeginOverlayWindow(const char *id, geometry::Rect bounds, bool interactive)
{
    auto *owner = ImGui::GetCurrentWindow()->RootWindowDockTree;
    ImGui::SetNextWindowViewport(owner->Viewport->ID);
    ImGui::SetNextWindowPos({bounds.x, bounds.y});
    ImGui::SetNextWindowSize({bounds.width, bounds.height});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2{0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    const bool visible = ImGui::Begin(
        id, nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse |
            (interactive ? 0 : ImGuiWindowFlags_NoInputs));
    ImGui::PopStyleVar(2);
    auto *overlay = ImGui::GetCurrentWindow();
    ImGuiWindow *next = nullptr;
    bool aboveOwner = false;
    for (auto *candidate : GImGui->Windows)
    {
        if (candidate == owner)
        {
            aboveOwner = true;
            continue;
        }
        if (aboveOwner && candidate != overlay && !(candidate->Flags & ImGuiWindowFlags_ChildWindow))
        {
            next = candidate;
            break;
        }
    }
    if (next)
        ImGui::BringWindowToDisplayBehind(overlay, next);
    else
        ImGui::BringWindowToDisplayFront(overlay);
    return visible;
}
bool DialogEscapePressed(ImGuiID id)
{
    const auto &g = *GImGui;
    return !g.OpenPopupStack.empty() && g.OpenPopupStack.back().PopupId == id && g.ActiveId == 0 &&
           g.ActiveIdPreviousFrame == 0 && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
}
bool BeginFloatingPopup(ImGuiID id)
{
    return ImGui::BeginPopupEx(id, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBackground);
}

namespace
{
// Only configuration and submission stamps live in the native window storage. Offset, pending
// targets, wheel ownership, drag delta and capture remain exclusively native ImGui state.
ImGuiID ScrollKey(ImGuiWindow *window, const char *name)
{
    return ImHashStr(name, 0, window->ID);
}
int ScrollOptions(ImGuiWindow *window)
{
    return window->StateStorage.GetInt(ScrollKey(window, "##UiCore.Scroll.Options"), 0);
}
ImGuiAxis NativeAxis(ScrollAxis axis)
{
    if (axis != ScrollAxis::Horizontal && axis != ScrollAxis::Vertical)
        throw std::invalid_argument("Invalid scroll axis");
    return axis == ScrollAxis::Horizontal ? ImGuiAxis_X : ImGuiAxis_Y;
}
bool ScrollEnabled(ImGuiWindow *window, ImGuiAxis axis)
{
    return (ScrollOptions(window) & (1 << axis)) != 0;
}
ImGuiWindow *ScrollShell(ImGuiWindow *window)
{
    return (ScrollOptions(window) & 8) ? window->ParentWindow : window;
}
struct BarSettings
{
    float thickness = 6, inset = 2, minimum = 24;
};
const char *BarKey(ImGuiAxis axis)
{
    return axis == ImGuiAxis_X ? "##UiCore.Scroll.X" : "##UiCore.Scroll.Y";
}
BarSettings ReadBar(ImGuiWindow *window, ImGuiAxis axis)
{
    const auto key = ScrollKey(window, BarKey(axis));
    return {window->StateStorage.GetFloat(key, 6), window->StateStorage.GetFloat(key + 1, 2),
            window->StateStorage.GetFloat(key + 2, 24)};
}
void WriteBar(ImGuiWindow *window, ImGuiAxis axis, BarSettings settings)
{
    const auto key = ScrollKey(window, BarKey(axis));
    window->StateStorage.SetFloat(key, settings.thickness);
    window->StateStorage.SetFloat(key + 1, settings.inset);
    window->StateStorage.SetFloat(key + 2, settings.minimum);
}
void ValidateBar(float scale, float thickness, float inset, float minimum)
{
    if (!std::isfinite(thickness) || thickness <= 0 || !std::isfinite(inset) || inset < 0 ||
        !std::isfinite(minimum) || minimum <= 0 || !std::isfinite(thickness * scale) ||
        !std::isfinite(inset * scale) || !std::isfinite(minimum * scale))
        throw std::invalid_argument(
            "Scrollbar requires finite positive thickness/thumb and nonnegative inset");
}
ImVec2 ScrollViewport(ImGuiWindow *window)
{
    return ImMax(ImVec2(0, 0), window->InnerRect.GetSize() - window->WindowPadding * 2.f);
}
ImVec2 ScrollContent(ImGuiWindow *window)
{
    if (window->SkipItems)
        return window->ContentSize;
    // ItemSize already removes the final ItemSpacing before updating CursorMaxPos.
    return ImMax(ImVec2(0, 0), window->DC.CursorMaxPos - window->DC.CursorStartPos);
}
void CommitScrollExtent(ImGuiWindow *window)
{
    const auto viewport = ScrollViewport(window);
    const auto content = ScrollContent(window);
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
    {
        window->ScrollMax[axis] =
            ScrollEnabled(window, axis) ? ImMax(0.f, content[axis] - viewport[axis]) : 0;
        window->Scroll[axis] = ImClamp(window->Scroll[axis], 0.f, window->ScrollMax[axis]);
        if (window->ScrollMax[axis] == 0 && GImGui->ActiveId == ImGui::GetWindowScrollbarID(window, axis))
            ImGui::ClearActiveID();
    }
}
ScrollbarGeometry BarGeometry(ImGuiWindow *window, ImGuiAxis axis, float scale, ImVec2 content, float offset)
{
    ScrollbarGeometry result;
    const auto viewport = ScrollViewport(window);
    if (!ScrollEnabled(window, axis) || window->SkipItems || content[axis] <= viewport[axis])
        return result;
    const auto settings = ReadBar(window, axis);
    const auto other = axis == ImGuiAxis_X ? ImGuiAxis_Y : ImGuiAxis_X;
    const auto otherSettings = ReadBar(window, other);
    const float inset = settings.inset * scale;
    const auto *shell = ScrollShell(window);
    const auto inner = shell->InnerRect;
    const float thickness = ImMin(settings.thickness * scale, ImMax(0.f, inner.GetSize()[other] - 2 * inset));
    const float corner = shell != window ? ImMax(0.f, inner.Max[axis] - window->InnerRect.Max[axis])
                         : ScrollEnabled(window, other) && content[other] > viewport[other]
                             ? (otherSettings.thickness + otherSettings.inset) * scale
                             : 0.f;
    const float length = ImMax(0.f, inner.GetSize()[axis] - 2 * inset - corner);
    if (length <= 0 || thickness <= 0)
        return result;
    const float thumb =
        ImClamp(length * viewport[axis] / content[axis], ImMin(length, settings.minimum * scale), length);
    const float start = (length - thumb) * ImSaturate(offset / (content[axis] - viewport[axis]));
    if (axis == ImGuiAxis_X)
    {
        result.track = {inner.Min.x + inset, inner.Max.y - inset - thickness, length, thickness};
        result.thumb = {result.track.x + start, result.track.y, thumb, thickness};
    }
    else
    {
        result.track = {inner.Max.x - inset - thickness, inner.Min.y + inset, thickness, length};
        result.thumb = {result.track.x, result.track.y + start, thickness, thumb};
    }
    // Native children have a minimum size. If the allocation cannot fit both that viewport and
    // its rail, clipping content is preferable to painting an overlapping, unusable scrollbar.
    if (shell != window && (axis == ImGuiAxis_X ? result.track.y < window->InnerRect.Max.y
                                                : result.track.x < window->InnerRect.Max.x))
        return {};
    result.visible = true;
    return result;
}
ImRect NativeRect(geometry::Rect rect)
{
    return {{rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}};
}
void ReserveBar(ImGuiWindow *window, ImGuiAxis axis, float scale)
{
    auto &g = *GImGui;
    const auto bar = BarGeometry(window, axis, scale, window->ContentSize, window->Scroll[axis]);
    auto hit = NativeRect(bar.track);
    hit.ClipWith(ScrollShell(window)->ClipRect);
    if (!bar.visible || !g.HoveredWindow || !ImGui::IsWindowContentHoverable(window) ||
        !ImGui::IsMouseHoveringRect(hit.Min, hit.Max, false))
        return;
    // A descendant under an overlay must not claim the hit first. A foreign window/popup never
    // gets replaced. This is native hover ownership, not mouse capture or an input replay.
    auto *hovered = g.HoveredWindow;
    const auto *shell = ScrollShell(window);
    while (hovered && hovered != window && hovered != shell &&
           (hovered->Flags & ImGuiWindowFlags_ChildWindow))
        hovered = hovered->ParentWindow;
    if (hovered != window && hovered != shell)
        return;
    const auto id = ImGui::GetWindowScrollbarID(window, axis);
    if (g.HoveredId && g.HoveredId != id)
        return;
    g.HoveredWindow = window;
    ImGui::SetHoveredID(id);
}
void TranslateScrollOrigin(ImGuiWindow *window, ImVec2 previousScroll)
{
    const auto delta = previousScroll - window->Scroll;
    window->DC.CursorPos += delta;
    window->DC.CursorStartPos += delta;
    window->DC.CursorMaxPos += delta;
    window->DC.CursorPosPrevLine += delta;
    window->DC.IdealMaxPos += delta;
    window->WorkRect.Translate(delta);
    window->ParentWorkRect.Translate(delta);
    window->ContentRegionRect.Translate(delta);
    window->DC.Indent.x += delta.x;
}
} // namespace

void CheckScrollArea(ImGuiContext *owner, ContainerId id)
{
    if (!owner || owner != ImGui::GetCurrentContext() || !InFrame() || ImGui::GetCurrentWindow()->ID != id)
        throw std::logic_error("ScrollArea methods require their current child and owner context");
}
void CancelNativeScroll(ContainerId id)
{
    auto *window = ImGui::FindWindowByID(id);
    if (!window || !ScrollOptions(window))
        return;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
        if (GImGui->ActiveId == ImGui::GetWindowScrollbarID(window, axis))
            ImGui::ClearActiveID();
}
void EndNativeScrollFrame(ContainerId id)
{
    auto *window = ImGui::FindWindowByID(id);
    if (!window || !ScrollOptions(window))
        return;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
    {
        const auto key = ScrollKey(window, BarKey(axis));
        if (GImGui->ActiveId == ImGui::GetWindowScrollbarID(window, axis) &&
            window->StateStorage.GetInt(key + 3, -1) != GImGui->FrameCount)
            ImGui::ClearActiveID();
    }
}
void PrepareNativeScrollAreaScale(const char *id, float scale)
{
    // Match the pinned BeginChildEx naming in one private adapter. No registry or persistent
    // scroll copy is needed: previous native content and pending targets change units in place
    // BEFORE Begin computes ScrollMax and applies its clamp.
    auto *parent = ImGui::GetCurrentWindow();
    const auto childId = parent->GetID(id);
    const char *name;
    ImFormatStringToTempBuffer(&name, nullptr, "%s/%s_%08X", parent->Name, id, childId);
    auto *window = ImGui::FindWindowByName(name);
    if (!window || !ScrollOptions(window))
        return;
    const auto key = ScrollKey(window, "##UiCore.Scroll.Scale");
    const float oldScale = window->StateStorage.GetFloat(key, scale);
    if (oldScale == scale)
        return;
    CancelNativeScroll(window->ID);
    const float ratio = scale / oldScale;
    window->Scroll *= ratio;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
        if (window->ScrollTarget[axis] != FLT_MAX)
            window->ScrollTarget[axis] *= ratio;
    window->ContentSize *= ratio;
    window->ContentSizeIdeal *= ratio;
    // Native Begin recalculates ContentSize from the last completed cursor extent. Transform
    // that extent as well so it cannot replace the correctly scaled size with old pixels.
    window->DC.CursorMaxPos =
        window->DC.CursorStartPos + (window->DC.CursorMaxPos - window->DC.CursorStartPos) * ratio;
    window->DC.IdealMaxPos =
        window->DC.CursorStartPos + (window->DC.IdealMaxPos - window->DC.CursorStartPos) * ratio;
    window->StateStorage.SetFloat(key, scale);
}
void BeginScrollArea(ScrollAreaOptions options, float scale)
{
    auto *window = ImGui::GetCurrentWindow();
    auto &storage = window->StateStorage;
    const auto scaleKey = ScrollKey(window, "##UiCore.Scroll.Scale");
    // Shell ownership is structural. Preserve it before reserving hits so a previous frame's
    // safe viewport is never temporarily treated as an overlay over rightmost nested controls.
    const int mask =
        (options.horizontal ? 1 : 0) | (options.vertical ? 2 : 0) | 4 | (ScrollOptions(window) & 8);
    if (ImGui::GetIO().AppFocusLost || (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) ||
        window->SkipItems)
        CancelNativeScroll(window->ID);
    storage.SetInt(ScrollKey(window, "##UiCore.Scroll.Options"), mask);
    storage.SetFloat(scaleKey, scale);
    const auto previous = window->Scroll;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
    {
        if (!ScrollEnabled(window, axis))
        {
            window->Scroll[axis] = window->ScrollMax[axis] = 0;
            window->ScrollTarget[axis] = FLT_MAX;
            if (GImGui->ActiveId == ImGui::GetWindowScrollbarID(window, axis))
                ImGui::ClearActiveID();
        }
        ReserveBar(window, axis, scale);
    }
    TranslateScrollOrigin(window, previous);
}
geometry::Size ScrollbarViewportSize(float scale, bool horizontal, bool vertical, float thickness,
                                     float inset)
{
    const auto extent = ImGui::GetCurrentWindow()->InnerRect.GetSize();
    // Share viewport geometry with pure client measurement, including tiny native allocations.
    return MeasureScrollbarContent(
        {extent.x / scale, extent.y / scale}, display::ScaleContext(scale * 96.f),
        {.horizontal = horizontal, .vertical = vertical, .thickness = thickness, .inset = inset});
}
void UseScrollbarShell()
{
    auto *window = ImGui::GetCurrentWindow();
    window->StateStorage.SetInt(ScrollKey(window, "##UiCore.Scroll.Options"), ScrollOptions(window) | 8);
    // Native wheel targeting uses the completed hover rectangle on the next NewFrame. Include
    // the rails in that window ownership without widening content clipping or layout.
    window->OuterRectClipped = window->ParentWindow->OuterRectClipped;
}
ScrollMetrics ScrollAreaMetrics(float scale)
{
    auto *window = ImGui::GetCurrentWindow();
    const auto viewport = ScrollViewport(window);
    // ItemSize subtracts trailing ItemSpacing before updating CursorMaxPos. In particular do not
    // derive this from GetCursorPos() or subtract spacing a second time (breaks exact-fit content).
    const auto content = ScrollContent(window);
    ImVec2 maximum, offset;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
    {
        maximum[axis] = ScrollEnabled(window, axis) ? ImMax(0.f, content[axis] - viewport[axis]) : 0;
        offset[axis] = ImClamp(window->Scroll[axis], 0.f, maximum[axis]);
    }
    return {{viewport.x / scale, viewport.y / scale},
            {content.x / scale, content.y / scale},
            {offset.x / scale, offset.y / scale},
            {maximum.x / scale, maximum.y / scale}};
}
void FinishScrollArea()
{
    CommitScrollExtent(ImGui::GetCurrentWindow());
}
void PrepareScrollAreaBar(ScrollAxis requestedAxis, float scale, float thickness, float inset,
                          float minimumThumb)
{
    const auto axis = NativeAxis(requestedAxis);
    ValidateBar(scale, thickness, inset, minimumThumb);
    auto *window = ImGui::GetCurrentWindow();
    const auto id = ImGui::GetWindowScrollbarID(window, axis);
    if (GImGui->HoveredId == id)
        ImGui::SetHoveredID(0);
    WriteBar(window, axis, {thickness, inset, minimumThumb});
    ReserveBar(window, axis, scale);
}
ScrollbarGeometry ScrollAreaBar(ScrollAxis requestedAxis, float scale, float thickness, float inset,
                                float minimumThumb)
{
    const auto axis = NativeAxis(requestedAxis);
    ValidateBar(scale, thickness, inset, minimumThumb);
    auto *window = ImGui::GetCurrentWindow();
    const auto key = ScrollKey(window, BarKey(axis));
    if (window->StateStorage.GetInt(key + 3, -1) == GImGui->FrameCount)
        throw std::logic_error("Submit a ScrollArea bar only once per axis per frame");
    window->StateStorage.SetInt(key + 3, GImGui->FrameCount);
    WriteBar(window, axis, {thickness, inset, minimumThumb});
    CommitScrollExtent(window);
    const auto metrics = ScrollAreaMetrics(scale);
    const ImVec2 content(metrics.content.width * scale, metrics.content.height * scale);
    auto result = BarGeometry(window, axis, scale, content, window->Scroll[axis]);
    const auto id = ImGui::GetWindowScrollbarID(window, axis);
    if (!result.visible)
    {
        if (GImGui->ActiveId == id)
            ImGui::ClearActiveID();
        return result;
    }
    if (ImGui::GetIO().AppFocusLost || (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled))
    {
        if (GImGui->ActiveId == id)
            ImGui::ClearActiveID();
        return result;
    }
    // Reuse the pinned native scrollbar in full: drag delta, page/seek configuration, mouse key
    // ownership, focus and ActiveID lifecycle. A DRAW-LIST-only empty clip plus transparent colors
    // suppress drawing without changing the window input clip. ItemAdd occupies no layout space.
    // The integer is a temporary adapter required by ScrollbarEx, never a stored scroll state.
    ImS64 scroll = static_cast<ImS64>(window->Scroll[axis]);
    const auto viewport = ScrollViewport(window);
    const auto lastItem = GImGui->LastItemData;
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarPadding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, minimumThumb * scale);
    for (auto color : {ImGuiCol_ScrollbarBg, ImGuiCol_ScrollbarGrab, ImGuiCol_ScrollbarGrabHovered,
                       ImGuiCol_ScrollbarGrabActive})
        ImGui::PushStyleColor(color, ImVec4(0, 0, 0, 0));
    window->DrawList->PushClipRect({0, 0}, {0, 0}, false);
    // The safe viewport excludes the rails. Only native bar interaction may use the shell clip;
    // ordinary content keeps the smaller drawing AND input clip throughout its submission.
    const auto contentClip = window->ClipRect;
    window->ClipRect = ScrollShell(window)->ClipRect;
    result.held =
        ImGui::ScrollbarEx(NativeRect(result.track), id, axis, &scroll, static_cast<ImS64>(viewport[axis]),
                           static_cast<ImS64>(content[axis]), ImDrawFlags_None);
    window->ClipRect = contentClip;
    result.hovered = GImGui->HoveredId == id;
    window->DrawList->PopClipRect();
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar(2);
    GImGui->LastItemData = lastItem;
    if (result.held)
    {
        if (axis == ImGuiAxis_X)
            ImGui::SetScrollX(window, static_cast<float>(scroll));
        else
            ImGui::SetScrollY(window, static_cast<float>(scroll));
        auto updated = BarGeometry(window, axis, scale, content, static_cast<float>(scroll));
        result.thumb = updated.thumb;
    }
    return result;
}
void ScrollAreaTo(geometry::Point offset, float scale)
{
    if (!std::isfinite(offset.x) || !std::isfinite(offset.y) || !std::isfinite(offset.x * scale) ||
        !std::isfinite(offset.y * scale))
        throw std::invalid_argument("Scroll offset must be finite");
    auto *window = ImGui::GetCurrentWindow();
    ImGui::SetScrollX(window, ScrollEnabled(window, ImGuiAxis_X) ? ImMax(0.f, offset.x * scale) : 0);
    ImGui::SetScrollY(window, ScrollEnabled(window, ImGuiAxis_Y) ? ImMax(0.f, offset.y * scale) : 0);
}
void PaintScrollAreaOverlay(const std::function<void(ImDrawList &)> &paint)
{
    auto &g = *GImGui;
    auto *parent = g.CurrentWindow;
    if (parent->SkipItems || parent->ClipRect.IsInverted())
        return;
    const auto lastItem = g.LastItemData;
    const auto *shell = ScrollShell(parent);
    const auto clip = shell->ClipRect;
    const char *name;
    ImFormatStringToTempBuffer(&name, nullptr, "%s/##ScrollOverlay_%08X", parent->Name,
                               parent->GetID("##ScrollOverlay"));
    ImGui::SetNextWindowPos(shell->InnerRect.Min);
    ImGui::SetNextWindowSize(shell->InnerRect.GetSize());
    // A last native child sorts after the parent's entire content subtree, while retaining
    // the parent's clipping and window z-order. A global foreground list would cover popups.
    ImGui::Begin(name, nullptr,
                 ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking |
                     ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoFocusOnAppearing);
    struct EndLayer
    {
        ImGuiLastItemData lastItem;
        ~EndLayer()
        {
            auto &g = *GImGui;
            ImGui::GetWindowDrawList()->PopClipRect();
            // Drawing-only child: omit EndChild's ItemSize/ItemAdd and preserve caller layout.
            const auto previous = g.WithinEndChildID;
            g.WithinEndChildID = g.CurrentWindow->ID;
            ImGui::End();
            g.WithinEndChildID = previous;
            g.LastItemData = lastItem;
        }
    } end{lastItem};
    auto *draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(clip.Min, clip.Max, false);
    paint(*draw);
}
void RouteNativeScrollWheel()
{
    auto &g = *GImGui;
    auto *window = g.WheelingWindow;
    if (!window || !ScrollOptions(window) || g.WheelingWindowScrolledFrame != g.FrameCount || g.IO.KeyCtrl ||
        g.IO.AppFocusLost)
        return;
    const ImVec2 wheel = g.IO.MouseWheelRequestAxisSwap ? ImVec2(g.IO.MouseWheel, 0)
                                                        : ImVec2(g.IO.MouseWheelH, g.IO.MouseWheel);
    // Match native UpdateMouseWheel's arbitration, using its already updated axis average.
    // Raw IO can contain a smaller second axis that native scrolling deliberately discarded.
    bool selected[2] = {wheel.x != 0 && window->ScrollMax.x != 0, wheel.y != 0 && window->ScrollMax.y != 0};
    if (selected[0] && selected[1])
        selected[g.WheelingAxisAvg.x > g.WheelingAxisAvg.y ? ImGuiAxis_Y : ImGuiAxis_X] = false;
    for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
    {
        if (!selected[axis] || window->ScrollTarget[axis] == FLT_MAX ||
            !ImGui::TestKeyOwner(axis == ImGuiAxis_X ? ImGuiKey_MouseWheelX : ImGuiKey_MouseWheelY,
                                 ImGuiKeyOwner_NoOwner))
            continue;
        auto atEdge = [&](ImGuiWindow *candidate) {
            return wheel[axis] > 0 ? candidate->Scroll[axis] <= 0
                                   : candidate->Scroll[axis] >= candidate->ScrollMax[axis];
        };
        if (!atEdge(window))
            continue;
        auto *parent = window;
        while (parent->Flags & ImGuiWindowFlags_ChildWindow)
        {
            parent = parent->ParentWindow;
            if (parent->Flags & ImGuiWindowFlags_NoMouseInputs)
                return;
            if ((parent->Flags & ImGuiWindowFlags_NoScrollWithMouse) || parent->ScrollMax[axis] == 0)
                continue;
            if (!atEdge(parent))
                break;
        }
        if (parent == window || parent->ScrollMax[axis] == 0 || atEdge(parent) ||
            (parent->Flags & (ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMouseInputs)))
            continue;
        // Native UpdateMouseWheel has selected this child but only queued an out-of-range target.
        // Retarget that same native request to an eligible ancestor; do not consume/replay IO events.
        window->ScrollTarget[axis] = FLT_MAX;
        const float step = ImTrunc(ImMin((axis == ImGuiAxis_X ? 2 : 5) * parent->FontRefSize,
                                         parent->InnerRect.GetSize()[axis] * 0.67f));
        if (axis == ImGuiAxis_X)
            ImGui::SetScrollX(parent, parent->Scroll.x - wheel[axis] * step);
        else
            ImGui::SetScrollY(parent, parent->Scroll.y - wheel[axis] * step);
        // LockWheelingWindow is translation-unit local in 1.92.5. Retarget the existing native
        // lock directly, retaining its timer and reference point; do not create a second lock.
        g.WheelingWindow = parent;
        return;
    }
}
} // namespace meldra::containers::detail
