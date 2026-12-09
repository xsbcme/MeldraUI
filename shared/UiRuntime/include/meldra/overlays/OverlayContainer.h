#pragma once
#include <meldra/geometry/Geometry.h>
namespace meldra::overlays
{
// Unstyled out-of-flow window placed above its owning root's descendants and below unrelated
// windows already above that root. It never takes focus, moves or changes the owner's layout.
class OverlayContainer
{
  public:
    OverlayContainer(const char *id, geometry::Rect boundsScreen, bool interactive = false);
    ~OverlayContainer();
    OverlayContainer(const OverlayContainer &) = delete;
    OverlayContainer &operator=(const OverlayContainer &) = delete;
    explicit operator bool() const
    {
        return visible_;
    }

  private:
    bool visible_;
};
} // namespace meldra::overlays
