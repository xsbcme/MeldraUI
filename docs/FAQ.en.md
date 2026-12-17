# Frequently asked questions

[中文](FAQ.md) | **English**

## Is this one application switching between skins?

Each style is an independent product with its own API prefix, controls, Theme, resources and examples. Shared layers reuse layout/runtime mechanisms without prescribing appearance. VioletUI is complete for the current scope; SlateUI is a subset. Editing one Theme parameterizes that product rather than switching products.

## Why keep meldra under include?

include is the compiler search root; meldra is the library namespace, preventing collisions with generic names such as Layout.h or Runtime.h. Stable references use meldra/runtime/Runtime.h and product prefixes violet_ui/slate_ui. Removing the prefix breaks boundaries. The prefix does not expose native ImGui APIs.

## Must customers manage ImGui?

Ordinary clients use Runtime, input, FrameScope, product controls and RenderFrame. The implementation still privately links the pinned ImGui core; encapsulation does not remove that dependency. Applications already using ImGui must review source-target/ABI/symbol compatibility rather than assume arbitrary binaries coexist.

## Does a different GPU backend change product source?

The product references no DX/Vulkan API. Replace platform/submission integration and host device management while retaining neutral output. Actual drivers, color spaces, fonts and blending still need testing; API separation is not proof of pixel identity. Internal hosts own windows/swapchains, while official adapters borrow host objects.

## Are Linux/macOS supported?

Neutral UI APIs do not require Win32 or a specific GPU API. Only Windows x64 hosts are currently implemented/verified. Other platform hosts have not been accepted; no ready-to-use cross-platform claim is made.

## Why can Vulkan build without the SDK but fail to run?

Pinned headers and volk are included; execution still needs a usable system Vulkan driver. DX11/DX12 WARP paths can help without a suitable hardware device, but WARP is not a Vulkan driver.

## What about Chinese source errors or missing glyphs?

Keep source UTF-8 and configure /utf-8 for MSVC customer targets. Font coverage is separate: register a suitable font with Runtime.AddFont and pass its handle to Context. VioletUI includes NotoSansSC/OFL; keep assets beside executables as packaged. SlateUI customers supply fonts independently of VioletUI assets.

## Why does a resolution change not scale the entire menu?

The target is consistent readable size. Save 96-DPI LU, scale automatically by current system window DPI and use resolution only to determine space. Reflow/scroll when constrained. Do not multiply by screen height again; hosts supply current DPI/client/work area rather than persisted settings.

## Are Card size and DrawLayout size in the same unit?

Card uses LU. DrawLayout Rect uses LU but its size parameter uses drawing pixels; convert through ui.Scale().Lu() before passing it to Card. Canvas also uses drawing pixels. Double conversion or duplicate padding causes incorrect overflow and unnecessary scrollbars.

## Why is the last card sometimes on the left?

Examples use ordered rows, not masonry. An odd final card belongs on the left. Below 600 LU plus gap, the entire group becomes one column. Submit one logical group to Cards once instead of splitting calls and creating unused right columns. Workspace and pagination retain purposeful separate groups.

## Why are scrollbars usually invisible?

The shared default is 4 LU with a stable 8 LU internal rail outside the content viewport, visible on area/descendant hover and retained during dragging, only on actual overflow. Products supply colors. Do not additionally enable native gutter scrollbars or count insets twice.

## Is a clicked outline the same as selection?

Value selection, pointer interaction, visible navigation focus and active editing are distinct. A click can retain a navigation target without showing its outline. App focus loss hides navigation feedback. Active text editing can keep its own border; do not erase navigation state or disable keyboard input to hide it.

## Does losing app focus close a dialog?

Dialog retains open state/position and cancels dragging. A temporary nonmodal Popover follows its own cleanup lifecycle. Omitting the entire Dialog/menu clears owned layers and resubmission observes closure. Submit Dialog in the final menu overlay callback. Its dimming/geometry is menu-local but modal input applies to the Runtime.

## Why is a theme edit not visible or SetTheme rejected?

Copy the read-only GetTheme value, edit it and apply on the UI thread outside all StyleScopes for that instance, e.g. after DrawMenu. Invalid updates leave the old theme unchanged. Reset an optional override to restore inheritance; copying an old derived color does not restore it.

## Why does the build revision stay unchanged or restart?

It counts relevant source changes within one build directory, not global releases. Unchanged rebuilds retain it; configurations/backends share it. New/cleared build directories start fresh, and failed builds can reserve a number. product.json controls the base version.

## Why does the default source package have no executable or launch script?

It is independent UI source rather than a binary test bundle. --with-integrations adds official adapters; --with-demos adds hosts. Public samples produce frames without opening a window. Workspace root scripts need not be exported; use package CMake. See [Publication preparation](Publishing.en.md).
