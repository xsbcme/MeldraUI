#include <meldra/graphics/CanvasTarget.h>
namespace meldra::graphics
{
void Canvas::PushClipRect(Vec2 a, Vec2 b, bool intersect)
{
    target_->Clip(a, b, intersect);
}
void Canvas::PopClipRect()
{
    target_->Unclip();
}
void Canvas::AddRectFilled(Vec2 a, Vec2 b, Color c, float r)
{
    target_->Rect(a, b, c, r, 0, true);
}
void Canvas::AddRect(Vec2 a, Vec2 b, Color c, float r, float t)
{
    target_->Rect(a, b, c, r, t, false);
}
void Canvas::AddLine(Vec2 a, Vec2 b, Color c, float t)
{
    target_->Line(a, b, c, t);
}
void Canvas::AddPolyline(std::span<const Vec2> points, Color color, bool closed, float thickness)
{
    target_->Polyline(points, color, closed, thickness);
}
void Canvas::AddCircle(Vec2 p, float r, Color c, int n, float t)
{
    target_->Circle(p, r, c, n, t, false);
}
void Canvas::AddCircleFilled(Vec2 p, float r, Color c, int n)
{
    target_->Circle(p, r, c, n, 0, true);
}
void Canvas::AddTriangle(Vec2 a, Vec2 b, Vec2 c, Color color, float t)
{
    target_->Triangle(a, b, c, color, t);
}
void Canvas::AddRectGradient(Vec2 a, Vec2 b, Color tl, Color tr, Color br, Color bl)
{
    target_->Gradient(a, b, tl, tr, br, bl);
}
Vec2 Canvas::MeasureText(const char *begin, const char *end)
{
    return target_->MeasureText({}, 0, begin, end, 0);
}
Vec2 Canvas::MeasureText(FontHandle font, float size, const char *begin, const char *end, float wrap)
{
    return target_->MeasureText(font, size, begin, end, wrap);
}
void Canvas::AddText(Vec2 p, Color c, const char *begin, const char *end)
{
    target_->Text({}, 0, p, c, begin, end, 0);
}
void Canvas::AddText(FontHandle f, float size, Vec2 p, Color c, const char *begin, const char *end,
                     float wrap)
{
    target_->Text(f, size, p, c, begin, end, wrap);
}
void Canvas::AddImage(ImageHandle i, Vec2 a, Vec2 b, Vec2 u, Vec2 v, Color c)
{
    target_->Image(i, a, b, u, v, c);
}
void Canvas::AddTriangles(ImageHandle i, std::span<const Vertex> vertices)
{
    target_->Triangles(i, vertices);
}
void Canvas::PathArcTo(Vec2 p, float r, float a, float b, int n)
{
    target_->Arc(p, r, a, b, n);
}
void Canvas::PathStroke(Color c, bool closed, float t)
{
    target_->Stroke(c, closed, t);
}
} // namespace meldra::graphics
