#include <algorithm>
#include <cmath>
#include <meldra/layout/BoxModel.h>
#include <stdexcept>

namespace meldra::layout
{
namespace
{
void ValidateEdges(Insets edges)
{
    for (float value :
         {edges.left, edges.top, edges.right, edges.bottom, edges.Horizontal(), edges.Vertical()})
        if (!std::isfinite(value) || value < 0)
            throw std::invalid_argument("Box edges must be finite and nonnegative");
}
} // namespace
Rect Inset(Rect bounds, Insets edges)
{
    ValidateEdges(edges);
    for (float value :
         {bounds.x, bounds.y, bounds.width, bounds.height, bounds.x + bounds.width, bounds.y + bounds.height})
        if (!std::isfinite(value))
            throw std::invalid_argument("Box bounds must be finite");
    if (bounds.width < 0 || bounds.height < 0)
        throw std::invalid_argument("Box extents must be nonnegative");
    return {bounds.x + std::min(edges.left, bounds.width), bounds.y + std::min(edges.top, bounds.height),
            std::max(0.f, bounds.width - edges.Horizontal()),
            std::max(0.f, bounds.height - edges.Vertical())};
}
void Validate(const BoxModel &model)
{
    ValidateEdges(model.margin);
    ValidateEdges(model.border);
    ValidateEdges(model.padding);
    if (!std::isfinite(model.border.Horizontal() + model.padding.Horizontal()) ||
        !std::isfinite(model.border.Vertical() + model.padding.Vertical()))
        throw std::invalid_argument("Box decoration exceeds finite geometry");
}
BoxRects ResolveBox(Rect marginBounds, const BoxModel &model)
{
    Validate(model);
    BoxRects boxes;
    boxes.margin = marginBounds;
    boxes.border = Inset(boxes.margin, model.margin);
    boxes.padding = Inset(boxes.border, model.border);
    boxes.content = Inset(boxes.padding, model.padding);
    return boxes;
}
} // namespace meldra::layout
