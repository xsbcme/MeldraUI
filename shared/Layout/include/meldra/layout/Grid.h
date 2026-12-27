#pragma once
#include <cstddef>
#include <meldra/layout/Layout.h>

namespace meldra::layout
{
enum class GridMode
{
    Rows,   // Equal height within each row; an incomplete row stays left aligned.
    Masonry // Source-order assignment to the shortest column; ties choose the leftmost.
};
struct GridOptions
{
    float minimumColumnWidth = 280;
    std::size_t maximumColumns = 0; // Zero means no limit. Narrow space still gets one column.
    float gap = 16;
    GridMode mode = GridMode::Rows;
    BoxModel box;
};
struct GridLayout
{
    Node root;
    // root.children are rows or columns; their children map to original item indices.
    std::vector<std::vector<std::size_t>> indices;
    std::size_t columns = 0;
};
// Pure composition of Row/Column and the existing box model, measured and arranged at natural height.
// Rebuild for a different width/content. Width includes the grid's margin; hidden items leave no slot.
// Grid controls cell width, preserving item boxes and min/max constraints. Measurements may repeat.
GridLayout Grid(std::vector<Node> items, float availableWidth, const GridOptions &options = {});
} // namespace meldra::layout
