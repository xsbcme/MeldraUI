# Tabs and scrolling

[中文](Tabs.md) | **English**

Tabs borrows a TabPane list and a caller-owned `int selected`. Values and IDs must be unique; stable IDs are separate from labels.
Only the selected content slot runs, once in a visible allocation. Unknown selections are preserved without content. The return value reports a user selection change in this frame only.

Headers stay on one row. Overflow shows arrows on both edges; an arrow is disabled at its boundary. Widening hides both arrows.
Each arrow scrolls about 80% of the viewport without selecting a different pane. Selection, width, text/theme geometry changes and reappearance reveal the active tab.
Manual browsing persists until such a change. A tab wider than the viewport retains its readable font size and reveals its leading edge.
Native keyboard navigation focuses tabs and reveals them; Enter/Space activates. Disabled tabs are skipped. Ancestor disabling applies to arrows, headers and content.
Scroll targets apply at native child begin; initial appearance, selection and keyboard reveal converge by the next frame.

| Parameter | Default | Meaning |
|---|---|---|
| TabsOptions.disabled | false | Disables arrows, tabs and selected content; ancestor policy wins. |
| TabsOptions.height | nullopt | Natural inline content; follows any parent scrolling. |
| TabsOptions.bodyScroll | true | Whether bounded panes use Tabs-owned scrolling. false supplies a stationary clipped allocation for components such as Table. Unused in natural-height mode. |
| height = 0.f | — | Fills remaining parent height; fixed header with independently scrolling content. |
| height > 0 | — | Total LU height including header, theme gap and content; maximum 100000. |
| MenuOptions.pageScroll | true | false supplies a fixed page allocation whose contents own scrolling. |

A fixed header needs a bounded non-scrolling parent, otherwise the whole Tabs still moves with that parent. In a menu:

```cpp
violet_ui::DrawMenu(ui, "menu", pages, menuState, display,
    [&](violet_ui::Context &context, int page) {
        violet_ui::Tabs(context, "tabs", panes, selected, {.height = 0.f});
    }, {.pageScroll = false});
```

In Card, set `CardOptions.bodyScroll=false` and submit `Tabs(..., {.height=0.f})` in its body slot.
For components such as Table that own body scrolling, use `Tabs(..., {.height=0.f, .bodyScroll=false})` to avoid an outer scroll area.
If the allocation cannot fit content, no zero-height native scroll area is created and the slot is skipped. Each pane retains its own content scroll position.
Real child regions own clipping and hit testing; the fixed header is not simulated with an overlay.

Geometry and colors inherit the product Theme: `components.tabs` gap, radius, padding, indicatorWidth and contentGap, plus button measurement, icons and interaction feedback.
Dimensions use LU with one system DPI conversion. Selection and business values remain caller-owned; Context owns short-lived scrolling interaction state, isolated by stable IDs.

Compiled compositions: [Tabs.h](../samples/recipes/Tabs.h), [Menu.h](../samples/recipes/Menu.h). Declarations: [navigation API](api/navigation.en.md), [containers API](api/containers.en.md).
