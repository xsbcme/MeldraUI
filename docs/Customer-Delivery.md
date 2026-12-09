# 使用方源码包

**中文** | [English](Customer-Delivery.en.md)

自有代码采用 [MIT 许可证](../LICENSE)，源码包必须保留根 LICENSE；依赖保留原始许可。打包复制已确定的许可，不自行选择或改写条款。

每套产品分别导出，只携带本产品、声明的共享模块、引擎、固定依赖与选定接入。VioletUI 是完整当前组件实现；SlateUI 是少量独立组件的架构验证，范围以公开头和随包文档为准。

```powershell
python -B tools/ExportProduct.py VioletUI --customer --with-demos --output dist/VioletUI-consumer-source
python -B tools/ExportProduct.py SlateUI --customer --output dist/SlateUI-consumer-source
```

`--customer` 是现有使用方资料精简模式：生成双语入口、使用说明、源码状态、Build.cmd 与 delivery.json；`--maintainer` 可选，仅提供来源署名。输出目录必须为新目录，文件摘要和 ZIP 通过检查后才输出。

包内保留公开 API、实现所需 internal/detail、参数索引、模板、独立使用技能和原始依赖声明。排除其它产品实现、Git 历史、工作区开发指令、临时材料、本机配置和编译缓存。资料按允许清单选取，新增专题需先确认相关文件及链接随包闭合。

从最终 ZIP 在新目录解压，核对摘要，使用包内源码与依赖构建，再运行 Sample/Recipes 与选定演示；UI-only、图形运行及人工视觉检查分别记录。每个发布版本均从对应源码重新生成并验收。

完整导出流程见[发布指南](Publishing.md)。
