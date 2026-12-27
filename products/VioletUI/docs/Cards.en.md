# Card sizing and generic grid layout

[中文](Cards.md) | **English**

Use Card inside DrawMenu or StyleScope. See [CardLayouts.h](../samples/recipes/CardLayouts.h) and the interactive Layout / Containers page.

## Size parameters on the same Card

Natural height is a sizing rule. `Card(ui, id, slots, options)` uses shared `meldra::layout::Dimension` for options.width/height; there is no separate natural-height component.

| Parameter | Default and behavior |
|---|---|
| width | `Dimension::Fill()` uses current available width; Fixed and min/max are also supported |
| height | Default Auto measures natural height at actual width; Fixed(h) fixes the border box; Fill() fills remaining height |
| min/max | Standard border-box constraints; Auto preserves natural occupation rather than shrinking into its parent |
| bodyScroll | Default true: fixed header/footer, body scrolls only on overflow; false clips body and leaves scrolling to an ancestor or body component |
| footerHeight | Optional entire footer block including divider; explicit value wins, usually unnecessary |

Default-constructed Dimension is Auto. Choose Fixed/Fill for bounded content or compose an outer Scrollbar for natural total height.

```cpp
namespace l = meldra::layout;
violet_ui::CardSlots slots{
    .body = [&] {
        const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
        violet_ui::Text(ui, description, {.layout = violet_ui::TextLayout::Wrap,
            .width = width, .widthMode = violet_ui::TextWidthMode::Fixed});
    },
    .measureBody = [&](float width) {
        return violet_ui::MeasureText(ui, description,
            {.layout = violet_ui::TextLayout::Wrap, .width = width,
             .widthMode = violet_ui::TextWidthMode::Fixed}).preferred.height;
    }};
violet_ui::Card(ui, "description", slots,
    {.width = l::Dimension::Fill(), .height = {l::Sizing::Auto}});
// Fixed height: .height = l::Dimension::Fixed(240)
// Remaining space: .height = l::Dimension::Fill()
```

CardSlots retains header/body/footer drawing callbacks and adds optional measureHeader/measureBody/measureFooter. Auto height and MeasureCard require pure measures for all present sections; explicit footerHeight can replace measureFooter. Fixed/Fill still accept unmeasured drawing slots and allow measurements per section.
Measures receive actual content width and return content height in LU, excluding Card padding, dividers, section gaps and rails. They never submit widgets or change application state. Drawing reads the same content width from current AvailablePx, matching fonts and wrapping. Measurement may repeat; drawing runs at most once per frame and may be skipped when fully clipped.

`MeasureCard(ui, allocatedWidth, slots, options)` returns the complete natural border box. It neither reads cursor/parent space nor writes caches, and does not apply options.width/height: allocated width is explicit and final height constraints belong to the parent layout or Card dimensions.
Measurement follows native child pixel allocation; natural height rounds upward to prevent first-frame clipping at fractional wrapping boundaries. Body width already excludes its default scrollbar rail; do not deduct it again.

For parent-arranged rectangles, use `Card(ui, id, sizeLU, slots, options)`. Explicit sizeLU overrides options.width/height while sharing the same layout/drawing implementation. Zero width stays zero; body below native minimum size creates no child.
The title overload remains. Fixed/Fill footers without measureFooter/footerHeight retain preceding-frame convergence starting at zero; measured footers allocate immediately. Callbacks and text views are synchronously borrowed.

## Generic Grid and masonry

`meldra/layout/Grid.h` belongs to shared/Layout. Like Row/Column/Box, it only measures and allocates geometry. It paints nothing and owns no theme, IDs, input, scroll or business state.

`Grid(nodes, availableWidth, options)` returns a GridLayout measured and arranged at natural height. Nodes can represent arbitrary components, plain text or nested layouts.

| Option | Behavior |
|---|---|
| minimumColumnWidth=280 | Choose columns using actual content width; narrower space uses one column at actual width without shrinking fonts |
| maximumColumns=0 | Zero means unlimited; positive values cap column count |
| gap=16 | Plain LU geometry; zero disables spacing, adjacent items only; callers may pass theme spacing |
| mode=Rows | Source-order rows; automatic-height items stretch to their row maximum, partial rows left aligned; explicit heights and min/max remain |
| mode=Masonry | Assign each source item to the shortest column, leftmost on ties, preserving natural heights |
| box | Standard margin/border/padding; availableWidth includes margin, deducted once |

```cpp
std::vector<l::Node> items(2);
items[0].measure = [&](float width) { return violet_ui::MeasureCard(ui, width, slots); };
items[1].measure = [&](float width) {
    return violet_ui::MeasureText(ui, plainText,
        {.layout = violet_ui::TextLayout::Wrap, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed}).preferred;
};
auto grid = l::Grid(std::move(items), allocatedWidth,
    {.minimumColumnWidth = 240, .gap = 16, .mode = l::GridMode::Masonry});
```

root.children are rows/columns; indices[group][cell] maps to the original item. Recursively submit DrawLayout using the Border anchor for positioned subtrees. Draw arbitrary content by index and pass explicit allocated rectangles to Card. The recipe mixes Cards and plain text directly.
Hidden items are not measured and leave no space; callers follow the mapping and own stable IDs. Drawing traverses grouped rows/columns, so masonry may create column-based keyboard navigation order; shortest-column placement is not application sorting.
Rebuild after width/content changes and never retain temporary Node addresses. Grid does not scroll; compose outer height constraints, clipping and scrolling. Minimum sizes survive insufficient space and root.overflow reports overflow.
