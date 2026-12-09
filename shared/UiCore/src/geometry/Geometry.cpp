#include <algorithm>
#include <cmath>
#include <meldra/geometry/Geometry.h>
#include <stdexcept>

namespace meldra::geometry
{
namespace
{
void Validate(Point point)
{
    if (!std::isfinite(point.x) || !std::isfinite(point.y))
        throw std::invalid_argument("Non-finite coordinates");
}
void Validate(Size size)
{
    if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0)
        throw std::invalid_argument("Invalid geometry size");
}
void Validate(Rect rect)
{
    Validate(Point{rect.x, rect.y});
    Validate(Size{rect.width, rect.height});
}
void Validate(const Transform &transform)
{
    Validate(transform.origin);
    if (!std::isfinite(transform.scale) || transform.scale <= 0)
        throw std::invalid_argument("Invalid geometry scale");
}
float ConstrainAxis(float position, float size, float origin, float extent, float minimumVisible)
{
    if (size <= extent)
        return std::clamp(position, origin, origin + extent - size);
    const float visible = std::min({minimumVisible, extent, size});
    return std::clamp(position, origin + visible - size, origin + extent - visible);
}
} // namespace
Point Transform::ToScreen(Point local) const
{
    Validate(*this);
    Validate(local);
    return {origin.x + local.x * scale, origin.y + local.y * scale};
}
Point Transform::ToLocal(Point screen) const
{
    Validate(*this);
    Validate(screen);
    return {(screen.x - origin.x) / scale, (screen.y - origin.y) / scale};
}
Rect Transform::ToScreen(Rect local) const
{
    Validate(local);
    const Point position = ToScreen(Point{local.x, local.y});
    return {position.x, position.y, local.width * scale, local.height * scale};
}
Transform Transform::At(Point localOrigin) const
{
    return {ToScreen(localOrigin), scale};
}
Rect Intersect(Rect a, Rect b)
{
    Validate(a);
    Validate(b);
    const float x = std::max(a.x, b.x), y = std::max(a.y, b.y);
    return {x, y, std::max(0.f, std::min(a.x + a.width, b.x + b.width) - x),
            std::max(0.f, std::min(a.y + a.height, b.y + b.height) - y)};
}
bool Contains(Rect rect, Point point)
{
    Validate(rect);
    Validate(point);
    return point.x >= rect.x && point.y >= rect.y && point.x < rect.x + rect.width &&
           point.y < rect.y + rect.height;
}
Size Fit(Size preferred, Size available)
{
    Validate(preferred);
    Validate(available);
    return {std::min(preferred.width, available.width), std::min(preferred.height, available.height)};
}
Point Center(Size size, Rect available)
{
    Validate(size);
    Validate(available);
    return {available.x + (available.width - size.width) / 2,
            available.y + (available.height - size.height) / 2};
}
Point Constrain(Point position, Size size, Rect available, float minimumVisible)
{
    Validate(position);
    Validate(size);
    Validate(available);
    if (!std::isfinite(minimumVisible) || minimumVisible < 0)
        throw std::invalid_argument("Invalid minimum visible extent");
    return {ConstrainAxis(position.x, size.width, available.x, available.width, minimumVisible),
            ConstrainAxis(position.y, size.height, available.y, available.height, minimumVisible)};
}
} // namespace meldra::geometry
