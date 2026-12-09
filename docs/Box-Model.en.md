# Shared box model and nested layout

[中文](Box-Model.md) | **English**

Status: December 1, 2026. VioletUI 0.12.0 and SlateUI 0.3.0 use this contract. Geometry belongs to engine-neutral shared/Layout; products implement their own visuals.

## One geometry source

```text
margin box: complete footprint allocated by the parent
└─ border box: component boundary; width/height/min/max refer to this size
   └─ padding box: inside the border
      └─ content box: space available to descendants after padding
```

BoxModel.h defines Size/Rect/Insets, BoxModel, and BoxRects. Layout.h reuses those types. BoxModel contains only margin/border/padding; colors, radii, shadows, textures, and motion belong to product Theme/components.

Spec.box holds input edges. Node.box holds the four rectangles produced by Arrange. ResolveBox takes a margin box and resolves inward using the same saturating Inset algorithm. Coordinates and sizes are LU. There is no duplicate legacy rect or padding storage.

## Sizing contract

- Width/height/min/max describe the border box; margin is extra. A 100-wide box with 1-unit left/right borders and 12-unit padding has 74 units of content. With 8-unit left/right margins its external footprint is 116.
- Preferred size and leaf measure return natural content size. Auto adds border/padding, applies constraints, and adds margin. When an entire widget is treated as an opaque leaf, use its complete measured size and do not add its internal padding again. Compose an outer Box for extra decoration or space.
- Measure's availableWidth and result include margin. A leaf callback receives its actual content width. Measurement may repeat during flexibility/wrapping and must not draw widgets, invoke business actions, or mutate state.
- Arrange accepts an allocated margin box. Growth/shrinkage changes border dimensions, not margins. Min/max exclude margin; preserving a minimum can produce overflow.
- Row wrapping, alignment, Stretch, and Justify account for margins. Do not subtract edges again from native Available that already excludes them.
- Gap separates visible direct children only. Margins, padding, and gap are independent. There is no margin collapsing, negative/auto margins, percentage unit, or CSS string parser.
- Hidden nodes consume neither size nor gap; Arrange clears the entire hidden subtree's boxes and overflow.
- Excessive edges saturate content dimensions at zero while keeping origins within their parent boxes, and report overflow rather than negative dimensions.
- Leaves cannot have children. Row/Column/Box cannot use leaf measurement callbacks. Box wraps one child, which may itself be a Row/Column.

The root bounds are already allocated by its caller; the parent/caller constrains root size. Geometric overflow is distinct from ScrollArea's actual submitted content and scroll range.

## Composition example

Use within an active FrameScope and product StyleScope/menu content. Include `<violet_ui/Layout.h>` and `<violet_ui/widgets/Button.h>`:

```cpp
namespace l = meldra::layout;
const auto &theme = ui.GetTheme();
l::Node button;
button.preferred = violet_ui::MeasureButton(ui, "Action").preferred;
button.spec.width = l::Dimension::Fixed(120);
button.spec.height.shrink = 0;
auto root = l::Box(
    l::Row({button, button}, {.gap = theme.spacing.sm, .wrap = true}),
    {.box = {.margin = l::Insets::Uniform(theme.spacing.xxs),
             .border = l::Insets::Uniform(theme.border.width),
             .padding = l::Insets::Uniform(theme.spacing.md)}});
const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
l::Arrange(root, {0, 0, width, l::Measure(root, width).height});
violet_ui::DrawLayout(ui, root, [&](size_t, const l::Rect &, meldra::Vec2) {
    violet_ui::DrawLayout(ui, root.children[0],
        [&](size_t index, const l::Rect &area, meldra::Vec2) {
            violet_ui::Button(ui, index == 0 ? "first" : "second", "Action", area.width);
        }, l::LayoutAnchor::Border);
});
```

Pure boxes do not paint backgrounds or borders. A product paints those using root.box if needed. Row/Column/Box constructors simply create Node values; they do not register retained parents, DOM objects, or global layout state.

## Drawing anchors, hit testing, clipping

DrawLayout defaults to mapping the current cursor to root.box.margin. Each visible direct child callback executes once with its cursor at the child's border box. The callback Rect is the border box in LU; the size argument is in drawing pixels. The root reserves its flow footprint once. A hidden root neither draws nor reserves space.

When recursively submitting an already positioned child, use `LayoutAnchor::Border`: the parent already positioned its border origin, so its margin must not be added again. A new independent local layout keeps the default Margin anchor. No global call-stack inference is used.

Widgets submit their own hit regions from the border box; margin does not enlarge input automatically. Box creates no invisible item, native window, focus ownership, or clipping. Compose ChildContainer/ScrollArea/Scrollbar for clipping and scrolling, or an outer Container for movement/resizing.

DrawLayout does not scale stored Nodes. ScaleContext converts LU to drawing pixels once. Ancestor clipping and engine item clipping still apply. Layout, measurement, and actual component rendering have separate responsibilities; content is not executed twice to measure it.

## Product integration

- VioletUI Card resolves theme padding once, allocates fixed header/footer and scrolling body, and uses matching native padding only to establish the same content/clip region. Natural footer measurement may converge next frame.
- SlateUI Card uses ResolveBox for header/separator width and remaining body height.
- VioletUI Dialog includes its painted border in geometry; disabling the surface does not leave an invisible product border. Zero-height body allocation does not turn into native fill behavior across header/footer.
- FormItem composes Column, field row, and description text with a left margin instead of duplicating cursor arithmetic.
- Examples use Spec.box.padding and Node.box.border, with explicit Border anchors for positioned recursion.

## Migration

| Legacy | Current |
|---|---|
| node.spec.padding | node.spec.box.padding |
| node.rect | node.box.border |
| One arranged rectangle | node.box.margin / border / padding / content |
| Default nested DrawLayout on positioned child | Explicit LayoutAnchor::Border |

No compatibility fields or parallel layout engine are retained. Sharing geometry does not constrain a product's visual shape, decoration, interaction, or composition.
