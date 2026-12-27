#include "TargetState.h"
#include <dwmapi.h>
#include <limits>

namespace meldra::hosting::detail
{
namespace
{
std::optional<Win32OverlayRect> ToRect(const RECT &rect) noexcept
{
    const auto width = static_cast<std::int64_t>(rect.right) - rect.left;
    const auto height = static_cast<std::int64_t>(rect.bottom) - rect.top;
    if (width <= 0 || height <= 0 || width > std::numeric_limits<int>::max() ||
        height > std::numeric_limits<int>::max())
        return std::nullopt;
    return Win32OverlayRect{rect.left, rect.top, static_cast<int>(width), static_cast<int>(height)};
}
} // namespace

Win32OverlayTargetGeometry ClassifyTargetGeometry(const Win32OverlayRect &client,
                                                  const Win32OverlayRect &monitor) noexcept
{
    if (client.width <= 0 || client.height <= 0 || monitor.width <= 0 || monitor.height <= 0)
        return Win32OverlayTargetGeometry::Unknown;
    const auto clientRight = static_cast<std::int64_t>(client.x) + client.width;
    const auto clientBottom = static_cast<std::int64_t>(client.y) + client.height;
    const auto monitorRight = static_cast<std::int64_t>(monitor.x) + monitor.width;
    const auto monitorBottom = static_cast<std::int64_t>(monitor.y) + monitor.height;
    if (clientRight <= monitor.x || clientBottom <= monitor.y || client.x >= monitorRight ||
        client.y >= monitorBottom)
        return Win32OverlayTargetGeometry::Unknown;
    if (client.x <= monitor.x && client.y <= monitor.y && clientRight >= monitorRight &&
        clientBottom >= monitorBottom)
        return Win32OverlayTargetGeometry::CoversMonitor;
    return Win32OverlayTargetGeometry::PartialMonitor;
}

std::optional<bool> QueryTargetForeground(HWND target, HWND overlay, HWND foreground) noexcept
{
    if (!foreground)
        return std::nullopt;
    if (foreground == target || foreground == overlay)
        return true;
    const HWND targetRoot = GetAncestor(target, GA_ROOTOWNER);
    const HWND foregroundRoot = GetAncestor(foreground, GA_ROOTOWNER);
    if (!targetRoot || !foregroundRoot)
        return std::nullopt;
    return foregroundRoot == targetRoot;
}

Win32OverlayTargetState QueryTargetState(HWND target, HWND overlay,
                                         const Win32OverlayOptions &options) noexcept
{
    Win32OverlayTargetState state;
    state.valid = IsWindow(target) != FALSE;
    if (!state.valid)
        return state;
    state.visible = IsWindowVisible(target) != FALSE;
    state.minimized = IsIconic(target) != FALSE;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(target, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))))
        state.cloaked = cloaked != 0;
    if (options.detectTargetState || options.foregroundOnly)
        state.foreground = QueryTargetForeground(target, overlay, GetForegroundWindow());
    RECT client{};
    bool hasClient = false;
    if ((options.detectTargetState || options.targetBinding == Win32OverlayTargetBinding::ClientArea) &&
        GetClientRect(target, &client))
    {
        // Two points also handle mirrored client layouts. Zero is a valid no-offset mapping.
        SetLastError(ERROR_SUCCESS);
        hasClient = MapWindowPoints(target, nullptr, reinterpret_cast<POINT *>(&client), 2) != 0 ||
                    GetLastError() == ERROR_SUCCESS;
    }
    const auto clientBounds = hasClient ? ToRect(client) : std::nullopt;
    if (options.targetBinding == Win32OverlayTargetBinding::WindowFrame)
    {
        RECT frame{};
        if (SUCCEEDED(DwmGetWindowAttribute(target, DWMWA_EXTENDED_FRAME_BOUNDS, &frame, sizeof(frame))) ||
            GetWindowRect(target, &frame))
            state.bounds = ToRect(frame);
    }
    else if (options.targetBinding == Win32OverlayTargetBinding::ClientArea)
    {
        state.bounds = clientBounds;
    }
    // Minimized coordinates are placement artifacts, not observable fullscreen geometry.
    if (options.detectTargetState && clientBounds && !state.minimized)
    {
        // No nearest-monitor guess for a wholly offscreen target. Coordinates stay in physical pixels.
        const HMONITOR monitor = MonitorFromRect(&client, MONITOR_DEFAULTTONULL);
        MONITORINFO info{sizeof(info)};
        if (monitor && GetMonitorInfoW(monitor, &info))
        {
            state.monitorBounds = ToRect(info.rcMonitor);
            if (state.monitorBounds)
                state.geometry = ClassifyTargetGeometry(*clientBounds, *state.monitorBounds);
        }
    }
    return state;
}

Win32OverlaySurfaceState ResolveTargetSurfaceState(const Win32OverlayTargetState &target, bool hideWithTarget,
                                                   bool foregroundOnly) noexcept
{
    if (!target.valid || !target.bounds)
        return {0, 0, 0, 0, false};
    const bool hidden =
        hideWithTarget && (!target.visible || target.minimized || target.cloaked.value_or(false));
    const auto &bounds = *target.bounds;
    return {bounds.x, bounds.y, bounds.width, bounds.height,
            !hidden && (!foregroundOnly || target.foreground == true)};
}
} // namespace meldra::hosting::detail
