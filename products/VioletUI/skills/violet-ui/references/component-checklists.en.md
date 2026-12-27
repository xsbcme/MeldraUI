# Component checklists

[中文](component-checklists.md) | **English**

Read only affected rows, then the linked API. Shared contracts: LU once, stable IDs, caller-owned state, pure measurement, single content submission. After a verified issue, update its row in docs/usage.json; regenerate instead of editing this file.

## Context, theme and utilities

| Component | Check |
|---|---|
| [Context](api-foundation.en.md) | ☐ Bind to Runtime; persist across frames on its UI thread. |
| [Style](api-foundation.en.md) | ☐ Standalone controls need StyleScope and a container; exit restores font/style. |
| [Theme](api-foundation.en.md) | ☐ Edit a GetTheme copy; SetTheme outside all scopes of that Context. |
| [Version](api-foundation.en.md) | ☐ Check actual package, headers and linked libraries; skill updates do not update SDKs. |
| [Widgets](api-foundation.en.md) | ☐ Basic-widget aggregate only; explicitly include component headers such as Table. |
| [ControlSize](api-foundation.en.md) | ☐ minimum/preferred use scoped-font LU; match measurement and drawing options. |
| [FieldStatus](api-foundation.en.md) | ☐ Displays caller validation results; does not validate. |

## Basic display and actions

| Component | Check |
|---|---|
| [Text](api-basic.en.md) | ☐ Use Fixed for allocated widths, including zero; match measured font, width and layout. |
| [Icon](api-basic.en.md) | ☐ Check available IconName values; dimensions use LU. |
| [Button](api-basic.en.md) | ☐ Activation, selected and Primary are independent; width=0 is natural, not fill. |
| [IconButton](api-basic.en.md) | ☐ Glyph size differs from hit area; compose Tooltip for explanation. |
| [CloseButton](api-basic.en.md) | ☐ Returns close intent; caller updates visibility. |
| [Avatar](api-basic.en.md) | ☐ Use an ImageHandle from the owning Runtime, never a GPU address. |
| [Divider](api-basic.en.md) | ☐ Includes a small vertical inset; avoid duplicate spacing. |
| [Tag](api-basic.en.md) | ☐ Read-only single line; exact first-frame alignment needs natural height, not guessed text height. |
| [Badge](api-basic.en.md) | ☐ content runs once; layout reserves badge overhang, so avoid extra compensation. |

## Forms, input and selection

| Component | Check |
|---|---|
| [Input](api-forms.en.md) | ☐ Writable zero-terminated buffer; distinguish changed/submitted/cleared; prefix icons do not search. |
| [Textarea](api-forms.en.md) | ☐ Writable zero-terminated buffer; measure actual width with matching options. |
| [InputNumber](api-forms.en.md) | ☐ commitOnEnter controls public value updates; integer bounds/step must be integral. |
| [Keybind](api-forms.en.md) | ☐ Caller owns optional binding; release commits, Esc cancels; conflicts and Hold/Toggle are application policy. |
| [Switch](api-forms.en.md) | ☐ Persist bool; return indicates change, not current state. |
| [Slider](api-forms.en.md) | ☐ Continuous drag, no input popup; minimum 40 LU, value badge hidden below 100 LU. |
| [Checkbox](api-forms.en.md) | ☐ Caller owns checked state; distinguish checkbox changes from table-row activation. |
| [Radio](api-forms.en.md) | ☐ Share one selected value per group; give each option a stable unique ID. |
| [Segmented](api-forms.en.md) | ☐ Narrow width becomes vertical; unknown selection does not silently select the first item. |
| [ColorPicker](api-forms.en.md) | ☐ Finite 0..1 RGBA; no built-in popup; alpha=false disables Alpha editing only. |
| [CheckboxGroup](api-forms.en.md) | ☐ Unknown selected values survive filtering; match wrap/gap when measuring. |
| [RadioGroup](api-forms.en.md) | ☐ Stable unique option values/IDs; match allocated width and options when measuring. |
| [Form](api-forms.en.md) | ☐ Configuration/disabled inheritance only; no model validation or business submission. |
| [FormItem](api-forms.en.md) | ☐ Measure at drawing width with matching options; contentHeight wins. Never submit controls in measure. |
| [Select](api-forms.en.md) | ☐ optional<int> represents empty selection; separate option identity from labels and application filtering. |
| [ColorRgba](api-forms.en.md) | ☐ Finite 0..1 floats; avoid passive quantization. |
| [ColorSwatch](api-forms.en.md) | ☐ Display only; use ColorPicker/ColorField for editing. |
| [ColorField](api-forms.en.md) | ☐ Measure collapsed field only; popup width includes padding; HEX validates on Enter/blur, Esc restores draft first. |

## Navigation and pagination

| Component | Check |
|---|---|
| [NavigationMenu](api-navigation.en.md) | ☐ Flow navigation only, without routing, pages or scrollbar; parent supplies allocation. ☐ iconSlot is a drawing-only Canvas callback: use its screen-pixel bounds and tint without another scale or input item. The active marker has a separate gutter; truncated labels expose a Tooltip. |
| [Dropdown](api-navigation.en.md) | ☐ reference follows single-item anchor contract; returns action on activation only, retains no selection. |
| [Tabs](api-navigation.en.md) | ☐ Unset height is natural, 0 fills bounded parent; set bodyScroll=false for Table panes; headers never wrap. |
| [TabPane](api-navigation.en.md) | ☐ Unique values/IDs; borrowed for this call; unknown selection renders no content. |
| [Pagination](api-navigation.en.md) | ☐ Caller owns page/size and data slicing/fetching; component does not fetch. |

## Data presentation and tables

| Component | Check |
|---|---|
| [Table](api-data.en.md) | ☐ Vertical center by default; align is horizontal, verticalAlign is vertical; fixed/auto columns have different horizontal defaults. ☐ Draw cell/header once per frame; pure cellMeasure/headerMeasure return natural height in LU at matching width/font/layout, excluding cell padding and business mutations. ☐ Without measures: first/invalid-width-or-DPI frame draws at top, subsequent frames align from measured height; content-height changes can lag one frame. Align the overall box; caller lays out its internals without another vertical offset. ☐ height=0 needs a bounded parent; disable enclosing Menu.pageScroll/Card.bodyScroll/Tabs.bodyScroll as applicable. Library owns body scrolling; reserved rails need no extra width deduction. ☐ rowKey is nonempty, unique, stable and borrowed from stored data; pins require explicit widths and release when space runs out; measure split footers at their allocated widths, never mix with full-width footer. ☐ Outer/cell padding is deducted; sectionGap separates sections. Slots inherit item spacing and arrange children; measure/draw at matching width and options. ☐ Use matching headers/libraries and relink for new fields; C++ designated initializers follow header order, with cellMeasure after cell/header. |

## Product menu and containers

| Component | Check |
|---|---|
| [Menu](api-containers.en.md) | ☐ Disable pageScroll when a filling child owns scrolling; submit dialogs in overlay. Navigation scrolls independently; branding, the collapse button and version information stay fixed. ☐ sidebarCollapsible defaults to false for the original icon rail. When enabled, the application sets sidebarExpandedWidth; narrow windows collapse instead of squeezing it. sidebarAutoCollapse uses sidebarBreakpoint and the minimum body allocation, hiding the toggle and reclaiming its navigation space while automatically collapsed. ☐ MenuState::sidebarCollapsed stores the manual preference only; responsive collapse preserves it and widening restores it. The application owns persistence. Toggle release updates the preference for the next frame without replaying slots. Localize sidebarCollapseLabel/sidebarExpandLabel. ☐ brandText/brandIconSlot provide a compact logo + name row with a centered logo when collapsed; brandSlot overrides the row and receives padded content dimensions in LU and effective collapsed mode, runs at most once and is clipped. Page.iconSlot/NavigationItem.iconSlot receive Canvas, a screen-pixel rectangle, alpha-inclusive tint and active: draw only, with no flow controls or input items. Page contains a callback; use const arrays rather than constexpr. ☐ With sidebarCollapsible enabled and no explicit components.menu.navigationTop, the brand-to-navigation section gap uses spacing.xl (24 LU by default) in both modes, independently of navigation item spacing. The bottom toggle defaults to a 38-LU allocation with 6 LU above and below; explicit navigationTop still controls the navigation start. |
| [Layout](api-containers.en.md) | ☐ Fill and line starts use the child allocation; nest with Border. Pure measures may repeat, interaction runs once. ☐ Manual nodes with children must set kind explicitly; prefer Row/Column/Box factories. Leaf cannot contain children and Measure throws invalid_argument. |
| [Card](api-containers.en.md) | ☐ Card(ui,id,slots,options) reuses Dimension width/height, defaulting to Fill width and Auto height. Fixed/Fill bound body scrolling; Auto may overflow into outer scrolling. min/max constrain the border box. ☐ Auto height and MeasureCard require pure measureHeader/measureBody/measureFooter for present slots. Return content height at the actual content width without padding/dividers/rails. Drawing uses current available width and runs at most once. ☐ MeasureCard returns the natural border box at an explicitly allocated width, without reading parent space or applying options.width/height. Use Card(sizeLU,slots) for parent-arranged allocations; explicit size overrides Options dimensions. ☐ footerHeight includes its divider, overrides measurement and needs no measureFooter. Fixed/Fill calls without footer measurement retain the preceding-frame cache starting at zero; measured footers allocate immediately. Only body stretches/scrolls. |
| [Scrollbar](api-containers.en.md) | ☐ Content excludes reserved rails, so do not deduct again; working drag does not prove host wheel delivery. |
| [Collapse](api-containers.en.md) | ☐ Caller owns expansion; retain stable item values/IDs after reordering. |
| [CollapseItem](api-containers.en.md) | ☐ content runs synchronously only when expanded; collapse.gap surrounds it, children use their own flow. |

## Feedback, messages and tooltip

| Component | Check |
|---|---|
| [Progress](api-feedback.en.md) | ☐ Finite fraction clamps to 0..1; display status does not complete application work. |
| [Spinner](api-feedback.en.md) | ☐ Activity indicator only; neither starts work nor reports completion fraction. |
| [Loading](api-feedback.en.md) | ☐ Composes overlay/content only; application starts/cancels tasks. |
| [Empty](api-feedback.en.md) | ☐ feedback.gap separates sections only; slots arrange children. MeasureEmpty measures defaults only. |
| [Alert](api-feedback.en.md) | ☐ Returns close intent; caller decides removal. |
| [Message](api-feedback.en.md) | ☐ Enqueue on UI thread; maximum three; duration=0 can still be evicted; DrawMenu draws once. |
| [Tooltip](api-feedback.en.md) | ☐ Submit immediately after target; text only, use Popover for interactions. |

## Popovers and modal dialogs

| Component | Check |
|---|---|
| [Popover](api-overlays.en.md) | ☐ Last reference item is anchor; width includes padding, use ContentWidth inside; closes on focus loss. |
| [Dialog](api-overlays.en.md) | ☐ Submit in menu overlay; modal scope is Runtime; remains open on focus loss. |
| [DialogActions](api-overlays.en.md) | ☐ Pure-measure actual width/labels; returns one-frame action, caller handles closing/business. |
| [ConfirmDialog](api-overlays.en.md) | ☐ Distinguish Confirmed/Cancelled/Dismissed; consume on action frame, no retained business callback. |
