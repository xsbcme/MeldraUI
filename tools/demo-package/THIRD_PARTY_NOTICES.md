# 演示包第三方声明

**中文** | [English](THIRD_PARTY_NOTICES.en.md)

项目自有代码采用根 [MIT LICENSE](../../LICENSE)。下列代码或资源保留各自原始许可，静态链接不取消声明义务。

| 依赖 | 用途 | 原始许可 |
|---|---|---|
| Dear ImGui 1.92.5-docking | 私有 UI 引擎与提交适配 | [MIT](../../third_party/imgui/LICENSE.txt) |
| volk | Vulkan 演示的加载器 | [MIT](../../third_party/volk/LICENSE.md) |
| Vulkan-Headers | Vulkan API 类型定义 | [逐文件说明](../../third_party/vulkan-headers/LICENSE.md)、[Apache-2.0](../../third_party/vulkan-headers/LICENSES/Apache-2.0.txt)、[MIT](../../third_party/vulkan-headers/LICENSES/MIT.txt) |
| Noto Sans SC | VioletUI 演示字体 | [SIL OFL 1.1](../../products/VioletUI/assets/OFL.txt) |

精确依赖提交及字体摘要见 `dependencies.lock.json`。字体保持原始文件与名称。操作系统图形库与驱动不随本包分发。
