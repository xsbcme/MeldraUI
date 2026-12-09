# 文档目录

**中文** | [English](README.en.md)

文档入口更新于 2026-12-09；功能状态以所检出提交为准。各验证记录保留实际执行日期。无后缀 Markdown 为中文，`.en.md` 为英文对应页；两种语言应同步描述相同的已实现范围。

## 阅读路线

1. 体验演示：快速开始 → 组件演示 → 常见问题。
2. 接入产品：产品首页 → 接入 → 组件/主题/浮层/分页。
3. 开发新风格：架构 → 盒模型/容器 → 组件和样式标准 → 贡献指南。
4. 维护交付：验证范围 → 发布指南 → 第三方说明。

## 工作区指南

| 文档 | 内容 |
|---|---|
| [项目边界与发布状态](Project-Boundaries.md) | 库与使用方职责、资料归属及源码发布范围 |
| [AI 使用与模板](AI-Usage.md) | 产品 Skill、公开参数索引、模板与维护方式 |
| [快速开始](Getting-Started.md) | 环境、构建、运行、选项和静态运行库 |
| [架构](Architecture.md) | 分层、目录、所有权和依赖 |
| [宿主接口重构与迁移](Host-Integration-Migration.md) | 重构前后接入映射、线程/平台/渲染器接口、关闭与包形态 |
| [盒模型](Box-Model.md) | 尺寸语义、测量、嵌套锚点 |
| [容器](Containers.md) | 移动、调整大小、滚动、事件与浮层机制 |
| [引擎隔离](Engine-Isolation-Design.md) | UI 引擎与图形提交的替换边界 |
| [组件演示](Component-Demos.md) | 16 页索引和示例源码归属 |
| [运行截图集](Screenshots.md) | 全部演示页、展开交互状态与截图维护方式 |
| [组件标准](Component-Standards.md) | 职责、组合、状态与接口契约 |
| [样式标准](Style-Standards.md) | 变量分层、继承、焦点、DPI |
| [开发标准](Development-Standards.md) | 代码风格、设计方式和验收 |
| [验证范围](Validation.md) | 已执行结果、复现方式和限制 |
| [常见问题](FAQ.md) | 编译、字体、布局、资源和后端 |
| [提交范围](Repository-Contents.md) | 源码、资源、依赖与本地产物的版本管理边界 |
| [发布指南](Publishing.md) | 源码包、独立消费者与版本发布 |
| [GitHub 自动构建与 Releases](GitHub-Actions.md) | Actions 产物、版本标签、静态 SDK 和独立源码包 |

## 产品与模块

- [VioletUI](../products/VioletUI/README.md)
- [SlateUI](../products/SlateUI/README.md)
- [Layout](../shared/Layout/README.md)
- [UiCore](../shared/UiCore/README.md)
- [UiRuntime](../shared/UiRuntime/README.md)

- [贡献指南](../CONTRIBUTING.md)
- [第三方说明](../THIRD_PARTY_NOTICES.md)
