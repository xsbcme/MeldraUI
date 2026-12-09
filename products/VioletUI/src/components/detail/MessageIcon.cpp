#include "MessageIcon.h"
#include "state/ContextState.h"
#include <algorithm>
namespace violet_ui::detail
{
void DrawMessageIcon(meldra::graphics::Canvas &draw, MessageType type, meldra::Vec2 center, float size,
                     meldra::Color color, float stroke)
{
    if (size <= 0 || stroke <= 0)
        return;
    stroke = std::min(stroke, size / 4);
    const float radius = (size - stroke) / 2;
    const auto point = [&](float x, float y) {
        return meldra::Vec2{center.x + x * radius, center.y + y * radius};
    };
    if (type == MessageType::Warning)
        draw.AddTriangle(point(0, -1), point(1, .8f), point(-1, .8f), color, stroke);
    else
        draw.AddCircle(center, radius, color, 0, stroke);
    switch (type)
    {
    case MessageType::Success:
        draw.AddLine(point(-.5f, 0), point(-.12f, .38f), color, stroke);
        draw.AddLine(point(-.12f, .38f), point(.52f, -.38f), color, stroke);
        break;
    case MessageType::Error:
        draw.AddLine(point(-.35f, -.35f), point(.35f, .35f), color, stroke);
        draw.AddLine(point(.35f, -.35f), point(-.35f, .35f), color, stroke);
        break;
    case MessageType::Info:
        draw.AddCircleFilled(point(0, -.48f), stroke / 2, color);
        draw.AddLine(point(0, -.08f), point(0, .5f), color, stroke);
        break;
    case MessageType::Warning:
        draw.AddLine(point(0, -.34f), point(0, .1f), color, stroke);
        draw.AddCircleFilled(point(0, .46f), stroke / 2, color);
        break;
    }
}
} // namespace violet_ui::detail
