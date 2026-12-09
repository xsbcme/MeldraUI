#pragma once
#include <meldra/graphics/Canvas.h>
namespace meldra::graphics::detail
{
struct CanvasTarget
{
    virtual ~CanvasTarget() = default;
    virtual void Clip(Vec2, Vec2, bool) = 0;
    virtual void Unclip() = 0;
    virtual void Rect(Vec2, Vec2, Color, float, float, bool) = 0;
    virtual void Line(Vec2, Vec2, Color, float) = 0;
    virtual void Polyline(std::span<const Vec2>, Color, bool, float) = 0;
    virtual void Circle(Vec2, float, Color, int, float, bool) = 0;
    virtual void Triangle(Vec2, Vec2, Vec2, Color, float) = 0;
    virtual void Gradient(Vec2, Vec2, Color, Color, Color, Color) = 0;
    virtual Vec2 MeasureText(FontHandle, float, const char *, const char *, float) = 0;
    virtual void Text(FontHandle, float, Vec2, Color, const char *, const char *, float) = 0;
    virtual void Image(ImageHandle, Vec2, Vec2, Vec2, Vec2, Color) = 0;
    virtual void Triangles(ImageHandle, std::span<const Vertex>) = 0;
    virtual void Arc(Vec2, float, float, float, int) = 0;
    virtual void Stroke(Color, bool, float) = 0;
};
struct CanvasAccess
{
    static Canvas Create(std::shared_ptr<CanvasTarget> target)
    {
        return Canvas(std::move(target));
    }
};
} // namespace meldra::graphics::detail
