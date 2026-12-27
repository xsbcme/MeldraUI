#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <meldra/layout/Grid.h>
#include <stdexcept>
using namespace meldra::layout;
namespace
{
void Require(bool value, const char *reason)
{
    if (!value)
        throw std::runtime_error(reason);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < .01f;
}
Node Item(float height)
{
    Node item;
    item.measure = [height](float width) { return Size{width, height}; };
    return item;
}
void Geometry()
{
    auto hidden = Item(1000);
    hidden.visible = false;
    hidden.measure = [](float) -> Size { throw std::runtime_error("Hidden measurement"); };
    const std::vector<Node> items{Item(100), hidden, Item(40), Item(20), Item(10), Item(30)};
    auto grid = Grid(items, 420, {.minimumColumnWidth = 200, .gap = 20});
    Require(grid.columns == 2 && grid.indices[0] == std::vector<std::size_t>{0, 2}, "Visible source mapping");
    Require(Near(grid.root.box.margin.height, 190), "Rows reserve maximum heights and only internal gaps");
    const auto &row = grid.root.children[0];
    Require(Near(row.children[1].box.border.x, 220) && Near(row.children[1].box.border.height, 100),
            "Equal row heights use Row stretch");
    Require(Near(grid.root.children[2].children[0].box.border.x, 0), "Partial row stays left aligned");
    auto masonry = Grid(items, 420, {.minimumColumnWidth = 200, .gap = 20, .mode = GridMode::Masonry});
    Require(masonry.indices[0] == std::vector<std::size_t>{0, 5} &&
                masonry.indices[1] == std::vector<std::size_t>{2, 3, 4},
            "Stable shortest-column allocation");
    Require(Near(masonry.root.box.margin.height, 150) && !masonry.root.overflow,
            "Masonry occupies the tallest column without trailing gap");
    Require(Grid(items, 419, {.minimumColumnWidth = 200, .gap = 20}).columns == 1,
            "Breakpoint uses actual content width");
    Require(Grid(items, 1000, {.minimumColumnWidth = 200, .maximumColumns = 2}).columns == 2,
            "Maximum column count");
    const auto zero = Grid(items, 0);
    Require(zero.columns == 1 && Near(zero.root.box.margin.width, 0), "Zero width remains zero");
    const auto empty = Grid({hidden}, 420);
    Require(empty.columns == 0 && empty.indices.empty() && Near(empty.root.box.margin.height, 0),
            "All-hidden grid has no cells or gaps");
}
void BoxesAndWrapping()
{
    Node text;
    text.spec.box.margin = {2, 3, 4, 5};
    text.spec.box.padding = Insets::Uniform(7);
    text.measure = [](float width) { return Size{width, width < 100 ? 80.f : 40.f}; };
    const GridOptions options{
        .minimumColumnWidth = 120,
        .gap = 10,
        .box = {.margin = Insets::Uniform(5), .border = Insets::Uniform(2), .padding = Insets::Uniform(8)}};
    auto grid = Grid({text, text, text}, 280, options);
    Require(grid.columns == 2, "Grid box decoration reduces responsive width once");
    const auto &first = grid.root.children[0].children[0];
    Require(Near(first.box.content.width, 100) && Near(first.box.content.x, 24),
            "Cell margins and padding stay in the standard box model");
    auto narrow = Grid({text, text, text}, 279, options);
    Require(narrow.columns == 1 && Near(narrow.root.children[0].children[0].box.content.width, 229),
            "Wrapping sees the allocated width after the breakpoint");
    auto constrained = Item(20);
    constrained.spec.width.min = 200;
    Require(Grid({constrained}, 100).root.overflow, "Minimum cell widths overflow rather than disappear");
    for (float invalid :
         {-1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
    {
        bool rejected = false;
        try
        {
            Grid({text}, invalid);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Invalid width is rejected");
    }
    bool rejected = false;
    try
    {
        Grid({text}, 100, {.minimumColumnWidth = 0});
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Zero minimum column width is rejected");
}
void NestedMeasurementReuse()
{
    for (auto mode : {GridMode::Rows, GridMode::Masonry})
        for (float available : {0.f, 279.f, 640.f})
        {
            std::vector<std::vector<float>> widths(48);
            std::vector<Node> items;
            for (std::size_t index = 0; index < widths.size(); ++index)
            {
                Node leaf;
                leaf.measure = [&, index](float width) {
                    auto &seen = widths[index];
                    Require(std::find(seen.begin(), seen.end(), width) == seen.end(),
                            "Moving a measured grid subtree preserves each width-dependent result");
                    seen.push_back(width);
                    return Size{width, width < 80 ? 56.f : 28.f};
                };
                leaf.spec.box.margin = Insets::Uniform(2);
                auto subtree = Box(Column({Box(std::move(leaf), {.box = {.padding = Insets::Uniform(3)}})}),
                                   {.box = {.padding = Insets::Uniform(7)}});
                items.push_back(std::move(subtree));
            }
            const auto grid =
                Grid(std::move(items), available, {.minimumColumnWidth = 120, .gap = 8, .mode = mode});
            Require(grid.columns >= 1, "Nested grid remains finite across zero width and breakpoints");
            for (const auto &seen : widths)
                Require(!seen.empty(), "Every visible nested leaf is measured");
        }
}
void MeasurementReuse()
{
    for (auto mode : {GridMode::Rows, GridMode::Masonry})
    {
        std::size_t calls = 0;
        std::vector<Node> items(64);
        for (auto &item : items)
            item.measure = [&](float width) {
                ++calls;
                return Size{width, 20};
            };
        const auto grid = Grid(std::move(items), 1280, {.minimumColumnWidth = 280, .mode = mode});
        Require(grid.columns == 4 && calls == 64,
                "Natural grid arrangement reuses measurements at the same effective width");
    }
}
} // namespace
int main()
{
    try
    {
        Geometry();
        BoxesAndWrapping();
        MeasurementReuse();
        NestedMeasurementReuse();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Grid row/masonry geometry passed\n";
}
