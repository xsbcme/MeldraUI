# SlateUI 0.5.0 · 公开 API 索引

**中文** | [English](api-index.en.md)

SlateUI 0.5.0 仅为独立浅色架构验证，提供 Button/Input/Select/Card/Menu 子集，不是完整第二组件库。

按任务读取对应分组；完整重载和 Options 以各分组中的源码头声明为准，不能推断其他产品拥有相同接口。

| 分组 | 公开头文件 |
|---|---|
| [上下文与主题](api-foundation.md) | `Context.h`, `Style.h`, `Theme.h` |
| [基础控件子集](api-basic.md) | `Button.h`, `Input.h`, `Select.h` |
| [菜单与卡片](api-containers.md) | `Menu.h`, `Card.h` |
| [中立运行、输入与绘制](api-runtime.md) | `Types.h`, `Display.h`, `Geometry.h`, `Canvas.h`, `Drawing.h`, `RenderFrame.h`, `Input.h`, `Runtime.h`, `PlatformServices.h`, `Binding.h` |
| [公共布局与无视觉机制](api-mechanisms.md) | `BoxModel.h`, `Layout.h`, `Grid.h`, `Container.h`, `ScrollArea.h`, `Scrollbar.h`, `AutoResizer.h`, `DrawLayout.h`, `DialogContainer.h`, `FloatingContainer.h`, `OverlayContainer.h` |

本产品与所依赖共享模块的每个公开头都恰好归入一个分组。来源清单记录产品版本和输入文件 SHA-256。

Skill 是使用资料，不包含 C++ 库实现；应用仍需接入匹配版本的产品源码包并链接公开 CMake 目标。
