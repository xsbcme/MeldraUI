# Shared containers and interaction mechanisms

[中文](Containers.md) | **English**

Status: December 1, 2026. Public mechanism contracts live in UiRuntime; their current engine implementation lives in engines/ImGui. See validation (`docs/Validation.en.md`, full workspace) for executed checks and physical-device limitations.

## Scope and ownership

A root container can move as a whole while its contents retain normal local layout; no title bar or separate drag handle is required. Products choose appearance; mechanisms coordinate position, size, coordinates, nesting, clipping, and interaction lifetime.

Flow children do not become independent floating windows or sortable items. FloatingContainer/DialogContainer handle overlays separately. This is not a complete DOM raw-event system, universal Widget hierarchy, or CSS engine.

| Object | Ownership and lifetime |
|---|---|
| Placement | Caller-owned logical position/size relative to Surface and initialization state. Initial use centers preferred size; later frames preserve actual placement. Reset requests preferred size and centering again. |
| ContainerRuntime | Explicitly borrows Runtime; owns ID-indexed snapshots and transient gestures. Noncopyable; destroy before Runtime. |
| WindowContainer/ChildContainer | Noncopyable RAII scopes pairing engine begin/end calls; do not own the frame loop. |
| ContainerSnapshot | This submission's ID/parent/root, visibility, geometry, transformations, effective clip; never a borrowed Layout Node pointer. |
| Business values/actions | Application-owned, outside the container registry. |

One Runtime may draw several roots sequentially in a frame. Roots need independent Placement and unique stable window IDs. Inside a root, nest ChildContainer rather than another root on the same ContainerRuntime. Each container ID is submitted once per frame. Recently omitted snapshots support cancellation routing; old entries are reclaimed. Instances have no mutable shared global state.

## Minimal nonvisual root

Illustrative frame fragment; include Runtime and container headers, keep Runtime/ContainerRuntime/Placement alive across frames, and obtain metrics from the host:

```cpp
auto frame = runtime.BeginFrame({metrics});
{
    const auto surface = meldra::containers::Surface::FromDisplay(metrics, {0, 0});
    meldra::containers::WindowSpec spec{{720, 480}};
    spec.movable = true;
    spec.resizable = true;
    spec.minimum = {320, 240};
    meldra::containers::WindowContainer menu(containers, "menu", placement, spec, surface);
    if (menu) {
        runtime.Draw().Text("Workspace");
        meldra::containers::ChildContainer body(containers, "body", {0, 0});
        if (body) { /* Compose product widgets under their StyleScope. */ }
    }
}
auto output = frame.End();
```

WindowSpec specifies preferred/minimum/maximum LU size and independent movable/resizable. Mechanism defaults are movable=true/resizable=false; VioletUI enables both by default. No native flags are public. ChildOptions names padding, horizontal scrolling, native scrollbar visibility, and wheel behavior explicitly.

Roots stay in the main host viewport without native ini persistence, docking, or detached platform viewports. Surface supplies available geometry, drawing origin, and scale. Root/child scopes do not paint backgrounds, borders, or resize decorations; products paint from snapshots after entering the scope.

ChildContainer dimensions are LU; zero retains the native remaining-space meaning. Native content windows own scroll and input clipping, so no duplicate offset is stored. Children do not expose independent ResizeX/ResizeY. An explicit ScaleContext overload supports an existing host window without a registered root, importing its clip/scale without owning host movement. Descendants inherit that scale; conflicting explicit parent scales are rejected. This allows Card outside DrawMenu.

## Coordinates and layout

Transform supports translation and a positive uniform scale, local/screen conversion, rectangles, and nested origins. Screen means engine drawing/input pixels, not framebuffer pixels. Content transforms include native padding and scroll exactly once. Effective visible areas intersect ancestor clips, while input ownership also uses engine window/item clipping.

DrawLayout maps the current cursor to the root margin box, invokes direct child callbacks from their border boxes, and reserves the root once. Rect arguments are LU; size arguments are pixels. Use Border anchors for already positioned recursive subtrees. Pure boxes create no windows/input/clips. See the [box model](Box-Model.en.md).

Measurement and allocation do not draw, read mouse state, or modify data. Layout is recalculated per frame without a retained DOM invalidation system. Root movement changes transformations, not descendant local coordinates; size changes may cause reflow.

## Movement and input

The private bridge reuses engine window movement and active-item ownership. It does not cover the root with a giant invisible button, replay clicks, or introduce a competing input-capture stack.

Ordinary text, background, and unclaimed content can start root movement. Buttons, text selection, sliders, disabled items, scrollbars, and occluding windows retain their ownership. Custom interactions must register with the engine's item/active mechanism rather than only polling global pointer state.

The state machine is Idle → Pressed → Dragging → Idle, with the native drag threshold. Small pointer jitter before dragging does not update placement; after capture, movement continues outside bounds until release. Native movement, caller placement, bounds, and drawing origin are synchronized before content submission. Rounded native positions are converted back to LU to avoid fractional-DPI drift.

Focus loss, omitted source child/root, changed display geometry/scale, disabled movement, externally reset placement, or interrupted activity cancel the owned gesture. Frame observers affect only their Runtime. Roots are constrained to available space; oversized-content helpers can preserve an operable visible portion. Children do not independently translate, reorder siblings, or migrate across viewports.

## Independent resizing

| movable | resizable | Behavior |
|---|---|---|
| false | false | Fixed position and size |
| true | false | Move the whole root |
| false | true | Resize only |
| true | true | Move and resize |

Left/top-edge resizing can move position as part of resizing even when movable=false. The bottom-right hit region remains available; other edges follow the host's native resize-from-edges setting without changing it globally. Products draw hints.

Resizing occurs during Begin with matching constraints; actual results update Placement.size. The bridge constrains edges while preserving the opposite anchor. Invalid min/max values are rejected. If the host is smaller than the minimum, host bounds win. Enlarging the host does not silently restore an older preferred size; Reset does.

Disabling resize, focus loss, omitted roots, changed display information, or caller placement edits release only the Runtime-owned resize item. IsResizing observes transient activity; Placement/Snapshot hold results. Current semantic Events describe movement, not resize disguised as drag movement.

## Semantic notifications

Events is a current-frame view, cleared at frame start and possibly invalidated by append. Copy events to retain them.

- DragStarted/DragMoved appear while drawing the updated root.
- DragEnded becomes visible when native release is confirmed at frame completion.
- DragCancelled may arise at frame start, drawing, or frame completion, depending on cause.

Target is the moved root; source is the originally clicked native window and may not be a registered public child. Dispatch copies the registered target-to-parent route and synchronously invokes the handler until Stop. Root movement does not synthesize bubbling from an arbitrary source child. Stopping notification cannot undo editing, button activation, or movement; there is no generic capture phase, preventDefault, or global bus.

## Floating and modal mechanisms

DialogContainer is a nonvisual modal RAII scope using explicit screen bounds, LU size, caller open/Placement, stable identity, bounded movement, and lifecycle cleanup. It provides no product surface, backdrop, title, or actions. DialogRuntime tracks owned submissions; omission/destruction cleans only owned popups. Focus loss cancels movement but retains open modal state.

OverlayContainer is undecorated and unfocused, above its root/descendants but below unrelated host windows above that root. It is noninteractive unless explicitly enabled and does not reserve flow space, queue notices, or own colors.

VioletUI supplies menu bounds and draws the backdrop there. Modal input still blocks ordinary windows within the same UI engine context; menu-shaped geometry does not create independent per-menu input contexts. See product overlays (`products/VioletUI/docs/Overlays.en.md`).

## AutoResizer and scrolling

AutoResizer reports current nonnegative available LU width/height synchronously. It creates no native window/item, saved callback, asynchronous observer, or extra footprint. Its dependency on an active UI session puts it in UiRuntime, not pure Layout.

ScrollArea is a nonvisual child RAII scope using the engine's single scroll state. Metrics describe currently submitted content in LU. Low-level ScrollArea provides overlay bar geometry only for actual overflow, without reserving content space or painting bars. Axes are independent. Normal composition uses shared Scrollbar, which allocates a safe content viewport and separate rails, with product-provided colors.

Overlay hit regions are prepared before content using the previous completed extent; Bar updates metrics/paint afterward. Custom Bar options must be declared through PrepareBar first. Shared Scrollbar handles that automatically. First/new overflow may converge one frame later rather than replaying content.

Default shared bars are 4 LU, visible on region/descendant hover and throughout dragging. Products may supply track/thumb/hover/active colors, otherwise the current style is inherited. Navigation, page, and Card do not override thickness. The outer allocation includes stable rails of thickness + 2 * inset LU per enabled axis (8 LU by default). Content layout, clipping, hit bounds and Metrics.viewport exclude these rails from the first frame. Hover/overflow changes do not resize content; no caller padding is needed. ChildContainer remains available for clipping-only or native-scroll cases.

The library uses the native scroll state for wheel input, nested edge handoff, wheel input over rails, drag capture and DPI conversion. Standard platform adapters forward system wheel events. A custom host only feeds Runtime.Input().Wheel; individual scrolling containers need no event handlers.

## Extending the mechanism

ImGuiBridge.cpp confines selected internal APIs and checks IMGUI_VERSION_NUM == 19250 for pinned 1.92.5-docking. Upgrades require behavior regressions before updating that check. Use value objects, pure geometry, composition, RAII, narrow adapters, and explicit state machines. Future snapping/independent child movement must define layout footprints and input ownership before implementation; current semantic notifications do not promise universal raw widget-event compatibility.
