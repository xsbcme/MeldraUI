# 发布与源码交付

**中文** | [English](Publishing.en.md)

MeldraUI 自有代码采用 [MIT 许可证](../LICENSE)。源码、静态 SDK 和演示包保留该文件，第三方代码与字体保留各自原始许可，见[第三方声明](../THIRD_PARTY_NOTICES.md)。

## 交付形态

| 形态 | 用途 |
|---|---|
| 完整源码仓库 | 全产品、共享层、引擎、可选接入、演示、测试和构建工具 |
| 单产品源码包 | 所选产品及精确依赖，可选加入接入或演示，独立离线构建 |
| Windows 静态 SDK | 已安装的 VioletUI、共享运行时、DX11 与执行器目标；Debug `/MDd`、Release `/MD` |
| Windows 演示 ZIP | 十个 Release `/MT` EXE、一个可注入叠加层 DLL、字体、许可和启动脚本，供直接体验 |

单产品包不携带另一产品实现。SlateUI 目前是部分组件的独立架构示例。演示宿主不属于 SDK 依赖。

## 导出单产品源码

在仓库根运行 Python 3，输出路径必须尚不存在：

```powershell
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-source
python -B tools/ExportProduct.py VioletUI --with-integrations --output dist/VioletUI-integrations
python -B tools/ExportProduct.py VioletUI --with-demos --output dist/VioletUI-demos
python -B tools/ExportProduct.py SlateUI --output dist/SlateUI-source
```

`product.json` 声明产品、公共模块及接入范围，`dependencies.lock.json` 锁定依赖。导出器先校验、暂存、生成目录和 ZIP，再逐文件复核 SHA-256；失败时清理本次半成品，已有输出不覆盖。`source-manifest.json` 用于完整性检查。

使用方入口精简模式见[源码包指南](Customer-Delivery.md)。

## 独立消费验证

解压 ZIP 到源码树外的新目录：

```powershell
cmake -S . -B build -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build --config Release
./build/bin/Release/VioletUI.Sample.exe
```

SlateUI 使用对应程序名。Sample 与 Recipes 生成中立绘制帧，不打开图形窗口；图形演示另行运行。构建只使用包内依赖，不链接回原工作区。静态 SDK 使用其[已安装消费者](../tools/binary-package/README.md)验证导入目标和运行库匹配。

## 版本发布

### 0.8.0 发布范围

相对 `v0.7.0`，0.8.0 包含侧栏品牌/菜单图标定制、手动与响应式折叠、Card 自然高度参数及纯测量、通用 Grid 的 Rows/Masonry 布局，以及 Win32 透明层的链路收敛和生命周期修复。由于包含新增公开能力，工作区版本为 `0.8.0`；产品清单保留 VioletUI `0.15.0`、SlateUI `0.4.0`。Canvas 自定义绘制属于已有能力，0.8.0 补充双语使用资料和生成参考。

迁移要点：含图标回调的 Page/NavigationItem 数组使用 `const`，不再声明为 `constexpr`；Card 的分区测量回调只返回指定内容宽度下的内容高度，MeasureCard 统一计算自然边框盒尺寸，不重放绘制插槽；Rows/Masonry 由通用布局承载。交互区域的非法坐标或系统提交失败现在会抛异常，调用方应在运行边界处理；失败保留旧区域且可重试。

0.8.0 使用 `v0.8.0` 标签标记源码；Release 是否已公开及附件是否可用，以对应发布工作流和 Releases 页面为准。已有验证见[验证记录](Validation.md)；正式发版由匹配标签的工作流执行完整构建、独立消费者、演示和附件检查。

### 发布流程

工作区版本由根 CMake 管理，产品版本由各自 `product.json` 管理。发布标签使用工作区版本。`GetBuildInfo` 的构建修订计数不替代源码提交和标签。

[GitHub Actions](GitHub-Actions.md)为普通提交生成开发附件；匹配版本的 `v*` 标签在构建、测试、独立消费者和演示包检查通过后创建 Release。无后缀标签（含 `0.x`）发布正式版并设置为 Latest；带 `-rc` 等后缀的标签发布预发布版本。上传先进入草稿，附件齐全后公开；已发布标签、版本和同名附件不覆盖，修复使用新版本。

发布说明包含用户可见变化、迁移、依赖更新、构建配置和实际验证边界。发布前执行文档链接、用法/技能、图库和着色器同步检查，以及与改动相关的回归。具体命令见[验证指南](Validation.md)，文件范围见[仓库内容](Repository-Contents.md)。
