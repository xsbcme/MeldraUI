#pragma once
#include <Windows.h>
#include <meldra/hosting/Win32Overlay.h>

namespace meldra::hosting::detail
{
// Caches only successfully applied client-pixel regions; the HWND remains owned by the host.
class InteractiveRegions
{
  public:
    void Apply(HWND window, std::span<const Win32OverlayRect> regions);

  private:
    std::vector<Win32OverlayRect> applied_;
};
} // namespace meldra::hosting::detail
