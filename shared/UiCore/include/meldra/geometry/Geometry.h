#pragma once
#include <meldra/layout/Layout.h>

namespace meldra::geometry
{
using layout::Rect;
using layout::Size;

struct Point
{
    float x = 0, y = 0;
};

// Translation and a uniform scale. Screen coordinates are ImGui coordinates, not framebuffer pixels.
struct Transform
{
    Point origin;
    float scale = 1;

    Point ToScreen(Point local) const;
    Point ToLocal(Point screen) const;
    Rect ToScreen(Rect local) const;
    Transform At(Point localOrigin) const;
};

Rect Intersect(Rect a, Rect b);
bool Contains(Rect rect, Point point);
Size Fit(Size preferred, Size available);
Point Center(Size size, Rect available);
// Oversized content keeps a reachable portion visible; content that fits stays entirely inside.
Point Constrain(Point position, Size size, Rect available, float minimumVisible = 32);
} // namespace meldra::geometry
