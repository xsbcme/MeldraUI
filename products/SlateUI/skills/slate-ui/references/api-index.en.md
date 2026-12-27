# SlateUI 0.4.0 · Public API index

[中文](api-index.md) | **English**

SlateUI 0.4.0 is a small independent light architecture sample with Button/Input/Select/Card/Menu, not a complete second component library.

Open only the relevant group. Exact overloads and options follow the source headers; do not infer another product's API.

| Group | Public headers |
|---|---|
| [Context and theme](api-foundation.en.md) | `Context.h`, `Style.h`, `Theme.h` |
| [Basic control subset](api-basic.en.md) | `Button.h`, `Input.h`, `Select.h` |
| [Menu and card](api-containers.en.md) | `Menu.h`, `Card.h` |
| [Neutral runtime, input and drawing](api-runtime.en.md) | `Types.h`, `Display.h`, `Geometry.h`, `Canvas.h`, `Drawing.h`, `RenderFrame.h`, `Input.h`, `Runtime.h`, `PlatformServices.h`, `Binding.h` |
| [Shared layout and nonvisual mechanisms](api-mechanisms.en.md) | `BoxModel.h`, `Layout.h`, `Grid.h`, `Container.h`, `ScrollArea.h`, `Scrollbar.h`, `AutoResizer.h`, `DrawLayout.h`, `DialogContainer.h`, `FloatingContainer.h`, `OverlayContainer.h` |

Every public header of this product and its shared modules is assigned once. The source manifest records the product version and input SHA-256 digests.

This skill is a usage aid, not the C++ library. Add the matching product source package to the application and link its public CMake target.
