# Table and caller-owned records

[中文](Table.md) | **English**

Include `<violet_ui/components/Table.h>` explicitly. `Table<Entry>` presents a borrowed typed row span
and column descriptors. The application owns records, stable keys, selection, filtering, page slicing
and command requests. Table does not query or sort records, paginate them, or execute application work.

## Bounded allocation and scrolling

`TableOptions.width` and `height` are border-box LU. Each defaults to `0`, which fills the corresponding
available parent dimension. **`height=0` requires a bounded parent**; it does not request natural row height.
Use a fixed menu page with `MenuOptions.pageScroll=false`, or a bounded Card with `CardOptions.bodyScroll=false`.
When placing Table inside Tabs, bound Tabs with `height=0.f` or a positive total height and set
`TabsOptions.bodyScroll=false`; keep the outer menu or Card non-scrolling as well.

Only the body rows scroll vertically. The header stays at its allocated vertical position and follows the
body's horizontal offset, so headings and cells stay aligned. Filters, toolbar and footer remain stationary
in their own allocations; a footer Pagination does not move with the rows. Overflow is clipped and hit-tested
by the corresponding container. Dimensions use LU and the current system DPI once.

The table surface applies `components.card.padding` once. Filters, toolbar, grid and footer share that
inner width; `components.table.sectionGap` separates visible sections. Fixed slots have no second inset.
The toolbar sits above the grid; `TableColumn.header` replaces just one column label. Header and body
cells deduct `components.table.paddingX/Y` before passing their content size to a slot.

Slots inherit caller item spacing. Use the supplied width for both measurement and drawing, including
split footers. Arrange multiple controls with natural flow or an explicit Row/Column and its own gap.
Do not deduct padding again or add spacers to reproduce the table's section gap.

```cpp
// In DrawMenu's page callback; recordsState persists across frames.
violet_ui_examples::DrawTable(context, recordsState);
// Supply {.pageScroll = false} to the enclosing DrawMenu.
```

The complete composition is [samples/recipes/Table.h](../samples/recipes/Table.h), used as the fifth page
by [Menu.h](../samples/recipes/Menu.h). The component demo has a dedicated data presentation page with
360 records, selection modes, filtering, bounded columns, custom cells and stationary pagination.

## Columns and custom cells

| Column field | Contract |
|---|---|
| `id`, `title` | Stable unique column identity and separately changeable display title. |
| `width` | Optional explicit column width in LU; unset means automatic allocation. |
| `minWidth`, `maxWidth` | Minimum defaults to 64 LU; maximum is optional. Bounds constrain column allocation. |
| `weight` | Positive weight for an automatic column; defaults to 1. |
| `pin` | `TableColumnPin::Left` or `Right` pins an explicitly sized column to that table edge; defaults to `None`. |
| `align` | Defaults to centered for fixed-width columns and left-aligned for automatic columns. |
| `text` | Produces display text from a typed row. Default cells use ellipsis, `align` and `tone`. |
| `cell` | Overrides `text` with a synchronous custom control composition. |
| `header` | Optional custom header receiving the content width and height after cell padding. |
| `verticalAlign` | Overall vertical alignment for body/header text and custom content: `Top`, `Center` (default), `Bottom`. |
| `cellMeasure`, `headerMeasure` | Pure natural-height measurements in LU at the allocated content width, for exact first-frame custom alignment. |

Default header labels use `TextSize::Small`; default body text uses `TextSize::Body`. Both are vertically
centered in their allocated header/row content area, so the header and records remain visually distinct.
Default text alignment distinguishes fixed-width and automatic columns.
`align` controls default text horizontally; `verticalAlign` controls the overall vertical placement of all content,
including custom `header`/`cell` callbacks. Callers arrange multi-control internals without adding another whole-cell centering offset.

Custom content runs at most once per frame. `cellMeasure`/`headerMeasure` use matching font, width and layout and return natural height
without cell padding; never draw controls or mutate business data there. Without measurement, the first frame or a width/DPI
cache invalidation frame draws at the top; later frames align from actual measured height. Content-height changes can also lag
one frame. Provide pure measurements for exact first-frame placement. Measured rows grow to fit the maximum natural cell height.
With no custom empty slot, Table reuses Empty and centers it vertically in the body.

Automatic columns divide the **remaining width by weight**, after explicit columns and selection space,
while respecting their minima and maxima. A 2:1 weight requests twice the remaining share until a bound
limits it; it is not content-based autosizing. When minimum widths cannot fit, Table retains them and
allows horizontal overflow instead of shrinking readable columns below their minimum. Pinned columns require
an explicit `width`; their headings and cells stay at the selected edge while other columns share the same
horizontal scroll area. Put an action column last and set `pin = TableColumnPin::Right`. Set fixed-width columns
to `TextAlign::Center`, and keep at least one automatic column with an explicit `minWidth`. Maxima can leave
unused space when every automatic column is capped. Resize the demo to see redistribution and overflow.

Pinned cells share vertical scrolling with the body, even when the pointer is over a pin. If selection and
pinned widths leave no center space, all columns scroll in declaration order. Pins return when space permits.
Auto-width controls inside a header or cell use its inner width, with both horizontal insets already deducted.

`TableCellContext` supplies the current span's `rowIndex`, stable `rowKey`, selection state, and allocated
content `width`/`height`, excluding cell padding. Fit custom controls to that allocation; increase the
row-height minimum when needed. Do not use `rowIndex` as persistent identity. Cell-local IDs such as
`"status"` and `"inspect"` can repeat under Table's row/column scopes. Compose public `Tag`, `Button`, or
other controls; a cell control's activation is separate from row activation.

```cpp
violet_ui::TableColumn<Record> action{
    .id = "action", .title = "Action", .width = 100.f, .minWidth = 100.f,
    .pin = violet_ui::TableColumnPin::Right,
    .cell = [&](const Record &record, const violet_ui::TableCellContext &cell) {
        if (violet_ui::Button(ui, "inspect", "Inspect", cell.width))
            inspectRequested = record.key; // Caller-owned request, consumed outside drawing.
    }};
```

Column descriptors, spans, views and callbacks are borrowed only during the synchronous call. Keep the
backing rows and strings alive until it returns. `rowKey` must return a borrowed, nonempty key unique
within the supplied rows; return a view of a stored record key, never a temporary string or page index.

When all displayed columns use built-in single-line text, only viewport and native navigation rows are submitted.
When every custom column supplies cellMeasure, Table measures each row/column once at its allocated content width,
then takes the maximum content height plus padding and the rowHeight minimum. The body and both pinned sides
share these variable row heights, clipping and full scroll extent. Visible cells reuse the pure measurement;
offscreen cell/text callbacks may be skipped. Measurements must cover the drawn natural height; underestimates
are rejected. If any custom column has no pure measure, all rows are submitted and controls may grow them.
Keys and eligibility are always checked for all rows. Width, DPI and content changes are measured in this invocation.

## Selection and results

`TableSelection` owns a `vector<string> keys` in caller state, with `Contains`, `SelectOnly`, `SetSelected`
and `Clear`. Keys continue to identify records across filtering, paging and reordering.

Each Table invocation presents an entry selection snapshot, with constant-time membership queries after expected
O(N+S) index construction. Row, checkbox and select-all interactions refresh this snapshot immediately.
Writes to keys or selection methods from user content callbacks remain in caller state and appear in the next
Table invocation. Subsequent cells must not rely on observing those direct mutations during the current call.

| `selectionMode` | Interaction |
|---|---|
| `None` (default) | No selection interaction; keep or clear existing keys according to application policy. |
| `Single` | Select one stable key; `allowDeselect` controls user deselection. |
| `Multiple` | Select multiple stable keys, including current-page select-all. |

Header select-all selects/deselects only the selectable rows in the **current supplied row span**. With
application pagination, this is the current page. It preserves selected keys on other pages and those
hidden by filtering. `TableData.selectable` can exclude a row from selection; unset permits all rows.
The application decides when deleted records or a mode change should remove keys. The demo explicitly
keeps one key when switching from multiple to single selection and provides a separate clear-all action.

`selectOnRowClick` and `allowDeselect` default to true. `disabled` blocks interaction; ancestor disabling
still applies. `TableResult.selectionChanged` compares entry and final key vectors, including changes made by user callbacks.
`rowActivated` is an owning optional stable key from row click/keyboard activation; custom cell controls
do not activate the row. `scroll` reports scrolling metrics. Consume command requests outside drawing.

## Slots and pagination

`TableSlots.filters`, `toolbar`, `footerStart` and `footerEnd` are independent `TableSlot` values.
Use `footerStart` for left-side information such as the selected-record count and `footerEnd` for
right-side Pagination. `TableOptions.footerStartWidth` optionally controls the left allocation; the right
region receives the remaining footer width. Both regions remain stationary and measure their own content.
The original `footer` is a full-width alternative for existing compositions: leave it empty when using
`footerStart` or `footerEnd`, and do not combine the two footer forms.

Their `content(float width)`
callbacks receive allocated LU width and execute synchronously at most once per frame when allocated.
An explicit `height` takes precedence over `measure`. Otherwise, `measure(float width)` must return the
height using pure calculation or public `Measure...` functions; it must never draw controls or mutate
business state. Supplying explicit height or a pure measurement avoids natural-height convergence.

If both are omitted, natural slot height uses the previous frame's observation: first appearance and
dynamic changes may take one frame to converge. Content is never replayed to measure it. Custom `empty`
and `loading` callbacks receive their allocated LU size and can compose status content once. Slots must
only present UI and record caller intents, without network requests, file operations or other business work.

The recipe demonstrates both immediate sizing forms:

```cpp
slots.toolbar.height = violet_ui::MeasureButton(ui, clearLabel).preferred.height;
slots.footerStart.content = [&](float width) {
    violet_ui::Text(ui, "Selected " + std::to_string(selection.keys.size()),
        {.layout = violet_ui::TextLayout::Ellipsis, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed});
};
slots.footerStart.measure = [&](float width) {
    return violet_ui::MeasureText(ui, "Selected 0",
        {.layout = violet_ui::TextLayout::Ellipsis, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed}).preferred.height;
};
slots.footerEnd.content = [&](float width) {
    violet_ui::Pagination(ui, "pages", total, page, width);
};
slots.footerEnd.measure = [&](float width) {
    return violet_ui::MeasurePagination(ui, total, page, width).preferred.height;
};
```

The caller filters records, obtains a clamped range with `GetPaginationInfo`, and passes only that slice
to Table. Filter and footer edits in the recipe affect the next frame's snapshot; empty ranges produce an
empty span. Pagination changes caller page/size values without fetching anything. Remote loading and
refresh policies belong to the application. Compose Tooltip with ellipsis text when users need to inspect a truncated value. The recipe measures the text
against its allocated width and enables Tooltip only when it overflows. Table submits visible rows from known geometry. Callers own sorting, pagination and remote fetching against their own data state.

The search field uses `InputOptions.prefixIcon=IconName::Search`. This is a decorative prefix inside the
field, separate from its placeholder and clear action; it does not implement filtering. Pass the same
InputOptions to `MeasureInput` and `Input`. See [inputs and forms](Components.en.md#inputs-and-forms).

`striped`, `showHeader`, `loading`, minimum/maximum outer sizes, `rowHeight` and `headerHeight` configure
presentation. Unset row/header heights inherit the product Theme. See [the public header](../include/violet_ui/components/Table.h)
for exact defaults and [pagination](Pagination.en.md) for its independent contracts.
