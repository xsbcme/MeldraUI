#include "LayoutOperation.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <meldra/layout/Layout.h>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace meldra::layout
{
namespace
{
using detail::MeasurementContext;
void ValidateNode(const Node &node)
{
    const auto dimension = [](const Dimension &d) {
        if (!std::isfinite(d.value) || d.value < 0 || !std::isfinite(d.min) || d.min < 0 ||
            std::isnan(d.max) || d.max < d.min || !std::isfinite(d.shrink) || d.shrink < 0)
            throw std::invalid_argument("Invalid layout dimension");
    };
    dimension(node.spec.width);
    dimension(node.spec.height);
    Validate(node.spec.box);
    for (float value : {node.spec.gap, node.preferred.width, node.preferred.height})
        if (!std::isfinite(value) || value < 0)
            throw std::invalid_argument("Invalid layout metric");
    if (node.spec.wrap && node.kind != Kind::Row)
        throw std::invalid_argument("Only Row supports wrap");
    if (node.kind == Kind::Box && node.children.size() > 1)
        throw std::invalid_argument("Box wraps one child layout");
    if (node.kind == Kind::Leaf && !node.children.empty())
        throw std::invalid_argument("Leaf cannot contain child layouts");
    if (node.kind != Kind::Leaf && node.measure)
        throw std::invalid_argument("Only Leaf accepts a measurement callback");
}
Size Checked(Size size)
{
    if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0)
        throw std::invalid_argument("Layout size must be finite and nonnegative");
    return size;
}
float Resolve(const Dimension &dimension, float natural)
{
    return std::clamp(dimension.sizing == Sizing::Fixed ? dimension.value : natural, dimension.min,
                      dimension.max);
}
float MainMargin(const Node &node, bool row)
{
    return row ? node.spec.box.margin.Horizontal() : node.spec.box.margin.Vertical();
}
float CrossMargin(const Node &node, bool row)
{
    return MainMargin(node, !row);
}
const Dimension &MainDimension(const Node &node, bool row)
{
    return row ? node.spec.width : node.spec.height;
}
template <typename NodeType> struct Item
{
    NodeType *node;
    float basis, main, cross; // Border-box sizes; margins are fixed and never grow/shrink.
    float OuterMain(bool row) const
    {
        return main + MainMargin(*node, row);
    }
    float OuterCross(bool row) const
    {
        return cross + CrossMargin(*node, row);
    }
};
template <typename NodeType> void Distribute(std::vector<Item<NodeType>> &line, float space, bool row)
{
    double used = 0;
    for (const auto &item : line)
        used += item.OuterMain(row);
    const bool grow = space > used;
    double remaining = space - used;
    for (size_t pass = 0; pass <= line.size() && std::abs(remaining) > 0.001; ++pass)
    {
        const auto weight = [&](const auto &item) -> double {
            const auto &d = MainDimension(*item.node, row);
            if (grow)
                return item.main < d.max && d.sizing == Sizing::Fill ? d.value : 0;
            return item.main > d.min ? double(d.shrink) * item.basis : 0;
        };
        double weights = 0;
        for (const auto &item : line)
            weights += weight(item);
        if (weights <= 0)
            break;
        double consumed = 0;
        for (auto &item : line)
        {
            const auto &d = MainDimension(*item.node, row);
            const float next = static_cast<float>(std::clamp(
                double(item.main) + remaining * weight(item) / weights, double(d.min), double(d.max)));
            consumed += next - item.main;
            item.main = next;
        }
        remaining -= consumed;
        if (std::abs(consumed) < 0.0001)
            break;
    }
}
Size MeasureNode(const Node &node, float availableWidth, bool allocatedWidth, MeasurementContext &context);
float CrossSize(const Node &node, float natural, float space, bool row, Align align);

template <typename NodeType>
std::vector<std::vector<Item<NodeType>>> MakeLines(NodeType &node, float width, MeasurementContext &context)
{
    const bool row = node.kind == Kind::Row;
    std::vector<std::vector<Item<NodeType>>> lines(1);
    if (!node.spec.wrap)
        lines.back().reserve(node.children.size());
    double used = 0;
    for (auto &child : node.children)
    {
        if (!child.visible)
            continue;
        const auto measured = MeasureNode(child, width, false, context);
        const float mainMargin = MainMargin(child, row), crossMargin = CrossMargin(child, row);
        const float outerMain = row ? measured.width : measured.height;
        const double next = used + (lines.back().empty() ? 0 : node.spec.gap) + outerMain;
        // Sizes are floats: absorb arithmetic noise at an exact fit, not drawing-pixel overflow.
        const double tolerance = 2 * std::numeric_limits<float>::epsilon() * std::max(1.0, next);
        if (node.spec.wrap && !lines.back().empty() && next - width > tolerance)
        {
            lines.emplace_back();
            used = 0;
        }
        used += (lines.back().empty() ? 0.0 : double(node.spec.gap)) + outerMain;
        const float main = std::max(0.f, outerMain - mainMargin);
        const float cross = std::max(0.f, (row ? measured.height : measured.width) - crossMargin);
        lines.back().push_back({&child, main, main, cross});
    }
    return lines;
}
template <typename NodeType> void RemeasureRow(std::vector<Item<NodeType>> &line, MeasurementContext &context)
{
    for (auto &item : line)
        item.cross = std::max(0.f, MeasureNode(*item.node, item.OuterMain(true), true, context).height -
                                       item.node->spec.box.margin.Vertical());
}
Size MeasureContentUncached(const Node &node, float width, MeasurementContext &context)
{
    if (node.kind == Kind::Leaf)
        return Checked(node.measure ? node.measure(width) : node.preferred);
    Size natural;
    auto lines = MakeLines(node, width, context);
    size_t count = 0;
    for (auto &line : lines)
    {
        if (line.empty())
            continue;
        if (node.kind == Kind::Row)
        {
            const float gaps = node.spec.gap * static_cast<float>(line.size() - 1);
            Distribute(line, std::max(0.f, width - gaps), true);
            RemeasureRow(line, context);
            float lineWidth = gaps, lineHeight = 0;
            for (const auto &item : line)
            {
                lineWidth += item.OuterMain(true);
                lineHeight = std::max(lineHeight, item.OuterCross(true));
            }
            natural.width = std::max(natural.width, lineWidth);
            natural.height += (count++ ? node.spec.gap : 0) + lineHeight;
        }
        else
        {
            for (const auto &item : line)
            {
                natural.width = std::max(natural.width, item.OuterCross(false));
                const auto align = item.node->spec.alignSelf.value_or(node.spec.align);
                const float cross = CrossSize(*item.node, item.cross, width, false, align);
                const float height =
                    MeasureNode(*item.node, cross + CrossMargin(*item.node, false), true, context).height;
                natural.height += (count++ ? node.spec.gap : 0) + height;
            }
        }
    }
    return Checked(natural);
}
Size MeasureContent(const Node &node, float width, MeasurementContext &context)
{
    // Constant leaves have nothing expensive to memoize and need no cache storage.
    if (&node == context.root || (node.kind == Kind::Leaf && !node.measure))
        return MeasureContentUncached(node, width, context);
    if (!context.cache)
        context.cache.emplace();
    auto &contents = context.cache->contents;
    const MeasurementContext::Key key{&node, width};
    if (const auto found = contents.find(key); found != contents.end())
        return found->second;
    const auto size = MeasureContentUncached(node, width, context);
    contents.emplace(key, size);
    return size;
}
Size MeasureNode(const Node &node, float availableWidth, bool allocatedWidth, MeasurementContext &context)
{
    ValidateNode(node);
    if (!node.visible)
        return {};
    if (!std::isfinite(availableWidth) || availableWidth < 0)
        throw std::invalid_argument("Measurement needs a finite nonnegative width");
    const auto &box = node.spec.box;
    const float horizontal = box.border.Horizontal() + box.padding.Horizontal();
    const float vertical = box.border.Vertical() + box.padding.Vertical();
    const float availableBorder = std::max(0.f, availableWidth - box.margin.Horizontal());
    // Allocated flex widths take precedence during remeasurement, including a shrunk fixed basis.
    const float borderWidth = allocatedWidth ? availableBorder : Resolve(node.spec.width, availableBorder);
    auto natural = MeasureContent(node, std::max(0.f, borderWidth - horizontal), context);
    auto decorated = Checked({natural.width + horizontal, natural.height + vertical});
    if (!allocatedWidth && Resolve(node.spec.width, decorated.width) < borderWidth)
    {
        // Natural narrow boxes must report wrapping at their own content width, not their parent's.
        natural = MeasureContent(node, std::max(0.f, Resolve(node.spec.width, decorated.width) - horizontal),
                                 context);
        decorated = Checked({natural.width + horizontal, natural.height + vertical});
    }
    return Checked(
        {(allocatedWidth ? borderWidth : Resolve(node.spec.width, decorated.width)) + box.margin.Horizontal(),
         Resolve(node.spec.height, decorated.height) + box.margin.Vertical()});
}
void Clear(Node &node)
{
    node.box = {};
    node.overflow = false;
    for (auto &child : node.children)
        Clear(child);
}
bool Exceeds(Insets edges, Rect bounds)
{
    return edges.Horizontal() > bounds.width || edges.Vertical() > bounds.height;
}
float CrossSize(const Node &node, float natural, float space, bool row, Align align)
{
    const auto &d = MainDimension(node, !row);
    if (align == Align::Stretch && d.sizing != Sizing::Fixed)
        return std::clamp(std::max(0.f, space - CrossMargin(node, row)), d.min, d.max);
    return natural;
}
bool Outside(Rect child, Rect parent)
{
    constexpr float tolerance = 0.01f;
    return child.x < parent.x - tolerance || child.y < parent.y - tolerance ||
           child.x + child.width > parent.x + parent.width + tolerance ||
           child.y + child.height > parent.y + parent.height + tolerance;
}
void ArrangeNode(Node &node, Rect bounds, MeasurementContext &context)
{
    ValidateNode(node);
    node.box = ResolveBox(bounds, node.spec.box);
    node.overflow = false;
    if (!node.visible)
    {
        Clear(node);
        return;
    }
    const auto &model = node.spec.box;
    node.overflow = Exceeds(model.margin, node.box.margin) || Exceeds(model.border, node.box.border) ||
                    Exceeds(model.padding, node.box.padding);
    for (auto &child : node.children)
        if (!child.visible)
            Clear(child);
    if (node.kind == Kind::Leaf)
        return;
    const auto inner = node.box.content;
    const bool row = node.kind == Kind::Row;
    const float availableMain = row ? inner.width : inner.height;
    const float availableCross = row ? inner.height : inner.width;
    auto lines = MakeLines(node, inner.width, context);
    float crossCursor = row ? inner.y : inner.x;
    for (auto &line : lines)
    {
        if (line.empty())
            continue;
        if (!row)
        {
            // Cross-axis constraints affect text height before vertical flex distribution.
            for (auto &item : line)
            {
                const auto align = item.node->spec.alignSelf.value_or(node.spec.align);
                item.cross = CrossSize(*item.node, item.cross, availableCross, false, align);
                item.basis = item.main =
                    std::max(0.f, MeasureNode(*item.node, item.OuterCross(false), true, context).height -
                                      MainMargin(*item.node, false));
            }
        }
        const float gaps = node.spec.gap * static_cast<float>(line.size() - 1);
        Distribute(line, std::max(0.f, availableMain - gaps), row);
        if (row)
            RemeasureRow(line, context);
        float lineCross = 0, total = gaps;
        for (const auto &item : line)
        {
            lineCross = std::max(lineCross, item.OuterCross(row));
            total += item.OuterMain(row);
        }
        if (!node.spec.wrap)
            lineCross = availableCross;
        const float free = std::max(0.f, availableMain - total);
        const float extraGap = node.spec.justify == Justify::SpaceBetween && line.size() > 1
                                   ? free / static_cast<float>(line.size() - 1)
                                   : 0;
        const float offset = node.spec.justify == Justify::Center ? free / 2
                             : node.spec.justify == Justify::End  ? free
                                                                  : 0;
        float cursor = (row ? inner.x : inner.y) + offset;
        for (auto &item : line)
        {
            const auto align = item.node->spec.alignSelf.value_or(node.spec.align);
            item.cross = CrossSize(*item.node, item.cross, lineCross, row, align);
            const float cross = item.OuterCross(row), main = item.OuterMain(row);
            const float crossOffset = align == Align::Center ? (lineCross - cross) / 2
                                      : align == Align::End  ? lineCross - cross
                                                             : 0;
            const Rect slot = row ? Rect{cursor, crossCursor + crossOffset, main, cross}
                                  : Rect{crossCursor + crossOffset, cursor, cross, main};
            ArrangeNode(*item.node, slot, context);
            node.overflow |= item.node->overflow || Outside(slot, inner);
            cursor += main + node.spec.gap + extraGap;
        }
        crossCursor += lineCross + node.spec.gap;
    }
}
} // namespace
Size detail::Measure(const Node &node, float width, MeasurementContext &context)
{
    return MeasureNode(node, width, false, context);
}
void detail::RelocateFixedRoot(const Node &from, const Node &to, MeasurementContext &context)
{
    if (!context.cache)
        return;
    const auto &box = to.spec.box;
    const float width =
        std::max(0.f, Resolve(to.spec.width, 0) - box.border.Horizontal() - box.padding.Horizontal());
    auto &cache = context.cache->contents;
    auto entry = cache.extract({&from, width});
    if (!entry.empty())
    {
        entry.key().node = &to;
        cache.insert(std::move(entry));
    }
}
void detail::ArrangeNaturalHeight(Node &node, float width, MeasurementContext &context)
{
    const auto size = MeasureNode(node, width, false, context);
    ArrangeNode(node, {0, 0, width, size.height}, context);
}
Size Measure(const Node &node, float availableWidth)
{
    MeasurementContext context{node};
    return MeasureNode(node, availableWidth, false, context);
}
void Arrange(Node &node, Rect bounds)
{
    MeasurementContext context{node};
    ArrangeNode(node, bounds, context);
}
Node Row(std::vector<Node> children, Spec spec)
{
    Node node;
    node.kind = Kind::Row;
    node.spec = std::move(spec);
    node.children = std::move(children);
    return node;
}
Node Column(std::vector<Node> children, Spec spec)
{
    auto node = Row(std::move(children), std::move(spec));
    node.kind = Kind::Column;
    return node;
}
Node Box(Node child, Spec spec)
{
    auto node = Column({}, std::move(spec));
    node.kind = Kind::Box;
    node.children.push_back(std::move(child));
    return node;
}
Node Spacer(float length, bool horizontal)
{
    Node node;
    (horizontal ? node.spec.width : node.spec.height) = Dimension::Fixed(length);
    return node;
}
Node FlexibleSpacer(float weight, bool horizontal)
{
    Node node;
    (horizontal ? node.spec.width : node.spec.height) = Dimension::Fill(weight);
    return node;
}
} // namespace meldra::layout
