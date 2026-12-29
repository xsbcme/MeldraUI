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

### 0.9.1 反截屏调用路径修订

相对 `v0.9.0`，本补丁把 Win32Overlay 的截图/录屏排除从 user32 的 `SetWindowDisplayAffinity` / `GetWindowDisplayAffinity` 迁到 win32u 原生系统调用：x64 下在进程首次使用时从当前系统的 `win32u.dll` 桩读取服务号并构造自有 syscall 闸门，不写死版本号；解析失败即阻断并给出原因，不回退到 user32 或 win32u 导出。该路径仅支持 x64，在编译期强制。公共 API、默认选项语义与捕获边界（仍只影响遵守 `WDA_EXCLUDEFROMCAPTURE` 的捕获路径）不变，因此只递增工作区修订号；VioletUI `0.16.0`、SlateUI `0.5.0` 不变。

本机 Windows 10 22H2（19045）上 Debug / Release 的 `Hosting.Win32Overlay*` 六项测试各 6/6 通过，覆盖 D3D11/D3D12 叠加层的设置、读回、清回与多层协调。其他 Windows 版本与“桩被挂钩”的阻断分支未实机验证，由匹配标签的工作流在受支持的构建环境重新执行回归。

发布标签为 `v0.9.1`；附件范围与 `v0.9.0` 相同。

### 0.9.0 性能优化版本

相对 `v0.8.0`，工作区升级为 `0.9.0`，VioletUI 为 `0.16.0`，SlateUI 为 `0.5.0`。本版收敛表格选择与裁剪、布局纯测量、Runtime 绘制入口、输入缓冲、字体图集快照及四个提交器的 CPU 转换链路，并加入默认开启、可关闭的叠加层目标状态探测。没有修改固定的第三方依赖。

迁移与使用约定：

- Table 在每次调用入口建立选择快照；表格自身交互即时更新。内容回调直接修改调用方选择，下一次 Table 调用呈现，最终 `selectionChanged` 仍反映修改。
- 自定义列全部提供纯 `cellMeasure` 时共用可变行高裁剪；每行每列只测量一次，禁止重放绘制回调。缺少测量仍完整提交；测量低估实际高度明确拒绝。
- 新增 `InputQueue::Take(destination)` 以清空并交换复用缓冲，原 `Take()` 保持独立拥有语义；Runtime 自动使用复用途径。
- Win32Overlay 的 `detectTargetState` 默认开启；关闭可省去额外探测，基础跟随与显隐仍保留。覆盖显示器只是几何观察，不保证独占全屏可叠加。

本机最终 Debug / Release 各 59/59 CTest 通过，两产品独立源码包离线客户验证通过。相对上一轮已优化基线，10,000 行半选表格由 404.233 ms 降至 19.073 ms，可测量变高固定列表格由 26.376 ms 降至 2.192 ms；这些是特定 CPU 压力用例，不代表 FPS。瀑布流减少测量与分配，但没有稳定 CPU 加速结论。完整数据和未加速场景见[验证记录](Validation.md)。没有新增人工视觉、多屏或跨 GPU 验收。

发布标签为 `v0.9.0`；附件包括演示包、VioletUI 静态 SDK、两款含接入源码包、版本元数据及 SHA-256。对应标签工作流完成构建、独立消费者和附件校验后公开 Release，以实际工作流和 Releases 页面为准。

### 0.8.0 发布范围

相对 `v0.7.0`，0.8.0 包含侧栏品牌/菜单图标定制、手动与响应式折叠、Card 自然高度参数及纯测量、通用 Grid 的 Rows/Masonry 布局，以及 Win32 透明层的链路收敛和生命周期修复。由于包含新增公开能力，工作区版本为 `0.8.0`；产品清单保留 VioletUI `0.15.0`、SlateUI `0.4.0`。Canvas 自定义绘制属于已有能力，0.8.0 补充双语使用资料和生成参考。

迁移要点：含图标回调的 Page/NavigationItem 数组使用 `const`，不再声明为 `constexpr`；Card 的分区测量回调只返回指定内容宽度下的内容高度，MeasureCard 统一计算自然边框盒尺寸，不重放绘制插槽；Rows/Masonry 由通用布局承载。交互区域的非法坐标或系统提交失败现在会抛异常，调用方应在运行边界处理；失败保留旧区域且可重试。

0.8.0 使用 `v0.8.0` 标签标记源码；Release 是否已公开及附件是否可用，以对应发布工作流和 Releases 页面为准。已有验证见[验证记录](Validation.md)；正式发版由匹配标签的工作流执行完整构建、独立消费者、演示和附件检查。

### 发布流程

工作区版本由根 CMake 管理，产品版本由各自 `product.json` 管理。发布标签使用工作区版本。`GetBuildInfo` 的构建修订计数不替代源码提交和标签。

版本遵循 [Semantic Versioning 2.0.0](https://semver.org/lang/zh-CN/)，依据公开契约及交付包范围判定，不按性能提升幅度或代码行数决定：

- 兼容的问题修复及内部性能优化递增修订号 `PATCH`；兼容新增公开能力或公开 API 弃用递增次版本 `MINOR`，修订号归零。
- `1.0.0` 起，不兼容公开契约的修改递增主版本 `MAJOR`，次版本和修订号归零。SemVer 将 `0.y.z` 定义为初始开发阶段；本项目在该阶段约定不兼容契约修改也递增次版本，并明确迁移要求。
- 产品版本覆盖其交付的公开共享机制与可选接入，不能只检查自身控件头文件；共享公开能力变化时同步评估受影响产品。纯内部共享优化仍可使用修订号。
- 已发布版本和标签不可修改；预发布使用 `-rc.1` 等标识，构建信息和修订计数不替代版本升级。

[GitHub Actions](GitHub-Actions.md)为普通提交生成开发附件；匹配版本的 `v*` 标签在构建、测试、独立消费者和演示包检查通过后创建 Release。无后缀标签（含 `0.x`）发布正式版并设置为 Latest；带 `-rc` 等后缀的标签发布预发布版本。上传先进入草稿，附件齐全后公开；已发布标签、版本和同名附件不覆盖，修复使用新版本。

发布说明包含用户可见变化、迁移、依赖更新、构建配置和实际验证边界。发布前执行文档链接、用法/技能、图库和着色器同步检查，以及与改动相关的回归。具体命令见[验证指南](Validation.md)，文件范围见[仓库内容](Repository-Contents.md)。
