# VioletUI 0.15.0 · Public API index

[中文](api-index.md) | **English**

VioletUI 0.15.0 is the complete dark product. These references cover only it and its public shared mechanisms, without implying another style has the same components.

Open only the relevant group. Exact overloads and options follow the source headers; do not infer another product's API.

| Group | Public headers |
|---|---|
| [Context, theme and utilities](api-foundation.en.md) | `Context.h`, `Style.h`, `Theme.h`, `Version.h`, `Widgets.h`, `ControlSize.h`, `FieldStatus.h` |
| [Basic display and actions](api-basic.en.md) | `Text.h`, `Icon.h`, `Button.h`, `IconButton.h`, `CloseButton.h`, `Avatar.h`, `Divider.h`, `Tag.h`, `Badge.h` |
| [Forms, input and selection](api-forms.en.md) | `Input.h`, `Textarea.h`, `InputNumber.h`, `Keybind.h`, `Switch.h`, `Slider.h`, `Checkbox.h`, `Radio.h`, `Segmented.h`, `ColorPicker.h`, `CheckboxGroup.h`, `RadioGroup.h`, `Form.h`, `FormItem.h`, `Select.h`, `ColorRgba.h`, `ColorSwatch.h`, `ColorField.h` |
| [Navigation and pagination](api-navigation.en.md) | `NavigationMenu.h`, `Dropdown.h`, `Tabs.h`, `TabPane.h`, `Pagination.h` |
| [Data presentation and tables](api-data.en.md) | `Table.h` |
| [Product menu and containers](api-containers.en.md) | `Menu.h`, `Layout.h`, `Card.h`, `Scrollbar.h`, `Collapse.h`, `CollapseItem.h` |
| [Feedback, messages and tooltip](api-feedback.en.md) | `Progress.h`, `Spinner.h`, `Loading.h`, `Empty.h`, `Alert.h`, `Message.h`, `Tooltip.h` |
| [Popovers and modal dialogs](api-overlays.en.md) | `Popover.h`, `Dialog.h`, `DialogActions.h`, `ConfirmDialog.h` |
| [Neutral runtime, input and drawing](api-runtime.en.md) | `Types.h`, `Display.h`, `Geometry.h`, `Canvas.h`, `Drawing.h`, `RenderFrame.h`, `Input.h`, `Runtime.h`, `PlatformServices.h`, `Binding.h` |
| [Shared layout, containers and scrolling](api-mechanisms.en.md) | `BoxModel.h`, `Layout.h`, `Grid.h`, `Container.h`, `ScrollArea.h`, `Scrollbar.h`, `AutoResizer.h`, `DrawLayout.h`, `DialogContainer.h`, `FloatingContainer.h`, `OverlayContainer.h` |

Every public header of this product and its shared modules is assigned once. The source manifest records the product version and input SHA-256 digests.

This skill is a usage aid, not the C++ library. Add the matching product source package to the application and link its public CMake target.
