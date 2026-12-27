# Component standard

[中文](Component-Standards.md) | **English**

Applies to independent style products as of December 1, 2026. VioletUI 0.12.0 is the full current implementation; SlateUI 0.3.0 validates a small subset.

## Standardized scope and ownership

Standardize names, responsibilities, composition, data ownership, disabled behavior, and layout meaning. Each product implements complete widgets and visuals in its own namespace/source. There is no shared complete Widgets library, required base class, or runtime product-skin registry.

Component boundaries use familiar frontend organization: Form/FormItem, Card, Input/InputNumber, Switch, Slider, spacing. This does not imply Vue reactivity, DOM, CSS, JavaScript models, or full compatibility with another library's API. Product-owned token rules are in the [style standard](Style-Standards.en.md).

| Layer | Examples | Responsibility |
|---|---|---|
| Pure layout | Row/Column/Box, edges, gap, Spacer | Measurement, nesting, geometry; no input or visuals |
| Basic widgets | Button, Input, Switch, Slider, Text, ColorPicker, Avatar, etc. | Own local interaction/display and appearance; no form labels or page actions |
| Selection groups | CheckboxGroup, RadioGroup | Options, typed multiple/mutually exclusive values |
| Content composition | Tabs/TabPane, Collapse/CollapseItem | Headers, selected/expanded slots, inherited disabled state; no routing |
| Pagination | Pagination and helpers | Caller page/size, navigation, total, sizes, jumper; no fetching/list storage |
| Attached display | Badge | Count/dot around a content slot with explicit allocation |
| Floating composition | Popover | Reference/content, optional surface, nonmodal mechanism |
| Styled container | Card | Surface, edges, clipping, header/body/footer; no fixed business fields |
| Shared Scrollbar | UiRuntime Scrollbar | Safe content viewport, reserved rails, input/paint/visibility; product supplies colors |
| Form scope/item | Form / FormItem | Configuration/disable propagation and arbitrary labeled field composition |
| Product shell | Menu | Navigation, selected page, content region, appearance |
| Application/example | Caller | Business values, field dependencies, visibility, commands, page composition |

Gap separates children; Spacer occupies fixed/remaining space. Avoid page-specific SettingRow substitutes. Each component has a public header and implementation; integer/float overloads share one responsibility. Widgets.h aggregates basics without implementation. Basic widgets do not depend on Form/Card/Menu/examples.

Use typed caller values, stable IDs separate from text, and Context-owned temporary UI state. No universal Widget base, global business registry, shared complete widget factory, or void* model store. Different products follow the same semantics without mechanically identical internals.

## Scroll containers

Low-level ScrollArea provides clipping, native scrolling and optional overlay bar geometry. Shared Scrollbar owns the safe content viewport, rail geometry, hover policy and painting; products supply colors. Each enabled axis reserves thickness + 2 * inset LU (8 LU by default) inside the outer allocation and outside content, even without overflow. Available content size, clipping and hit bounds exclude the rails from the first frame; visibility never changes layout and callers need no scrollbar padding. Bars default to 4 LU and show on region/descendant hover or throughout dragging, only when content overflows. Each content slot runs once. Wheel input uses native state, including nested edge handoff; individual containers need no event handlers.

## Form and FormItem

Form supplies disabled state, label placement/width, and item gap. FormItem accepts one/several widgets, display, or nested containers. It does not infer field types or capture an entire row. Auto placement responds to allocated LU width; Left/Top are explicit. Empty labels reserve no label width/gap. Local placement options override defaults; itemGap=-1 inherits and zero removes the gap.

FormContext is synchronous and borrowed; never retain it. Ancestor disabled scopes dominate inner forms/items/widget options. A descendant cannot re-enable an ancestor-disabled control. Business data and dependencies remain ordinary caller C++ values.

FormItemSlots optionally provides pure measure and interactive content. Measure receives actual allocated field width and returns preferred height, at most once per FormItem invocation. Positive contentHeight wins and skips measure. If neither is supplied, use the single-line default. Content executes once. Use MeasureTextarea/MeasureInput/etc. with actual allocation, not a hardcoded width or replayed widget.

Required/status/help/message display caller validation results; message wins over help. Default FieldStatus inherits FormItem; explicit field status overrides and restores on exit. Form does not own models/rules, auto-validation, submit, rollback, or resetFields.

## Card

VioletUI Card width/height reuse shared Dimension (Auto/Fixed/Fill and min/max). CardSlots combines drawing and optional pure measurements. Natural height requires measures for present sections; MeasureCard returns only the natural border box at an allocated width. Measurement/drawing share Box/Column and Divider trees. Fixed/Fill cards retain the cache contract for unmeasured footers.
Grid/masonry is a generic shared/Layout strategy composing Row/Column and box geometry for equal-height rows or shortest-column placement with original-item mappings. It has no dependency on Card or other components, retains no business/input state and never replays drawing slots.

Optional header/body/footer slots have separate ID scopes and execute synchronously in order at most once when usable. Empty title reserves no title section. Header/footer remain fixed; only body scrolls on actual overflow. Zero body allocation must not become native fill behavior. Missing footer reserves no area. Natural footer height can converge next frame; explicit footerHeight reserves a known LU size. Never replay content to eliminate this convergence.

Card accepts LU size and may nest or work outside DrawMenu in StyleScope. DrawLayout Rect is LU; its size argument is drawing pixels and must be converted before passing to Card. bodyScroll=false clips and lets wheel input flow outward. Card does not register fields or own business data.

## Activation, focus, and measurement

Button activates on release/keyboard activation. Value controls report actual change. InputResult separates changed/submitted/cleared; ConfirmDialog/Pagination have typed results. Components execute no application I/O or business commands.

Persistent selected state differs from hover/press, visible navigation focus, and active editing. Primary is an action variant, not selected data. Mouse clicks can retain navigation identity without a focus outline; focus loss hides FocusVisible feedback without clearing selection. Active text-editing feedback has its own lifetime. Host/disabled Alpha apply once each.

A slot supplies content; its host owns any padding, reserved space and gaps between direct sections.
Measure at the same content width used for drawing. Internal geometry overrides must not leak into slot
flow. The slot owns child arrangement and may set its own gap; do not replay it for measurement.

Measure functions submit no item, change no data, and never execute interactive slots. Measurement, hit regions, and painting share resolved tokens/readable minimums. Fixed zero width remains zero rather than auto width.

## Color, text, avatar, and tooltip

ColorPicker owns HSV logic, SV/hue/alpha planes, preview, and channel inputs, using neutral pointer-plane interaction. Gray/black preserve hue/saturation continuity. The inline panel writes changes immediately, needs no completion button, and can be wrapped in Popover without owning a popup itself.

Text tone/layout/size/alignment are explicit. Left/Center/Right align each rendered line inside allocated width, including wrapping, without changing measured height. Inherited/body/small/title/brand sizes use matching measurement/drawing fonts and restore surrounding state.

Avatar accepts Runtime ImageHandle, never GPU addresses. Runtime copies CPU RGBA8; adapters upload it. Products implement their own mesh/shape. Badge/interaction compose separately.

Tooltip attaches to the preceding item, displays text, and does not take focus or accept interactive content. Interactive colors/inputs/actions belong in Popover.

## Popover

Reference/content callbacks are borrowed for this frame, never stored, and each executes once. ContentWidth is LU; outer width includes padding. The product surface is optional. padding=-1 inherits; zero removes padding. Select dropdowns match the actual trigger frame, excluding separate clear buttons; Pagination sizes follow the same rule. Do not add padding twice. Extremely narrow widths retain documented minimums and use floating bounds constraints.

Nonmodal layers clean only owned popups when disabled, clipped, omitted, unfocused, or destroyed. Reuse engine popup/focus/nesting ownership rather than a second persistent open/input stack.

## Messages, dialogs, and confirmation

MessageService belongs to Context, copies text, and permits UI-thread queuing outside frames. DrawMenu submits once after content/overlays. Use one message host per Context per frame and separate Contexts for independent menus. At most three notices are retained; a fourth immediately evicts the oldest, including persistent/hovered items. Grouping by type/text increments count and resets time without adding/reordering. Timers advance only while displayed and pause on hover/focus loss/omission. Shared overlays do not own notices/timers/colors.

Caller DialogState owns open/Placement. Each opening centers inside menu bounds; background dragging is optional and bounded. Focus loss cancels dragging while preserving open state/data/placement/nested modals. Focus restoration neither recenters nor generates a result. Omission/destruction cleans owned layers; resumed submission observes cleanup.

Submit Dialog in DrawMenu's overlay callback. Header/content/footer run once; Column/Row allocate fixed ends and a flexible scrolling body with zero minimum. Surface/backdrop/padding/close/Escape are independently configurable. Current dialogs have configured size, not interactive resize. Menu-shaped geometry/backdrop does not create per-menu input modality: native modality blocks ordinary windows in the same engine context.

CloseButton draws/activates a geometric cross and does not close anything itself. DialogActions composes Button and layout: cancel first, primary last, right aligned, wrapped when needed. Pure measurement reserves footer height. It returns a same-frame action without closing or executing work.

ConfirmDialog composes Dialog/Text/DialogActions. Results None/Confirmed/Cancelled/Dismissed occur once; explicit cancel differs from cross/Escape/lifecycle dismissal. External open=false is a caller command, not synthesized cancellation. No stored callback, Promise, async confirmation service, or global dialog manager is provided. See overlays (`products/VioletUI/docs/Overlays.en.md`).

## Pagination

Caller PaginationState holds one-based currentPage and positive pageSize. GetPaginationInfo purely derives valid page/count and inclusive range; empty data has 0/0 range and one inactive page. Borrowed typed parts Total/Sizes/Previous/Pager/Next/Jumper occur at most once; empty layout occupies nothing.

Pager preserves current/first/last with bounded-count ellipses; pagerCount is odd 5..21 including ellipses. Sizes composes Popover/Button and resets to page one after user size changes. Jumper uses Enter-committed InputNumber; invalid/overflow text does not change data. Total-driven normalization reports once even when disabled/hidden. No list/fetch/callback state is owned.

Layouts containing Pager switch directly to single-line compact current/total mode when full natural width does not fit, retaining configured previous/next only. No progressive folding or wrapping. Restored width restores parts and IDs without changing values. Layouts without Pager preserve their parts. Extremely narrow space retains readable geometry for parent clipping/scrolling. See pagination (`products/VioletUI/docs/Pagination.en.md`).

## Input, selection, feedback, navigation

- **Input** uses writable null-terminated caller buffers. changed means actual edits, submitted means Enter, cleared means clear activation. Read-only allows selection but not edit/submit/clear; disabled follows ancestors; password is single-line hidden display.
- **Textarea** is separate multiline editing: Enter inserts newline, LU height defines viewport, native overflow scrolls.
- **InputNumber** int/float define range, step, precision, and Enter commit. Passive drawing does not normalize. Valid edits/steps clamp; incomplete/nonfinite/overflow text does not write. Enter mode keeps native drafts; Escape/focus loss do not commit. Steps act immediately; zero step/narrow width hide step buttons.
- **Select** uses optional<int>; IDs/values must be unique. Unknown values remain with placeholder display; empty options show a hint. Read-only/disabled cannot open/clear. Native navigation handles activation/Escape. No search/multi-select/virtualization yet.
- **Dropdown** returns an optional same-frame command ID; no selected value, stored business callback, or command execution.
- **NavigationMenu/Group** provide horizontal/vertical selection, icons/icon-only mode, and titled synchronous groups. Collapse handles nested expansion; no router/page/shell/scroll policy.
- **Icon/IconButton** separate vector drawing from activation. Callers add Tooltip/text for meaning.
- **Spinner/Loading** separate activity display from tasks. speed=0 pauses; Loading supplies bounded content, optional blocking disable propagation, local clipped overlay, and no background work.
- **Empty** centers default icon/description and supplies illustration/actions slots. feedback gap separates present sections. Natural height excludes parent vertical alignment/background. Slots receive full LU width and arrange once; MeasureEmpty measures defaults, not arbitrary slots.
- **Alert** is persistent flow feedback with tone/icon/description/optional close intent; caller owns hiding. Message is transient and Dialog is modal.

## Table data presentation

- Table borrows typed rows, columns and stable keys with caller-owned selection. It does not retain business records, query, filter, sort, page or execute commands.
- The frame fills a bounded parent. Filters, toolbar, header and footer remain stationary; only rows scroll vertically. The header follows horizontal body offsets. Compose Pagination in the footer and disable outer scrolling, including bounded Tabs.bodyScroll.
- Explicit widths respect min/max. Automatic columns start at their minimum and distribute surplus by positive weight, redistributing after a maximum is reached. Minimum-width overflow scrolls horizontally.
- None/Single/Multiple use stable keys rather than indices. Current-span select-all changes eligible current rows only and preserves other keys; deletion and mode-change policies remain caller-owned.
- Region/header/cell slots run synchronously at most once. Pure measurement or explicit heights avoid one-frame natural-region convergence. Cell controls retain independent input ownership.
- Product Theme and layout remain product-owned. The private unstyled grid supplies cell clipping, exact column allocations, row input and local painting; native limits stay in the engine.

## Geometry and extension acceptance

Products share border-box/anchor rules. Opaque widget leaves use complete measured size without duplicate internal node padding; extra edges use an outer Box. Card/Dialog/FormItem use one geometry source.

Before adding a component, define owner/layer, input/results, tokens, measurement, slot lifetime, disabled/focus, narrow-width and DPI behavior. Demonstrate it in the proper category and add focused behavioral checks. New styles reimplement these semantics independently; SlateUI's subset is not a complete second library.
