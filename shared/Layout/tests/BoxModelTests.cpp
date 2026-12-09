#include <cmath>
#include <meldra/layout/Layout.h>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
using namespace meldra::layout;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.01f;
}
void Equal(Rect actual, Rect expected, const char *message)
{
    Require(Near(actual.x, expected.x) && Near(actual.y, expected.y) && Near(actual.width, expected.width) &&
                Near(actual.height, expected.height),
            message);
}
template <class F> void Reject(F callback)
{
    bool rejected = false;
    try
    {
        callback();
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Invalid box geometry must be rejected");
}
Node Fixed(float width, float height)
{
    Node node;
    node.spec.width = Dimension::Fixed(width);
    node.spec.height = Dimension::Fixed(height);
    return node;
}
void Geometry()
{
    const BoxModel model{{3, 4, 5, 6}, {1, 2, 3, 4}, {7, 8, 9, 10}};
    const auto boxes = ResolveBox({50, 60, 120, 80}, model);
    Equal(boxes.margin, {50, 60, 120, 80}, "Margin allocation is preserved");
    Equal(boxes.border, {53, 64, 112, 70}, "Border excludes margin");
    Equal(boxes.padding, {54, 66, 108, 64}, "Padding box excludes border");
    Equal(boxes.content, {61, 74, 92, 46}, "Content excludes padding exactly once");
    Equal(Inset({10, 20, 2, 3}, Insets::Uniform(9)), {12, 23, 0, 0}, "Oversized edges stay inside bounds");
    Reject([] { ResolveBox({0, 0, -1, 1}, {}); });
    Reject([] { ResolveBox({}, {.margin = {-1, 0, 0, 0}}); });
    Reject([] { ResolveBox({}, {.border = Insets::Uniform(std::numeric_limits<float>::infinity())}); });
    Reject([] { ResolveBox({}, {.padding = {std::numeric_limits<float>::quiet_NaN(), 0, 0, 0}}); });
    Reject([] { ResolveBox({}, {.padding = Insets::Uniform(std::numeric_limits<float>::max())}); });
}
void Measurement()
{
    auto leaf = Fixed(100, 60);
    leaf.spec.box = {Insets::Uniform(8), Insets::Uniform(1), Insets::Uniform(12)};
    float measuredWidth = -1;
    leaf.measure = [&](float width) {
        measuredWidth = width;
        return Size{width, 20};
    };
    const auto size = Measure(leaf, 500);
    Require(Near(size.width, 116) && Near(size.height, 76) && Near(measuredWidth, 74),
            "Fixed dimensions describe border size; measurement sees content and returns outer size");
    Arrange(leaf, {17, 23, size.width, size.height});
    Equal(leaf.box.border, {25, 31, 100, 60}, "Fixed border placement");
    Equal(leaf.box.content, {38, 44, 74, 34}, "Fixed content placement");
    Node natural;
    natural.preferred = {20, 10};
    natural.spec.box = {Insets::Uniform(4), Insets::Uniform(1), Insets::Uniform(6)};
    auto wrapped = Box(natural, {.box = {.border = Insets::Uniform(2), .padding = Insets::Uniform(3)}});
    const auto measured = Measure(wrapped, 200);
    Require(Near(measured.width, 52) && Near(measured.height, 42), "Auto nesting includes each edge once");
    Arrange(wrapped, {0, 0, measured.width, measured.height});
    Require(!wrapped.overflow, "A measured natural box fits its own arrangement");
    leaf.spec.box.padding = Insets::Uniform(60);
    Arrange(leaf, {0, 0, 116, 76});
    Require(leaf.overflow && leaf.box.content.width == 0 && leaf.box.content.height == 0,
            "Impossible decoration is reported without negative content size");
}
void FlexAndSpacing()
{
    auto item = Fixed(10, 20);
    item.spec.box.margin = {5, 2, 7, 4};
    auto row = Row({item, item}, {.gap = 3, .align = Align::Center});
    const auto size = Measure(row, 47);
    Require(Near(size.width, 47) && Near(size.height, 26), "Gap supplements independent outer margins");
    Arrange(row, {0, 0, 47, 40});
    Equal(row.children[0].box.margin, {0, 7, 22, 26}, "Cross alignment includes asymmetric margins");
    Require(Near(row.children[1].box.border.x, 30), "Sibling margins do not collapse");
    row.children[0].visible = false;
    Arrange(row, {0, 0, 47, 40});
    Equal(row.children[0].box.border, {}, "Hidden children clear every box");
    Require(Near(row.children[1].box.border.x, 5), "Hidden children remove their margins and gap");
    Node a, b;
    a.preferred = b.preferred = {20, 20};
    a.spec.width = Dimension::Fill(1);
    b.spec.width = Dimension::Fill(3);
    a.spec.width.max = 40;
    a.spec.box.margin = b.spec.box.margin = {10, 5, 10, 5};
    row = Row({a, b}, {.box = {.padding = Insets::Uniform(10)}});
    Arrange(row, {0, 0, 200, 100});
    Require(Near(row.children[0].box.border.width, 40) && Near(row.children[1].box.border.width, 100),
            "Flex saturation distributes border space after fixed margins");
    Require(Near(row.children[0].box.border.height, 70), "Stretch deducts cross margins");
    a = b = Fixed(60, 20);
    a.spec.box.margin = b.spec.box.margin = {10, 0, 10, 0};
    row = Row({a, b});
    Arrange(row, {0, 0, 100, 20});
    Require(Near(row.children[0].box.border.width, 30) && Near(row.children[1].box.border.width, 30),
            "Flex shrink preserves fixed margins");
    for (auto &child : row.children)
        child.spec.width.min = 40;
    Arrange(row, {0, 0, 100, 20});
    Require(row.overflow && Near(row.children[0].box.border.width, 40),
            "Border minima report outer overflow");
    auto wrapItem = Fixed(40, 20);
    wrapItem.spec.box.margin = {5, 2, 5, 2};
    row = Row({wrapItem, wrapItem}, {.gap = 6, .wrap = true});
    const auto wrapped = Measure(row, 100);
    Require(Near(wrapped.height, 54), "Wrapping counts outer width and line margins");
    Arrange(row, {0, 0, 100, wrapped.height});
    Require(Near(row.children[1].box.margin.y, 30) && !row.overflow,
            "Wrapped arrangement matches measurement");
}
void AllocatedTextAndClearing()
{
    Node text;
    text.spec.width = Dimension::Fixed(100);
    text.spec.box = {{5, 0, 5, 0}, Insets::Uniform(1), Insets::Uniform(4)};
    text.measure = [](float width) { return Size{width, width < 50 ? 40.f : 20.f}; };
    auto row = Row({text, text});
    auto measured = Measure(row, 100);
    Require(Near(measured.height, 50), "Shrunk fixed bases remeasure text at allocated content width");
    Arrange(row, {30, 40, 100, measured.height});
    Require(Near(row.children[0].box.content.width, 30) && !row.overflow, "Text allocation and boxes agree");
    Node narrow;
    narrow.measure = [](float width) { return Size{40, width < 100 ? 60.f : 20.f}; };
    auto column = Column({narrow}, {.align = Align::Center});
    Require(Near(Measure(column, 200).height, 60), "Natural narrow boxes measure their own wrapping width");
    row.visible = false;
    Arrange(row, {30, 40, 100, measured.height});
    Equal(row.box.margin, {}, "Hidden root clears its outer allocation");
    Equal(row.children[1].box.content, {}, "Hidden root clears descendant content boxes");
    Reject([&] {
        auto invalid = row;
        invalid.visible = true;
        invalid.kind = Kind::Leaf;
        Arrange(invalid, {});
    });
}
} // namespace
int main()
{
    try
    {
        Geometry();
        Measurement();
        FlexAndSpacing();
        AllocatedTextAndClearing();
        std::cout << "Box model, nested layout and allocated measurement passed\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
