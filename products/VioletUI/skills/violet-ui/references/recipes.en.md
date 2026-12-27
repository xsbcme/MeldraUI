# VioletUI · Usage and recipes

[中文](recipes.md) | **English**

VioletUI 0.15.0 is the complete dark product. These references cover only it and its public shared mechanisms, without implying another style has the same components.

## Frame and state

- Keep Runtime, Context, MenuState and business values alive across frames. Components return intent or modify caller values; handle business commands outside drawing.
- For real windows: forward input, BeginFrame → DrawMenu → End → submit RenderFrame → Present. DrawMenu owns its StyleScope; standalone controls need a StyleScope and actual container.
- Use the current system window DPI and client size. Pass component dimensions in LU, without additional application scaling. Fixed display metrics in example mains are headless fixtures only.
- Separate stable IDs from labels. spans/string_views and slots are synchronously borrowed; never retain temporary addresses. Input buffers are writable, fixed-capacity and zero-terminated.
- Edit a GetTheme copy and call SetTheme outside every active StyleScope for that instance. Configure only this product; do not add cross-product widgets or global themes.

## Parameters and results

| Parameter | Contract |
|---|---|
| `ui` | Reference to this product Context and its Runtime; contexts from different products are not interchangeable. |
| `id / instanceId` | Stable zero-terminated identity, unique within its scope; avoid changing labels and reorderable indices. |
| `width / sizeLU` | 96-DPI logical units. Read each declaration for zero, negative inheritance sentinels and minimum dimensions. |
| `buffer / value / state` | Caller-owned mutable data; Input needs zero termination and optional<int> represents an empty Select. |
| `options / spans / slots` | Options configure this call; spans, text views and slots are borrowed only synchronously. |
| `result` | Read each function for activation, change, submission or dismissal semantics; there is no global event or binding registry. |

## Composable recipes

### Menu shell, card and theme

Compose six pages including fixed tabs, independently scrolling content and a fill Table. Submit dialogs in the separate overlay slot. ConfigureAppearance runs outside drawing scopes. The menu recipe demonstrates custom branding and navigation icons, a fixed expanded width and caller-owned collapse preference; the application persists that preference outside drawing.

[Menu.h](../assets/recipes/Menu.h)

### Form with caller-owned values

Compose Form/FormItem, Input, Switch, Slider, InputNumber and Select. Pure Measure slots size taller fields; Save only sets a caller-owned request.

[Settings.h](../assets/recipes/Settings.h)

### Color popover, confirmation and message

ColorField displays and edits the current color. Submit confirmation in overlays; consume/reset business requests outside drawing.

[Overlays.h](../assets/recipes/Overlays.h)

### Pagination and application data slicing

Pagination changes page/size only. The application consumes refreshRequested and fetches/slices records using GetPaginationInfo.

[Pagination.h](../assets/recipes/Pagination.h)

### Fixed tab header and scrolling content

Tabs.height=0.f fills a non-scrolling parent: Menu.pageScroll=false or Card.bodyScroll=false. Selection is caller-owned; arrow browsing in narrow space does not change the selected pane.

[Tabs.h](../assets/recipes/Tabs.h)

### Stable row keys, custom cells and table pagination

Table.height=0 fills a bounded non-scrolling parent; only body rows scroll vertically and the header follows horizontal scrolling. Automatic columns share remaining width by weight within min/max bounds. Fixed-width columns default to centered text and may pin to either edge while the center overflows horizontally. Callers filter, slice and own single/multiple stable-key selection; current-page select-all preserves off-page keys. Tag/Button cells record intent only. Explicit slot height or pure measure avoids natural one-frame convergence; slots run once without business work. See the accompanying Table guide. Search uses prefixIcon=IconName::Search; footerStart shows selection statistics and footerEnd contains Pagination. Default header labels are Small, body text is Body, and default text is vertically centered.

[Table.h](../assets/recipes/Table.h)

### Card sizing and generic Grid layout

The same Card uses height=Auto for natural height with pure content measurement. Generic Grid switches Rows/Masonry and mixes Cards with plain text; hidden items leave no slot and outer scrolling bounds the page.

[CardLayouts.h](../assets/recipes/CardLayouts.h)

Copy the assets directory while preserving its structure. `Recipes.cpp` includes `recipes/Menu.h`. `Frame.cpp` is the minimal headless example. These programs generate render data without opening a window or presenting pixels.

API declarations: [API](api-index.en.md)
