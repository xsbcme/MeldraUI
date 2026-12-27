# Layout

[中文](README.md) | **English**


Public target: `MeldraUI.Layout`. Pure C++20 geometry depending only on the standard library; it reads no windows, input, themes or UI sessions.

## Capabilities and entry points

| Entry | Responsibility |
|---|---|
| `meldra/layout/Layout.h` | Node, Spec, Row/Column/Box, Spacer, Measure/Arrange |
| `meldra/layout/BoxModel.h` | Size, Rect, Insets, BoxModel, BoxRects |
| `meldra/layout/Grid.h` | Responsive grids and shortest-column masonry composed from Row/Column, with original-item mappings |
| `Dimension` / `Fixed` / `Fill` | Auto is the default sizing; Fixed sets a border box; Fill shares remaining space by weight |
| `Spec` | Width/height, min/max/shrink, gap, wrap, align/alignSelf, justify |
| `Node.box` | Arranged margin, border, padding and content rectangles |

There is no `Dimension::Auto()` function: default-constructed Dimension uses Auto. Layout does not paint, create interaction items, clip or scroll.

## Integration and nesting

After the workspace or source-package root defines the target:

```cmake
target_link_libraries(MyApplication PRIVATE MeldraUI.Layout)
```

```cpp
#include <meldra/layout/Layout.h>

namespace l = meldra::layout;
l::Node MakeLayout(float availableWidthLU)
{
    l::Node field;
    field.preferred = {160, 32};
    field.spec.width = l::Dimension::Fill(1, 120);
    l::Node action;
    action.preferred = {96, 32};
    action.spec.width = l::Dimension::Fixed(96);
    action.spec.width.shrink = 0;
    auto row = l::Row({field, action}, {
        .box = {.padding = l::Insets::Uniform(12)},
        .gap = 8, .wrap = true});
    const auto required = l::Measure(row, availableWidthLU);
    l::Arrange(row, {0, 0, availableWidthLU, required.height});
    return row;
}
```

This pure function can be placed directly in a client `.cpp`; its inputs and outputs use LU. Nest a Row inside a Column or wrap any subtree in Box. `Spacer(length, horizontal)` provides fixed space; `FlexibleSpacer(weight, horizontal)` shares surplus space. Do not use blank strings as spacing.

Measure accepts available external width and returns the required footprint including margin. Arrange accepts an allocated margin box and writes each Node.box. Fixed width/height and min/max describe the border box; preferred and leaf measure describe content. Margins are nonnegative and do not collapse; gap applies only between visible direct children.

## Using rectangles with components

The application chooses how nodes map to content. A product DrawLayout adapter passes allocated rectangles to drawing callbacks. Use the allocated width without subtracting the same padding again. A root normally uses the Margin anchor; an already positioned subtree uses Border when submitted recursively. See the [box model](../../docs/Box-Model.en.md). Compose UiRuntime for scrolling/clipping rather than putting input in Layout.

Nodes may be rebuilt each frame or reused by the caller; do not retain addresses into temporary children across frames. Within one Measure or Arrange operation, pure results for the same node and effective content width are reused; different widths remain distinct. The cache ends with the operation, never enters Node or persists across frames, and the next operation reads content and constraints again. A leaf measure(width) callback is pure and may execute repeatedly. It must not draw controls, mutate business state or send requests. Submit actual interactive slots once.

## Responsive grids

`Grid(items, availableWidth, options)` in `meldra/layout/Grid.h` returns a GridLayout arranged at natural height.
Options include minimumColumnWidth, maximumColumns (zero means unlimited), gap, mode and the standard BoxModel.
Rows stretches automatic-height items within each row and left-aligns a partial row, preserving explicit heights and min/max constraints. Masonry assigns source items to the shortest column, leftmost on ties. Hidden items do not measure or reserve space.
`root.children` are rows or columns; `indices[group][cell]` maps to the original item. Recursively submit DrawLayout with the Border anchor.
Grid controls cell width while preserving boxes and min/max constraints. Rebuild for width/content changes; measurements remain pure without UI or business state.
Shortest-column placement, natural-height measurement and final arrangement share one operation-local context. Moving a subtree transfers its root measurement identity while descendant addresses stay stable. Each node is measured once per effective content width, without cross-frame caching. Different widths remain separate measurements.

## Overflow and validation

wrap=true permits reflow. Minimum sizes take priority; inspect root.overflow when content cannot fit, then let the outer container choose scrolling or another layout. Hidden subtrees consume no space. Border thickness is geometry and paints no line by itself.

Run in a full workspace configured with tests:

```powershell
ctest --preset release -R '^Layout\.(Geometry|BoxModel|Grid)$'
```

Coverage includes nesting, flex allocation, box geometry, hidden nodes, genuine overflow and fractional exact-fit wrapping. This directory is not a standalone CMake root; build from the workspace/source package. See the [architecture](../../docs/Architecture.en.md).
