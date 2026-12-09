#pragma once
#include <cmath>
#include <meldra/core/Types.h>
#include <stdexcept>
namespace meldra::display
{
// Values come from the host's current window, never from saved user preferences.
struct DisplayMetrics
{
    float dpi = 96;
    Vec2 clientSizePx{};
    Vec2 workAreaPx{};
};
class ScaleContext
{
  public:
    explicit ScaleContext(float dpi = 96) : scale_(dpi / 96.f)
    {
        if (!std::isfinite(dpi) || dpi <= 0)
            throw std::invalid_argument("Invalid system DPI");
    }
    float Factor() const
    {
        return scale_;
    }
    float Px(float lu) const
    {
        return lu * scale_;
    }
    Vec2 Px(float x, float y) const
    {
        return {Px(x), Px(y)};
    }
    float Lu(float px) const
    {
        return px / scale_;
    }

  private:
    float scale_;
};
} // namespace meldra::display
