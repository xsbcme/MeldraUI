# Input, selection, data, feedback and navigation

[中文](Components.md) | **English**

These components belong to VioletUI 0.12.0. Call them within DrawMenu or a standalone StyleScope inside a Runtime frame. The caller owns business data. Component dimensions are LU; Canvas and DrawLayout size use drawing pixels, while DrawLayout Rect remains LU. IDs are separate from labels.

## Inputs and forms

The following snippets assume an existing ui and the corresponding public component headers.

```cpp
std::array<char, 128> name{};
auto result = violet_ui::Input(ui, "name", name, 260,
    {.placeholder = "Name", .clearable = true});
if (result.submitted) { /* Caller saves its data. */ }
```

InputResult.changed indicates an actual buffer change, submitted Enter and cleared the clear action. These flags are separate; the default bool overload retains edit-change semantics. Buffers are writable and zero-terminated. Read-only permits selection without changes/clear/submit; disabled obeys ancestors; password hides single-line contents. Textarea uses the same buffer contract, Enter inserts a newline, height controls the region and native scrolling handles overflow.

`InputOptions.prefixIcon` is an optional `IconName` decoration, unset by default. For search fields use
`prefixIcon=IconName::Search`; the field reserves space inside its allocated width for the glyph. It adds
no action or filtering behavior and is independent of placeholder, read-only/disabled state and clearability.
Pass the same options to `MeasureInput` and `Input`; the caller still owns the writable text and search policy.

```cpp
int quantity = 2;
violet_ui::InputNumber(ui, "quantity", quantity, 240,
    {.minimum = 0, .maximum = 10, .step = 1});
float amount = 1.25f;
violet_ui::InputNumber(ui, "amount", amount, 240,
    {.commitOnEnter = true, .minimum = 0, .maximum = 100,
     .step = .25, .precision = 2});
```

InputNumber does not normalize values merely by drawing. Accepted edits/steps clamp to range; overflow, nonfinite or incomplete text does not write back. Accepted float edits round to precision. Enter mode retains a native draft until Enter; Escape/focus loss does not commit, while step buttons act immediately. step=0 hides stepping; narrow widths can also omit step buttons.

Form configures label layout, spacing and inherited disabled state. FormItem composes a field and decoration. required draws a marker; status/help/message display caller validation, with message taking precedence over help. Default field status inherits the FormItem scope, explicit status overrides it and scope exit restores it. There is no registered model or automatic rule engine. For taller inputs pass a pure measure callback or explicit contentHeight using MeasureInput/MeasureInputNumber/Textarea with the actual allocated width.

## Selection and commands

```cpp
constexpr violet_ui::SelectOption choices[]{
    {1, "balanced", "Balanced"},
    {2, "quality", "Quality"},
    {3, "locked", "Unavailable", true}
};
std::optional<int> selected;
violet_ui::Select(ui, "mode", choices, selected, 260, {.clearable = true});
```

Select is single-value, using nullopt for no value. Unknown values remain unchanged and show a placeholder; empty lists show an empty hint. Each id and value is unique; labels may repeat. Clear/read-only/disabled/FieldStatus are supported. Selection closes the owned popup; Escape and keyboard focus use engine semantics. Search, multiple selection and virtualization are not implemented.

Dropdown accepts items and a reference callback and returns an optional<int> command for this frame. It supports disabled items, icons, separators and tones, but owns no persistent selection and executes no command. Popover callbacks are synchronous and not saved.

Switch, Checkbox/Radio groups and Segmented use caller data, stable IDs and inherited disabling. Slider supports pointer and keyboard interaction; displaying decimals does not implicitly quantize continuous floats. ColorPicker is inline, composes SV/hue/alpha/preview/channel input and writes immediately. It retains meaningful hue/saturation for gray/black and can be placed inside Popover.

## Display and feedback

Text supports semantic tones, role-based size, wrapping/clipping/ellipsis and per-line Left/Center/Right alignment within allocated width. Alignment does not move the parent or change measured height. Fixed zero width remains fixed zero. Avatar uses text fallback or a Runtime ImageHandle; it does not load files or own GPU objects.

Icon draws vector geometry. IconButton adds activation/disabled/selected/optional background; combine Tooltip or explanatory text separately. Spinner draws activity, with speed=0 stopping motion; it manages no task.

Loading wraps a specified LU area. Visible content runs once; active controls the overlay and blocking controls inherited disabling. Its clipped overlay stays above its own area rather than using a global foreground layer.

Empty provides default illustration/description and optional illustration/actions slots. Default illustration and text are individually centered, with feedback.gap between sections. It occupies natural content height; the parent chooses surface and overall vertical placement. Slots receive the full LU width and arrange their own contents once. MeasureEmpty measures default illustration/description only, not arbitrary custom slots.

Alert is persistent in-flow information with tone, optional icon/description/close. Closing returns intent for the caller to hide it; it is separate from timed Message and modal Dialog. Progress reflects caller data; Tag/Badge are display components rather than navigation or action controllers.

## Navigation and measurement

NavigationMenu consumes items and caller selection, with horizontal/vertical, icon and iconOnly modes. NavigationGroup provides a heading and synchronous content; use Collapse to compose expandable nesting. It owns no routing, page host, scrolling or outer menu shell. Tabs/TabPane similarly compose caller state without a global router.

Pure Measure APIs submit no widgets, mutate no values and execute no slots. Pass allocated width for wrapping. Each header documents whether drawing width=0 means available width; this does not automatically apply to pure measurement.

See [Theme](Theme.en.md) for configuration and the [demo catalog](../../../docs/Component-Demos.en.md) for all pages. Inputs are page 5, selection 6, navigation 9 and feedback 11; components are grouped by responsibility rather than addition date.

## Color fields

For ColorSwatch, ColorPicker and ColorField parameters and input contracts, see the [color controls guide](Colors.en.md).

## Tabs

Tabs keeps a single row, browses overflow with edge arrows and reveals the active tab after selection changes.
See the [tabs guide](Tabs.en.md) for fixed headers, independent content scrolling and parent allocation options.

## Table data presentation

`Table<Entry>` borrows typed records and columns. Its default `height=0` fills a bounded parent; use
`MenuOptions.pageScroll=false`, `CardOptions.bodyScroll=false`, or bounded Tabs with `bodyScroll=false`.
Only rows scroll vertically. The header follows horizontal scrolling; filters, toolbar and footer stay fixed.
Default header labels use `TextSize::Small`, body text uses `TextSize::Body`, and default text is vertically
centered. Split the footer into left `footerStart` statistics and right `footerEnd` Pagination, with optional
`footerStartWidth`; use the original full-width `footer` as an exclusive alternative.
Automatic columns share remaining width by positive weight within min/max bounds and overflow horizontally
when their minima cannot fit. Custom cells compose public Tag/Button controls in their allocated content size.

Callers own stable-key `TableSelection` for None/Single/Multiple modes. Current-span select-all preserves
off-page and filtered-out keys; callers filter and slice records and consume action requests outside drawing.
Slot content runs at most once without business work. Explicit height or pure measurement avoids the
one-frame convergence of natural slot heights. Table pins explicitly sized columns to either edge; callers own sorting, virtualization and data fetching.
See the [Table guide](Table.en.md) and [customer recipe](../samples/recipes/Table.h).
