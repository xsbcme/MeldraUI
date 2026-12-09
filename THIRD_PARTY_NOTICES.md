# 第三方依赖与许可说明

**中文** | [English](THIRD_PARTY_NOTICES.en.md)

本说明列出当前完整工作区的主要随附依赖，不替代各目录的原始版权和许可文本。单产品包仅适用实际随附的内容，以包内 dependencies.lock.json 与 source-manifest.json 为准；未带入的字体或可选图形依赖不因此成为该包的一部分。

项目自有代码采用 [MIT 许可证](LICENSE)。以下声明适用于各自依赖，不以项目许可证覆盖第三方原始条款。保留各依赖原始声明；第三方权利不受项目分发方式影响。

| 依赖 | 用途 | 固定版本/来源 | 许可与包内位置 |
|---|---|---|---|
| Dear ImGui | 当前私有 UI 引擎；可选接入私有提交实现 | 1.92.5-docking，3912b3d9a9c1b3f17431aebafd86d2f40ee6e59c | MIT；third_party/imgui/LICENSE.txt |
| volk | Vulkan 演示和原生测试的加载实现 | 59d26900f53c7621a8ba8ab0e3f18d3bd883fa9a | MIT；third_party/volk/LICENSE.md |
| Vulkan-Headers | Vulkan 可选接入头文件 | 1d9bcc9af77d93ba355b15994b9f82a130e9df3a | 按文件 SPDX，Apache-2.0 或 MIT；third_party/vulkan-headers/LICENSE.md 及 LICENSES |
| Noto Sans SC | VioletUI 中文演示字体 | notofonts/noto-cjk，f8d157532fbfaeda587e826d4cd5b21a49186f7c | SIL Open Font License 1.1；products/VioletUI/assets/OFL.txt |

Vulkan-Headers 并非所有文件具有完全相同的声明：顶层许可说明区分文件，部分为 Apache-2.0 OR MIT，parse_dependency.py 等应以自身声明为准。完整文本为该目录 LICENSES/Apache-2.0.txt 与 MIT.txt。不要用本表覆盖逐文件授权。

字体文件为 NotoSansSC-Regular.otf，精确 SHA-256 与依赖源码快照在 dependencies.lock.json 中维护。保留 OFL 的版权、许可与字体命名条款；不得因它用于演示就删除许可。系统字体不复制进产品包。

## 分发与更新

DX11、DX12 和 Vulkan 的衍生提交适配位于 integration/renderers 对应 src/backend，保留 Dear ImGui 原始声明。third_party 内源码不修改；适配生成与检查见 integration/renderers/README.md（含接入模块的包中提供）。Vulkan 提交器可使用系统 loader 或宿主函数源，不链接 volk 全局表。

- 默认源码包包含当前引擎与必要依赖；VioletUI 带自身字体，SlateUI 不携带 VioletUI 资源。
- --with-integrations/--with-demos 按清单加入可选依赖，附原始声明；默认包不因本清单列有 Vulkan 就隐式依赖它。
- 运行包中仍应附与所含代码/资源对应的声明；静态链接不会免除随附声明要求。
- 依赖升级需同步固定 commit/内容摘要、构建兼容、原始许可、交付选择与本说明，不修改第三方源码来适配产品外观。

详细打包范围见 docs/Publishing.md。依赖升级时同步锁文件、原始许可及所选交付包。
