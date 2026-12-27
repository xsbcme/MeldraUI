#include <algorithm>
#include <cmath>
#include <iostream>
#include <meldra/display/Display.h>
#include <meldra/layout/Layout.h>
#include <stdexcept>
using namespace meldra::layout;
void Require(bool b, const char *reason)
{
    if (!b)
        throw std::runtime_error(reason);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.01f;
}
Node Leaf(float w, float h)
{
    Node n;
    n.preferred = {w, h};
    return n;
}
void MeasurementReuseTests()
{
    int calls = 0;
    float height = 20;
    Node nested;
    nested.spec.width = Dimension::Fixed(320);
    nested.measure = [&](float width) {
        ++calls;
        return Size{width, height};
    };
    for (int depth = 0; depth < 16; ++depth)
        nested = Box(std::move(nested), {.width = Dimension::Fixed(320)});
    Require(Near(Measure(nested, 320).height, 20) && calls == 1,
            "Identical nested constraints must not multiply leaf measurements");
    calls = 0;
    Arrange(nested, {0, 0, 320, 20});
    Require(calls == 1, "Arrangement must share measurements across recursive allocation");
    height = 40;
    calls = 0;
    Require(Near(Measure(nested, 320).height, 40) && calls == 1,
            "Separate operations must observe changed content without stale cached measurements");

    std::vector<float> widths;
    Node text;
    text.spec.width = Dimension::Fill();
    text.measure = [&](float width) {
        widths.push_back(width);
        return Size{width, width < 100 ? 60.f : 20.f};
    };
    auto row = Row({Box(text, {.width = Dimension::Fill()}), Box(text, {.width = Dimension::Fill()})});
    Require(Near(Measure(row, 160).height, 60), "Allocated narrow content must still rewrap");
    Require(std::find(widths.begin(), widths.end(), 160.f) != widths.end() &&
                std::find(widths.begin(), widths.end(), 80.f) != widths.end(),
            "Different effective content widths must remain distinct constraints");
    Arrange(row, {0, 0, 160, 60});
    Require(Near(row.children[1].box.border.x, 80) && Near(row.children[0].children[0].box.border.height, 60),
            "Remeasured height must reach final nested geometry");

    text.spec.width = Dimension::Fill();
    auto zero = Column({text});
    Require(Near(Measure(zero, 0).height, 60), "Zero content width must remain a real constraint");
    zero.children[0].visible = false;
    widths.clear();
    Require(Near(Measure(zero, 0).height, 0) && widths.empty(), "Hidden content must not invoke measurement");

    auto independent = Column({Leaf(10, 7)});
    text.measure = [&](float width) { return Size{width, Measure(independent, width).height}; };
    auto reentrant = Box(text);
    Require(Near(Measure(reentrant, 50).height, 7), "Nested independent operations must be isolated");
    reentrant.children[0].measure = [](float) -> Size { throw std::invalid_argument("measure failed"); };
    bool rejected = false;
    try
    {
        (void)Measure(reentrant, 50);
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Measurement errors must propagate");
    reentrant.children[0].measure = [](float width) { return Size{width, 12}; };
    Require(Near(Measure(reentrant, 50).height, 12), "Failed operations must not retain partial results");
}
int main()
{
    try
    {
        MeasurementReuseTests();
        Node root;
        root.kind = Kind::Row;
        root.spec.gap = 10;
        root.spec.box.padding = {5, 7, 5, 7};
        root.children = {Leaf(50, 20), FlexibleSpacer(), Leaf(50, 20)};
        Arrange(root, {0, 0, 300, 60});
        Require(Near(root.children[0].box.border.x, 5), "No leading gap");
        Require(Near(root.children[2].box.border.x, 245), "Spacer absorbs free width without trailing gap");
        root.children[1].visible = false;
        Arrange(root, {0, 0, 300, 60});
        Require(Near(root.children[2].box.border.x, 65), "Hidden children remove their gaps");
        Node weighted;
        weighted.kind = Kind::Row;
        Node a = Leaf(0, 20), b = a;
        a.spec.width = Dimension::Fill(1);
        b.spec.width = Dimension::Fill(3);
        a.spec.width.max = 40;
        weighted.children = {a, b};
        Arrange(weighted, {0, 0, 240, 20});
        Require(Near(weighted.children[0].box.border.width, 40) &&
                    Near(weighted.children[1].box.border.width, 200),
                "Grow saturation redistribution");
        a = Leaf(100, 20);
        b = a;
        a.spec.width.min = 80;
        b.spec.width.min = 20;
        weighted.children = {a, b};
        Arrange(weighted, {0, 0, 120, 20});
        Require(Near(weighted.children[0].box.border.width, 80) &&
                    Near(weighted.children[1].box.border.width, 40),
                "Shrink minimum redistribution");
        Arrange(weighted, {0, 0, 50, 20});
        Require(weighted.overflow, "Minimum sizes report overflow");
        Require(weighted.children[0].box.border.width >= 80 && weighted.children[1].box.border.width >= 20,
                "No silent violation of minima");
        Node wrap;
        wrap.kind = Kind::Row;
        wrap.spec.wrap = true;
        wrap.spec.gap = 8;
        for (int i = 0; i < 3; ++i)
        {
            auto n = Leaf(100, 20);
            n.spec.width = Dimension::Fixed(100);
            wrap.children.push_back(n);
        }
        auto measured = Measure(wrap, 210);
        Require(Near(measured.height, 48), "Wrapped auto height");
        Arrange(wrap, {0, 0, 210, measured.height});
        Require(Near(wrap.children[2].box.border.y, 28), "Wrap second line");
        Node fractional;
        fractional.kind = Kind::Row;
        fractional.spec.wrap = true;
        fractional.spec.gap = 16.1f;
        const float exactWidth = 616.03302001953125f;
        Node half = Leaf(0, 20);
        half.spec.width = Dimension::Fixed((exactWidth - fractional.spec.gap) / 2);
        fractional.children = {half, half, half, half};
        const auto fitted = Measure(fractional, exactWidth);
        Require(Near(fitted.height, 56.1f), "Fractional exact-fit cards must occupy two rows");
        Arrange(fractional, {0, 0, exactWidth, fitted.height});
        Require(Near(fractional.children[0].box.border.y, fractional.children[1].box.border.y) &&
                    Near(fractional.children[2].box.border.y, fractional.children[3].box.border.y),
                "Floating-point noise must not split equal columns");
        Require(Near(Measure(fractional, exactWidth - .01f).height, 128.3f),
                "Real overflow must still wrap rather than consume a pixel tolerance");
        Node nested;
        nested.kind = Kind::Column;
        nested.spec.gap = 6;
        nested.children = {wrap, Leaf(50, 10)};
        auto size = Measure(nested, 210);
        Arrange(nested, {0, 0, 210, size.height});
        Require(Near(nested.children[1].box.border.y, 54), "Nested auto heights and independent gap");
        Node text = Leaf(0, 0);
        text.measure = [](float width) { return Size{width, width < 100 ? 60.f : 20.f}; };
        Node column;
        column.kind = Kind::Column;
        column.children = {text};
        Require(Near(Measure(column, 80).height, 60), "Width-dependent text measurement");
        Node textRow;
        textRow.kind = Kind::Row;
        text.spec.width = Dimension::Fill();
        textRow.children = {text, text};
        Require(Near(Measure(textRow, 160).height, 60), "Allocated widths remeasure text before auto height");
        Node hidden = nested;
        hidden.visible = false;
        Arrange(hidden, {0, 0, 200, 100});
        Require(Near(hidden.children[0].children[0].box.border.width, 0), "Hidden subtrees have no geometry");
        Node zeroLine;
        zeroLine.kind = Kind::Row;
        zeroLine.spec.wrap = true;
        zeroLine.spec.gap = 8;
        Node zeroChild = Leaf(100, 0);
        zeroChild.spec.width = Dimension::Fixed(100);
        zeroLine.children = {zeroChild, zeroChild};
        Require(Near(Measure(zeroLine, 100).height, 8), "Zero-height lines still have a gap");
        Node empty;
        empty.kind = Kind::Column;
        Arrange(empty, {0, 0, 0, 0});
        Require(!empty.overflow, "Empty zero area");
        Node aligned;
        aligned.kind = Kind::Row;
        aligned.spec.justify = Justify::SpaceBetween;
        aligned.spec.align = Align::Center;
        aligned.children = {Leaf(20, 10), Leaf(20, 10)};
        Arrange(aligned, {0, 0, 100, 40});
        Require(Near(aligned.children[1].box.border.x, 80) && Near(aligned.children[1].box.border.y, 15),
                "Alignment");
        bool rejected = false;
        try
        {
            aligned.spec.gap = -1;
            Arrange(aligned, {0, 0, 100, 40});
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Invalid inputs rejected");
        Node rowFactory = Row({Leaf(10, 10), Leaf(20, 12)}, {});
        Require(rowFactory.kind == Kind::Row, "Row factory sets Kind::Row");
        Require(Near(Measure(rowFactory, 100).height, 12), "Row factory measures children");
        Node columnFactory = Column({Leaf(10, 10), Leaf(20, 12)}, {});
        Require(columnFactory.kind == Kind::Column, "Column factory sets Kind::Column");
        Require(Near(Measure(columnFactory, 100).height, 22), "Column factory measures children");
        Node badLeaf = Leaf(10, 10);
        badLeaf.children.push_back(Leaf(1, 1));
        bool rejectedLeafChildren = false;
        try
        {
            (void)Measure(badLeaf, 100);
        }
        catch (const std::invalid_argument &)
        {
            rejectedLeafChildren = true;
        }
        Require(rejectedLeafChildren, "Leaf with children rejected by Measure");
        meldra::display::ScaleContext dpi144(144), dpi96(96);
        Require(Near(dpi144.Px(30), 45) && Near(dpi144.Lu(900), 600) && Near(dpi96.Px(30), 30),
                "DPI conversion once");
        std::cout << "Layout and display geometry passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
