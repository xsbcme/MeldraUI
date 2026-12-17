---
name: violet-ui
description: Integrate and compose VioletUI C++ menus using public components, layout, theme, caller-owned state and optional host interfaces. Use for VioletUI consumers and examples, including forms, tables, dialogs, threading and renderer integration.
---

# VioletUI usage

Use this skill with the matching VioletUI source package. It supplies API references and compilable recipes, not a renderer or the library implementation. The snapshot product/version and input digests are in [references/source-manifest.json](references/source-manifest.json).

## Before integrating or upgrading

Read the new-project and custom Win32 conversion sections in [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) before wiring a host, creating a preview or upgrading a package.

- Verify the actual CMake package/link paths and source snapshot or package digests. Updated skills do not update linked libraries; replace matching headers, Debug/Release libraries and required resources together, then relink and verify deployment.
- Map sources for Pointer, Button, Wheel, Keyboard, Text and Focus. Position/button polling does not provide wheel deltas or text. Report missing input capabilities and forward each event once through a shared host adapter rather than adding page-specific handlers.
- Custom Win32 wheel deltas come from WPARAM, not LPARAM; normalize by floating-point WHEEL_DELTA and negate horizontal deltas. Wheel LPARAM holds screen coordinates; mouse-move LPARAM holds client coordinates. Standard adapters already convert these values.
- Choose scroll ownership per page. For a filling Table use a bounded parent with MenuOptions.pageScroll=false or CardOptions.bodyScroll=false, plus TabsOptions.bodyScroll=false inside bounded Tabs. Ordinary long pages may keep page scrolling. Use allocated content widths without extra scrollbar deductions; confirm the actual package implements that contract.

## Choose the needed reference

Start with [the API index](references/api-index.en.md) ([中文](references/api-index.md)) to find the relevant header group. Read only groups needed for the task:

- Buttons, text, avatars, icons and status tags: [basic](references/api-basic.en.md).
- Inputs (including optional `InputOptions.prefixIcon`), sliders, selection, Form/FormItem, ColorSwatch, inline ColorPicker and popup ColorField: [forms](references/api-forms.en.md).
- Tabs, command dropdowns, navigation and Pagination: [navigation](references/api-navigation.en.md). For a Table pane, bound Tabs height and set `TabsOptions.bodyScroll=false`.
- Typed Table rows, columns, stable-key selection and fixed slots: [data](references/api-data.en.md). Inside bounded Tabs use `TabsOptions.bodyScroll=false` so Table owns scrolling.
- Menu shell, Card, product Scrollbar and collapsible content: [containers](references/api-containers.en.md).
- Messages, alerts, loading, empty state and Tooltip: [feedback](references/api-feedback.en.md).
- Popover, Dialog and confirmation: [overlays](references/api-overlays.en.md).
- Theme, Context and version: [foundation](references/api-foundation.en.md).
- Frame ownership, input, drawing and resource handles: [runtime](references/api-runtime.en.md).
- Host migration, executors, callback revocation, renderer/shader injection and package choices: [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)). Read [optional adapter declarations](references/api-host.en.md) before implementing integration; first check which targets and headers the actual package includes.
- Border-box geometry, flex, AutoResizer and nonvisual containers: [mechanisms](references/api-mechanisms.en.md).

Group references contain actual public declarations, overloads, Options defaults and source comments. Read them before choosing parameters. If the installed source differs from this snapshot, inspect that source's public headers before writing calls; never guess a newer overload.

## Start from a compiled composition

Read [recipes and parameter conventions](references/recipes.en.md) ([中文](references/recipes.md)).

- [assets/Frame.cpp](assets/Frame.cpp): minimal headless public API client.
- [assets/recipes/Menu.h](assets/recipes/Menu.h): persistent menu state, theme configuration and five pages.
- [assets/recipes/Settings.h](assets/recipes/Settings.h): Form/FormItem, input, switch, slider, number and select.
- [assets/recipes/Overlays.h](assets/recipes/Overlays.h): ColorField and confirmation submitted after page content.
- [assets/recipes/Pagination.h](assets/recipes/Pagination.h): page results mapped to caller requests.
- [assets/recipes/Tabs.h](assets/recipes/Tabs.h): fixed single-row tabs above independently scrolling content.
- [assets/recipes/Table.h](assets/recipes/Table.h): fill Table with a search prefix icon, weighted bounded columns, Tag/Button cells, left selection statistics and right footer Pagination.
- [assets/Recipes.cpp](assets/Recipes.cpp): exercises all recipe pages without a window. Preserve the assets directory structure when copying.

## Preserve these contracts

- Link `VioletUI::VioletUI`, use C++20 and `violet_ui/...` public headers. Keep Dear ImGui/private protocols out of application code; host integration is separate.
- Create Runtime before Context and destroy it afterward. Persist Context, MenuState and business values across frames. Access them on the UI thread; end each FrameScope once.
- In a real host, forward input before BeginFrame, report current system display metrics, then draw, End, submit the resulting RenderFrame and Present. Headless fixtures are not a production window loop.
- Scrolling is library-owned: use the available content width without extra scrollbar padding. Shared Scrollbar reserves separate rails (8 LU per enabled axis by default), and nested wheel input passes to a scrollable ancestor at the edge. Do not add per-container wheel handlers. The standard Win32 adapter forwards pointer/wheel input; custom hosts forward both through Runtime.Input().Pointer/Wheel before BeginFrame. See the mechanisms reference; low-level ScrollArea retains explicit overlay behavior.
- For frame-local canvas drawing, use BackgroundCanvas for the input-transparent layer below UI windows and Painter for the current window. Canvas coordinates are pixels; MeasureText uses the drawing font settings. Runtime::FrameRate reports the average from host-supplied frame intervals and starts at zero.
- DrawMenu establishes StyleScope. Independent widgets need StyleScope plus a container. Use LU for widget sizes; convert pixel allocations once. Theme replacement happens outside that Context's active StyleScopes.
- Read each width/sentinel/result contract. Input has distinct changed/submitted/cleared flags; Button activation differs from selection. Use stable IDs separate from labels and writable zero-terminated input buffers.
- `InputOptions.prefixIcon` optionally decorates a field (`IconName::Search` for search); it does not filter or activate a command. Pass the same options to `MeasureInput` and `Input`.
- Measurement is pure; interaction/content slots run once. Do not repeat controls for measuring. Keep borrowed spans, views, FormContext and popover/dialog contexts inside their synchronous calls.
- Compose features rather than inventing APIs: Form does not validate models; ColorPicker does not open a popup; Popover width includes padding; Dialog belongs in the menu overlay callback; Pagination never fetches data.
- ColorField composes ColorSwatch/ColorPicker/Popover; use its pure measure in FormItem. Color channels are caller-owned normalized floats. Read-only can inspect; disabled cannot open. HEX drafts validate on Enter/blur, Escape restores an edit first. Alpha editing policy never changes the actual-opacity preview. See the forms reference for all options and defaults.
- Tabs never wrap; arrows browse overflow without selecting. For a stationary header, use a bounded non-scrolling parent (`MenuOptions.pageScroll=false` or `CardOptions.bodyScroll=false`) with `TabsOptions.height=0.f` (fill) or positive total LU height. Unset height preserves natural inline content and follows parent scrolling. Selection/layout changes reveal the active tab; a label wider than the viewport keeps its leading edge visible.
- Process application work outside drawing using caller-owned requests. Preserve the user's selected product, backend and scope; this skill does not authorize publishing, pushing or other external actions.

## Diagnose host scrolling failures

When a scrollbar drags but wheel scrolling fails, read the scrolling troubleshooting section in [host integration](references/host-integration.en.md) ([中文](references/host-integration.md)) before changing consumer code. Dragging does not establish wheel delivery. `Win32::Frame()` can refresh pointer state while missing wheel messages; the adapter must also receive `ProcessMessage()` calls. Its `false` result does not mean input was not queued.

- Trace host wheel reception, forwarding to the drawing Runtime, enqueueing before BeginFrame on its UI thread, pointer coordinates, fractional wheel units and actual scroll eligibility. Never gate UI input forwarding on previous-frame capture flags or drain Input().Take() for logging.
- Compare real wheel delivery with one diagnostic public Pointer/Wheel injection after layout stabilizes. If verified input still fails, investigate library routing with a minimal reproduction. Do not assume either the host or library is responsible without evidence, or add per-container handlers, manual scroll-offset state or repeated ScrollTo compensation.
- Validate body wheel, rail wheel, thumb dragging, nested edge handoff and focus restoration separately in the actual host. State which checks were performed; demo or automated success does not establish that a consumer's reported failure is fixed.

## Table composition

- Include `violet_ui/components/Table.h` explicitly. `height=0` fills a bounded parent; use `MenuOptions.pageScroll=false` or `CardOptions.bodyScroll=false`. In bounded Tabs also set `TabsOptions.bodyScroll=false`. Only the Table body scrolls vertically; its header follows horizontal scrolling, while filters, toolbar and footer stay stationary.
- Automatic columns share remaining width by positive `weight`, constrained by `minWidth`/`maxWidth`; keep at least one automatic column with a deliberate `minWidth`. Insufficient width preserves minima and enables horizontal scrolling. Fixed-width text centers by default, while automatic-width text aligns left. Fit custom cells to `TableCellContext.width/height` excluding padding; `cell` overrides `text`.
- Pin only explicitly sized columns with `TableColumnPin::Left` or `Right`. Use a left-pinned index/identity column and a right-pinned action column when the composition needs them. Pinned headings and cells stay in place while the center columns scroll. Combine ellipsis text with Tooltip and enable the tooltip only when measured text exceeds the allocated cell width.
- Default header labels use `TextSize::Small`, default body text uses `TextSize::Body`, and default text is vertically centered. Custom header/cell callbacks arrange their own contents.
- Compose `footerStart` for left-side statistics and `footerEnd` for right-side Pagination; `footerStartWidth` optionally controls the left allocation. The original full-width `footer` is an exclusive alternative; do not mix footer forms. Measure split slots independently using their allocated widths.
- Keep `TableSelection` in caller state. Row keys must be nonempty, unique, stable and borrowed from stored records, never page indices or temporary strings. None/Single/Multiple control interaction. Current-span select-all preserves off-page/filtered-out keys; callers normalize keys when changing mode or deleting records.
- Supply explicit slot `height` or a pure `measure(width)` for immediate geometry. Height takes precedence. Without either, natural height may converge one frame later. Content runs synchronously at most once, never replayed for measurement; neither measurement nor slots execute business work.
- Callers filter and page rows, compose Pagination in the footer, and consume cell/row requests outside drawing. Sorting, virtualization and data fetching remain application-owned. All row spans, column descriptors and callbacks are borrowed only for the call.
