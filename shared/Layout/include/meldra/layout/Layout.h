#pragma once
#include <functional>
#include <limits>
#include <meldra/layout/BoxModel.h>
#include <optional>
#include <vector>

namespace meldra::layout
{
enum class Kind
{
    Leaf,
    Row,
    Column,
    Box
};
enum class Sizing
{
    Auto,
    Fixed,
    Fill
};
enum class Align
{
    Start,
    Center,
    End,
    Stretch
};
enum class Justify
{
    Start,
    Center,
    End,
    SpaceBetween
};
struct Dimension
{
    Sizing sizing = Sizing::Auto;
    float value = 0;
    float min = 0;
    float max = std::numeric_limits<float>::infinity();
    float shrink = 1;
    static Dimension Fixed(float value)
    {
        return {Sizing::Fixed, value};
    }
    // value is grow weight; preferred size supplies the basis.
    static Dimension Fill(float weight = 1, float min = 0)
    {
        return {Sizing::Fill, weight, min};
    }
};
struct Spec
{
    Dimension width, height;
    BoxModel box;
    float gap = 0;
    bool wrap = false;
    Align align = Align::Stretch;
    std::optional<Align> alignSelf;
    Justify justify = Justify::Start;
};
struct Node
{
    Kind kind = Kind::Leaf;
    Spec spec;
    Size preferred; // Natural CONTENT size; fixed dimensions describe the border box instead.
    bool visible = true;
    // Leaf-only pure measurement of CONTENT at the supplied content width, all in LU.
    // May run multiple times for flex/wrap; never submit controls or modify business state here.
    // Identical content-width queries may be reused within one Measure/Arrange operation.
    std::function<Size(float)> measure;
    std::vector<Node> children;
    BoxRects box;
    bool overflow = false;
};
// Available width and returned size include margin. Measurement never submits real content.
Size Measure(const Node &node, float availableWidth);
// Bounds allocate the margin box. Minimum border sizes survive flex shrink; inspect root.overflow.
void Arrange(Node &node, Rect bounds);
Node Row(std::vector<Node> children, Spec spec = {});
Node Column(std::vector<Node> children, Spec spec = {});
Node Box(Node child, Spec spec = {});
Node Spacer(float length, bool horizontal = true);
Node FlexibleSpacer(float weight = 1, bool horizontal = true);
} // namespace meldra::layout
