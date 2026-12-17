# Messages and dialogs

[中文](Overlays.md) | **English**

These are independent product components using the current Context Theme. They create no platform window, GPU resources or second input system. Their API is unchanged by selecting DX9/DX11/DX12/Vulkan.

## Message API

```cpp
#include <violet_ui/components/Message.h>

ui.Messages().Success("Saved");
ui.Messages().Warning("Check your input", {.showClose = true});
auto pending = ui.Messages().Info("Working", {.duration = 0, .showClose = true});
// Later, on the UI thread after the caller's task finishes:
ui.Messages().Close(pending);
ui.Messages().Error("Request failed", {.grouping = true});
```

Info/Success/Warning/Error return this instance's MessageId and copy text. Default placement is top-center inside the menu, stacked downward. duration=3 means three visible seconds; zero is persistent. Hover and application focus loss pause timing. Grouping matches tone and full text, increments the count and resets time, without changing insertion order. Repeated Close returns false.

Each status has a geometric icon: circle-i, circle-check, warning triangle or circle-cross. No icon font/texture is needed. Text wraps after reserving icon/close space. Extremely constrained bounds omit icons that cannot fit and clip the remaining text. Close uses the independent CloseButton.

The queue retains at most three entries, including persistent/hovered entries. A fourth new message immediately removes the oldest; there is no backlog. Grouped updates consume no additional slot. Removed handles are no longer contained or closeable. Space constraints can hide retained entries; hidden entries do not age. Tall text is clipped within the menu. Omitting the whole menu pauses time; resuming shows only still-retained messages. Context destruction releases all entries.

All service operations run on the UI thread and may queue outside drawing. DrawMenu draws messages once after page and overlay callbacks. Standalone usage calls DrawMessages(ui, boundsScreen) inside StyleScope with a finite drawing-pixel rectangle, once per Context per frame. Use one Context for each independent menu.

Messages own no task callback, worker or event bus. They do not take focus. A close button uses ordinary button interaction; messages without it capture no input. Layering follows the root window: above its content/descendants, below native popups and host windows above the menu. It never draws through a global foreground layer over unrelated windows.

## Dialog composition

DialogState is caller-owned across frames. Submit Dialog in DrawMenu's final overlay callback, outside page/card scrolling. The following fragment assumes the surrounding DrawMenu and its values exist:

```cpp
#include <violet_ui/components/Dialog.h>

// In the overlay callback; settingsDialog persists outside the callback:
violet_ui::Dialog(context, "settings", "Settings", settingsDialog,
    {.content = [&](violet_ui::DialogContext& dialog) {
         violet_ui::Input(context, "name", name, dialog.ContentWidth());
     },
     .footer = [&](violet_ui::DialogContext& dialog) {
         if (violet_ui::Button(context, "save", "Save", 100, true)) {
             context.Messages().Success("Saved");
             dialog.Close();
         }
     }},
    {.width = 480, .height = 320, .movable = true});
```

Each false→true opening centers horizontally and vertically within the current menu. Dragging blank areas moves the whole container, while child input/scrolling keeps priority. movable=false disables movement. It does not recenter each frame after dragging. Menu/DPI changes constrain placement again; reopening recenters. Dialog currently has configured dimensions without interactive resize; its frame shrinks to fit a smaller menu.

Caller state owns open and LU placement; runtime borrows it only during the scope. Close, the top-right control or permitted Escape updates open=false. External false closes the native layer and descendants. Application focus loss cancels dragging but retains open state, position, nested modals and business values. Refocusing neither reopens/recenters nor generates a confirmation result.

Omitting the component or menu clears its owned native layers. On resumed submission, open synchronizes to false rather than silently reopening; explicitly set true to open again. Runtime does not retain caller state pointers across frames.

Header/content/footer are synchronous borrowed slots, executed at most once when open and allocated visible space exists. Default header displays the title; an absent footer reserves no area. Column layout fixes head/foot, fills body and uses Row for title/close alignment. Body composes the product Scrollbar with a separate reserved rail, hover-visible only on overflow; content needs no manual clearance. ContentWidth is the current slot's LU width.

headerHeight/footerHeight are section baselines. Constrained height shrinks body to zero first, then head/foot; oversized content clips without replaying measurement. A tiny menu can have no body and skip its callback. DialogContext expires after its slot.

Default surface, border, backdrop and close control use Theme. surface=false removes surface/border; backdrop=false removes dimming; padding=0 removes inner spacing. These are independent. showClose and closeOnEscape control dismissal. Custom headers still reserve space for the default close control.

Nest dialogs in the parent slot and compose Popover/ColorPicker normally. Escape first respects text editing/child popup ownership and closes only an eligible topmost dialog. Clicking outside does not close it. Geometry and dimming stay inside the menu, but modal input blocks ordinary windows throughout the owning Runtime. Menu-local geometry does not imply an independent per-menu input context.

## Unstyled mechanisms and theme

The shared DialogContainer provides RAII identity, constrained geometry, system DPI, background dragging, native ownership and lifecycle without surface, border, title or backdrop. Its runtime tracks only owned layers/submission. New products compose their own visuals over it.

OverlayContainer provides a local unstyled, unfocused layer outside normal flow. It coordinates window order but owns no messages, timers or colors. MessageService and dialog slots/surfaces remain in VioletUI; pure Layout handles neither input nor overlays.

Theme.components.message provides width/padding/gap/inset/radius/iconSize/iconGap; iconSize=0 removes icon/gap and iconGap=0 removes spacing only. Dialog provides padding/headerHeight/footerHeight/radius/sectionGap. CloseButton provides size/glyphSize/radius. Semantic colors include messageSurface/dialogSurface/dialogBackdrop and shared status tones. Applicable Dialog options use -1 for inheritance, zero explicitly.

## Actions and confirmation

CloseButton draws a geometric cross with hover/press feedback, separate from a normal button's width/border/text. Dialog responds to activation by closing itself.

DialogActions aligns Cancel then primary action to the right, vertically centered, wrapping when narrow without shrinking text. It returns a current-frame DialogResult and neither closes a container nor executes business work. showCancel=false keeps only the primary action. In custom footers, reserve MeasureDialogActions(ui, width, options).height; measurement is pure.

```cpp
#include <violet_ui/components/ConfirmDialog.h>

// Submit each frame in the menu overlay; confirmState persists.
const auto result = violet_ui::ConfirmDialog(ui, "apply", "Apply settings",
    "Apply the current settings?", confirmState,
    {.dialog = {.width = 400, .height = 220, .movable = true},
     .actions = {.confirmText = "Apply", .cancelText = "Cancel"}});
if (result == violet_ui::DialogResult::Confirmed) {
    // Caller applies settings.
}
```

ConfirmDialog composes Dialog, wrapped Text and DialogActions. It inherits menu centering, constrained dragging, modal/Escape behavior and scrolling. With footerHeight=-1 it measures actions at the actual constrained width and reserves at least the themed footer height without replaying slots.

None means no result, Confirmed the primary action, Cancelled explicit cancel, and Dismissed close/Escape or a lifecycle close observed when submission resumes. Results appear once in the closing frame. Setting open=false externally does not synthesize a user action. An omitted component cannot notify synchronously. There are no saved callbacks, Promises, asynchronous confirmation service or business commands; use Dialog slots for arbitrary forms.
