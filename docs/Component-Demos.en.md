# Component demos

[中文](Component-Demos.md) | **English**

VioletUI has 16 pages shared by DX9, DX11, DX12 and Vulkan. Run `RunDemo.cmd Dx11 Debug`; page 0 (style standard) opens by default. To select a page, launch the executable directly with `--page=N`. Scripts do not forward these extra arguments. Page changes reset body scrolling; card/body scrolling is enabled only on overflow.

| Page | Category | Contents | examples/component-demo/pages location |
|---|---|---|---|
| 0 | Foundation | Palette, spacing/font/radius scales, borders, motion, overrides and inheritance | foundation/StyleControls |
| 1 | Layout | Box model, Row/Column/Box, Spacer, nesting, wrapping, move/resize toggles | layout/LayoutExamples |
| 2 | Containers | AutoResizer, Scrollbar, two-axis scrolling, fixed/natural-height Card, generic Grid/explicit masonry, Collapse | layout/ContainerControls |
| 3 | Actions | Button variants, selection/disabled, Icon, IconButton, CloseButton | basic/Actions |
| 4 | Display | Text, wrapping/ellipsis, Avatar, Tag, Badge, Divider | basic/Display |
| 5 | Inputs | Input, clear/password/read-only, Textarea, InputNumber, Slider | form/Inputs |
| 6 | Selection | Switch, Checkbox/Radio groups, Segmented, Select and empty/disabled cases | form/Selection |
| 7 | Color | ColorSwatch/ColorPicker/ColorField, HEX, RGB/RGBA, opacity, read-only/disabled and responsive inputs | form/ColorControls |
| 8 | Forms | Form/FormItem, labels, nested disabling, required/help/message and caller validation | form/Forms |
| 9 | Navigation | NavigationMenu/Group, orientation, Dropdown, Tabs/TabPane | navigation/Navigation |
| 10 | Pagination | List linkage, page size/jump, zero/disabled, automatic simple mode/restoration | navigation/PaginationControls |
| 11 | Feedback | Progress, Spinner, Loading, Empty slots, Alert | feedback/Status |
| 12 | Popovers | Tooltip, custom/nested Popover and composed color selection | overlays/PopoverControls |
| 13 | Messages/dialogs | Message API/icons/three-item limit/grouping, centered movable Dialog, ConfirmDialog | overlays/OverlayControls |
| 14 | Composition | Local workspace settings, preview and linked parameters | composition/Workspace |
| 15 | Table data | 360 stable-key records, none/single/multiple selection, weighted automatic columns/min/max widths, Tag/Button cells, filters/toolbar/fixed Pagination | data/TableControls |

Each page owns its example state without depending on DemoState or another page. DemoMenu composes states and dispatches a static catalog of label, description, icon, draw and optional overlay callbacks. Named DemoPage indices and compile-time ordering checks keep the catalog coherent. Product Page.icon is caller-provided.

DemoCards handles responsive arrangement only. All cards in one group go through one Cards layout, in source order, left-to-right then top-to-bottom. Two columns require at least 600 LU plus the theme gap; smaller widths use one column. Odd last cards stay left; hidden cards leave no hole. Rows advance by the previous row's maximum height plus one gap. This is not a masonry layout.

Workspace keeps meaningful general/parameter groups separated by its actions/divider. Pagination keeps its full-width composition example and groups the remaining cards. Form configuration scopes are inside card content rather than splitting one logical card group into separate layout calls. Card header/footer stay fixed and body scrolling is independent; measurement never replays content.

Table fills a bounded page; only this component-demo page sets `MenuOptions.pageScroll=false`. Only Table rows scroll vertically; the header follows horizontal scrolling while filters, toolbar and pagination footer stay fixed. Automatic columns share remaining width by weight within min/max bounds and overflow horizontally when narrow. Current-page select-all preserves off-page stable keys; callers own filtering, slicing and action requests. Pure slot measurement avoids natural one-frame convergence; slots run at most once per frame without business work. See the [Table recipe](../products/VioletUI/samples/recipes/Table.h) and [guide](../products/VioletUI/docs/Table.en.md). Inside bounded Tabs set `TabsOptions.bodyScroll=false`.

## Automated coverage and limits

Outer demo pages continue to use aligned rows. The mixed-content generic Grid example inside Containers explicitly toggles shortest-column masonry without changing other pages' default arrangement.

The default smoke is configured to visit every page for 24 frames: 384 frames for the 16-page catalog. Duration is calculated from the C++ catalog; `--frames=` overrides it. It includes body scrolling, width reduction/restoration, messages and nested dialog paths. The catalog count does not establish validation of the new Table page; smoke coverage is not an exhaustive manual interaction review.

VioletUI.Demo.Content is an internal content target shared by the four hosts and DemoLayout tests; product libraries do not depend on it. The current catalog contains 16 pages. DemoLayout uses actual menu child geometry for single/two-column widths, fractional gaps, scrolling/hidden items, workspace tabs and 96/120/144/192/96 DPI round trips, with Table treated as a separate fill page. See Validation (`docs/Validation.en.md`, full workspace) for recorded passing evidence and limits.

SlateUI.Demo.Dx11 is an independent two-page architecture sample for its own Button/Input/Select/Card/Menu subset. It reuses host mechanisms without depending on VioletUI, and is not a second complete component library.
