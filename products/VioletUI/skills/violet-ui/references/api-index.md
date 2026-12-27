# VioletUI 0.16.0 · 公开 API 索引

**中文** | [English](api-index.en.md)

VioletUI 0.16.0 是完整深色产品；本资料只覆盖它及其公开共享机制，不代表其他风格拥有相同组件。

按任务读取对应分组；完整重载和 Options 以各分组中的源码头声明为准，不能推断其他产品拥有相同接口。

| 分组 | 公开头文件 |
|---|---|
| [上下文、主题与公共辅助](api-foundation.md) | `Context.h`, `Style.h`, `Theme.h`, `Version.h`, `Widgets.h`, `ControlSize.h`, `FieldStatus.h` |
| [基础展示与操作](api-basic.md) | `Text.h`, `Icon.h`, `Button.h`, `IconButton.h`, `CloseButton.h`, `Avatar.h`, `Divider.h`, `Tag.h`, `Badge.h` |
| [表单、输入与选择](api-forms.md) | `Input.h`, `Textarea.h`, `InputNumber.h`, `Keybind.h`, `Switch.h`, `Slider.h`, `Checkbox.h`, `Radio.h`, `Segmented.h`, `ColorPicker.h`, `CheckboxGroup.h`, `RadioGroup.h`, `Form.h`, `FormItem.h`, `Select.h`, `ColorRgba.h`, `ColorSwatch.h`, `ColorField.h` |
| [导航与分页](api-navigation.md) | `NavigationMenu.h`, `Dropdown.h`, `Tabs.h`, `TabPane.h`, `Pagination.h` |
| [数据展示与表格](api-data.md) | `Table.h` |
| [产品菜单与容器](api-containers.md) | `Menu.h`, `Layout.h`, `Card.h`, `Scrollbar.h`, `Collapse.h`, `CollapseItem.h` |
| [反馈、消息与提示](api-feedback.md) | `Progress.h`, `Spinner.h`, `Loading.h`, `Empty.h`, `Alert.h`, `Message.h`, `Tooltip.h` |
| [气泡与模态弹窗](api-overlays.md) | `Popover.h`, `Dialog.h`, `DialogActions.h`, `ConfirmDialog.h` |
| [中立运行、输入与绘制](api-runtime.md) | `Types.h`, `Display.h`, `Geometry.h`, `Canvas.h`, `Drawing.h`, `RenderFrame.h`, `Input.h`, `Runtime.h`, `PlatformServices.h`, `Binding.h` |
| [公共布局、容器和滚动机制](api-mechanisms.md) | `BoxModel.h`, `Layout.h`, `Grid.h`, `Container.h`, `ScrollArea.h`, `Scrollbar.h`, `AutoResizer.h`, `DrawLayout.h`, `DialogContainer.h`, `FloatingContainer.h`, `OverlayContainer.h` |

本产品与所依赖共享模块的每个公开头都恰好归入一个分组。来源清单记录产品版本和输入文件 SHA-256。

Skill 是使用资料，不包含 C++ 库实现；应用仍需接入匹配版本的产品源码包并链接公开 CMake 目标。
