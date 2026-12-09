#pragma once
#include "RenderFrame.h"
#include <memory>
#include <span>
namespace meldra::graphics
{
namespace detail
{
struct CanvasTarget;
struct CanvasAccess;
} // namespace detail
// Borrowed drawing surface for the current UI frame. Keep only within the drawing callback.
class Canvas
{
  public:
    Canvas(Canvas &&) noexcept = default;
    Canvas(const Canvas &) = default;
    Canvas &operator=(const Canvas &) = default;
    void PushClipRect(Vec2 min, Vec2 max, bool intersect = true);
    void PopClipRect();
    void AddRectFilled(Vec2 min, Vec2 max, Color color, float radius = 0);
    void AddRect(Vec2 min, Vec2 max, Color color, float radius = 0, float thickness = 1);
    void AddLine(Vec2 from, Vec2 to, Color color, float thickness = 1);
    void AddPolyline(std::span<const Vec2> points, Color color, bool closed = false, float thickness = 1);
    void AddCircle(Vec2 center, float radius, Color color, int segments = 0, float thickness = 1);
    void AddCircleFilled(Vec2 center, float radius, Color color, int segments = 0);
    void AddTriangle(Vec2 a, Vec2 b, Vec2 c, Color color, float thickness = 1);
    void AddRectGradient(Vec2 min, Vec2 max, Color topLeft, Color topRight, Color bottomRight,
                         Color bottomLeft);
    // Text measurement and drawing use the same font, pixel size and wrap width. A zero size
    // selects the current font size. The result is the text layout size in pixels.
    Vec2 MeasureText(const char *begin, const char *end = nullptr);
    Vec2 MeasureText(FontHandle font, float sizePx, const char *begin, const char *end = nullptr,
                     float wrapWidthPx = 0);
    void AddText(Vec2 position, Color color, const char *begin, const char *end = nullptr);
    void AddText(FontHandle font, float sizePx, Vec2 position, Color color, const char *begin,
                 const char *end = nullptr, float wrapWidthPx = 0);
    void AddImage(ImageHandle image, Vec2 min, Vec2 max, Vec2 uvMin = {0, 0}, Vec2 uvMax = {1, 1},
                  Color tint = Rgba8(255, 255, 255));
    void AddTriangles(ImageHandle image, std::span<const Vertex> triangleVertices);
    void PathArcTo(Vec2 center, float radius, float fromRadians, float toRadians, int segments = 0);
    void PathStroke(Color color, bool closed = false, float thickness = 1);
    // Pointer syntax keeps drawing code concise without exposing a native draw list.
    Canvas *operator->()
    {
        return this;
    }

  private:
    explicit Canvas(std::shared_ptr<detail::CanvasTarget> target) : target_(std::move(target))
    {
    }
    std::shared_ptr<detail::CanvasTarget> target_;
    friend struct detail::CanvasAccess;
};
} // namespace meldra::graphics
