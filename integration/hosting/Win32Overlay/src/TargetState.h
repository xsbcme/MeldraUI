#pragma once
#include <Windows.h>
#include <meldra/hosting/Win32Overlay.h>

namespace meldra::hosting::detail
{
Win32OverlayTargetGeometry ClassifyTargetGeometry(const Win32OverlayRect &client,
                                                  const Win32OverlayRect &monitor) noexcept;
std::optional<bool> QueryTargetForeground(HWND target, HWND overlay, HWND foreground) noexcept;
Win32OverlayTargetState QueryTargetState(HWND target, HWND overlay,
                                         const Win32OverlayOptions &options) noexcept;
Win32OverlaySurfaceState ResolveTargetSurfaceState(const Win32OverlayTargetState &target, bool hideWithTarget,
                                                   bool foregroundOnly) noexcept;
} // namespace meldra::hosting::detail
