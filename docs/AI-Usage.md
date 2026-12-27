# AI 使用指南与可编译模板

**中文** | [English](AI-Usage.en.md)

每套产品维护独立 Skill，面向源码使用者，说明组件、公开参数、组合模板与生命周期。它不是开发代理的项目规范，也不包含库实现。

| 产品 | 使用说明 | API | Skill |
|---|---|---|---|
| VioletUI 0.15.0 | [用法与模板](../products/VioletUI/docs/Usage.md) | [完整索引](../products/VioletUI/docs/api/index.md) | [violet-ui](../products/VioletUI/skills/violet-ui/SKILL.md) |
| SlateUI 0.4.0 | [用法与模板](../products/SlateUI/docs/Usage.md) | [完整索引](../products/SlateUI/docs/api/index.md) | [slate-ui](../products/SlateUI/skills/slate-ui/SKILL.md) |

VioletUI 为完整组件库，包含 Table 数据表格，组件演示共 16 页（索引 0–15）；Table 位于 `--page=15`，目录见[组件演示](Component-Demos.md)。SlateUI 仅有 Button、Input、Select、Card 与 Menu。相似命名不代表功能相同。未来产品可以沿用资料结构，控件仍独立实现。

## 安装与调用

将产品 skills/ 下的整个 Skill 文件夹复制到 AI 工具支持的技能目录，保留 references/assets/agents 结构；仅复制 SKILL.md 会丢失参数和模板。Codex 默认用户技能目录为 $CODEX_HOME/skills，未设置时为用户主目录下的 .codex/skills。

明确指定 Skill，并给出产品源码实际位置，例如：

```text
使用 $violet-ui，为当前应用组合一页设置菜单。
从我提供的 VioletUI 源码包读取实际公开 API，复用表单、Card 和颜色气泡模板。
业务状态由应用持有；保存按钮只返回保存意图。
```

按任务读取对应 API 分组。references 含完整公开头声明、重载、Options 默认值和源注释；recipes 解释参数单位、结果和借用关系。Skill 快照与源码版本不同，应先查实际包内公开头，不猜测新接口。

## 宿主方案与适配器参考

每款产品 Skill 的入口先要求阅读 `references/schemes.en.md` / `.md`。方案矩阵由 `skills-src/catalog.json`、产品的 `skillSchemes` 和 `integrationModules` 生成，只列出本产品实际声明的方案、目标、参考和模板：

- `source-ui`：默认源码包只链接产品目标，使用现有 `assets/Frame.cpp`、`Recipes.cpp`。
- `source-own-host`：`--with-integrations` 源码包；业务自己持有 HWND、设备、交换链和 Present，按需链接 `MeldraUI.Platform.Win32` 与一个渲染提交器。
- `source-overlay`：`--with-integrations` 源码包；显式链接 `MeldraUI::Hosting::Win32Overlay` 获得独立 D3D11/D3D12 + DirectComposition 透明叠加层（默认目标 D3D11，`.D3D12` 目标同 API）。绑定 `targetWindow` 时可启用内置目标跟随，`topMost=false` 创建为目标 owned 窗口；外部 `SetStateProvider` 优先覆盖几何/可见性，`SetInteractiveRegions` 限定可点击菜单矩形，非交互 HUD 与交互层各用独立 Runtime。模板为 `assets/source-overlay/`，默认 Insert 切换菜单由业务持有。当前静态 SDK 不包含该目标。
- `source-execution`：只有清单声明 `integration/execution` 的产品才生成，例如 VioletUI 的 `MeldraUI.Execution` 与可选 SerialWorker。
- `static-sdk-dx11`：当前只有 VioletUI 的已安装 Windows 静态 SDK，仅含产品、DX11、Execution 与可选 SerialWorker，不含 Win32 平台绑定、叠加层宿主或 DX9/DX12/Vulkan；模板为 `assets/static-sdk/`。

旧的扁平 `api-host` 已拆分为 `references/api-adapters.en.md/.md` 索引与每模块一个 `api-adapter-*.md` 快照。`references/host-integration` 覆盖自建宿主、迁移、滚轮诊断和关闭排空；`host-overlay`、`host-execution`、`static-sdk` 只在对应方案声明时生成。`source-manifest.json` 记录 `inputs`（基本源码）、`optionalInputs`（可选接入头与说明）、`skillSources`（方案目录、指南与模板源）、`schemes` 与 `adapters`。

新项目、预览入口和包升级先执行 Skill 入口的方案选择：核对实际链接快照，只加载当前方案的参考和适配器快照，为每种输入确定来源，确认滚轮参数/单位和页面滚动归属。通用宿主问题留在共享指南；产品专属容器设置留在对应 API 分组，不引用具体消费项目。遇到“能拖拽但不能滚轮”时，按参考中的分层证据定位，不能把演示成功等同于当前宿主已通过。

## 模板有哪些

| 产品 | 模板 | 内容 |
|---|---|---|
| VioletUI | recipes/Menu.h | 跨帧状态、主题、菜单、六个页面、卡片与 Table |
| VioletUI | recipes/Settings.h | Form/FormItem、输入、开关、滑块、数字与下拉 |
| VioletUI | recipes/Overlays.h | ColorField 颜色字段、确认框、消息 |
| VioletUI | recipes/Pagination.h | 页码、范围计算与刷新意图 |
| VioletUI | recipes/Tabs.h | 固定单行标签栏与独立滚动正文 |
| VioletUI | recipes/Table.h | 稳定行键、调用方筛选/分页/选择、Tag/Button 单元格与固定页脚 |
| VioletUI | recipes/CardLayouts.h | Card 尺寸参数与纯测量、通用 Rows/Masonry、卡片与普通文字混排 |
| SlateUI | recipes/Menu.h、recipes/Settings.h | 浅色菜单与已有基础控件组合 |
| 两者 | `source-ui` 的 Frame.cpp、Recipes.cpp、CMakeLists.txt | 最小无窗口帧流程与可直接构建的模板工程 |
| 两者 | `source-overlay/main.cpp`、`CMakeLists.txt` | 在 `Win32Overlay::Draw` 中组合本产品真实菜单；这是窗口叠加层模板，不是 headless 样例 |
| VioletUI | `static-sdk/main.cpp`、`CMakeLists.txt` | 通过 `find_package(VioletUI CONFIG REQUIRED)` 使用已安装 SDK 的无窗口帧流程 |

`source-ui` 模板只生成绘制数据，不打开系统窗口；`source-overlay` 模板打开真实交互叠加层并 Present；静态 SDK 模板使用导入目标。真实宿主按接入指南转发输入、获取系统显示参数、提交 RenderFrame 并 Present。调用方跨帧持有状态，网络/文件等业务在绘制回调之外处理。

组合 Table 时先读取 `data` API 分组与[表格指南](../products/VioletUI/docs/Table.md)，复用第五页配方。
`height=0` 填满有界且不滚动的父区域；嵌入有界 Tabs 时设置 `TabsOptions.bodyScroll=false`，让 Table 自行处理正文滚动。
稳定键选择保留跨页数据，筛选与切片由应用完成；插槽使用明确高度或纯测量，每帧最多一次且不执行业务。

组合自然高度 Card 时读取[卡片尺寸与网格布局](../products/VioletUI/docs/Cards.md)，复用第六页配方。Card 的 width/height 复用公共 Dimension；measureHeader/measureBody/measureFooter 只返回内容高度，内部边距和分隔线由 Card 计算。Grid/Masonry 属于共享纯布局，可排列任意内容；调用方持有稳定 ID，并组合滚动与裁剪。

从工作区根验证 VioletUI 模板工程：

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release --target Usage
.\build\skill-violet\Release\Usage.exe
```

SlateUI 替换 Skill 路径和构建目录。叠加层模板使用 `assets/source-overlay`，要求匹配的 `--with-integrations` 源码包或工作区；静态 SDK 模板只随 VioletUI 生成，配置时传 `-DVioletUI_DIR=<安装包>/lib/cmake/VioletUI`。安装后的 Skill 不依赖原工作区位置。客户无需先生成文档才能构建。

从工作区验证叠加层与静态 SDK 模板：

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets/source-overlay -B build/skill-violet-overlay -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet-overlay --config Release --target Usage
.\build\skill-violet-overlay\Release\Usage.exe

cmake -S products/VioletUI/skills/violet-ui/assets/static-sdk -B build/skill-violet-sdk -DVioletUI_DIR="<installed-sdk>/lib/cmake/VioletUI"
cmake --build build/skill-violet-sdk --config Release --target Usage
.\build\skill-violet-sdk\Release\Usage.exe
```

叠加层模板是交互式真实窗口，点击 `Close overlay` 或按 Alt+F4 结束。

## 维护方式

公开头文件和产品 samples/recipes 是产品 API 与参数模板的来源；`docs/usage.json` 保存分组、场景说明和参数语义。`skills-src/catalog.json` 定义共享指南、适配器头选择与方案；`skills-src/templates/<Product>/` 和 `skills-src/guides/` 保存方案专属模板与静态 SDK 指南。生成器同步人类 API 文档、Skill references、方案矩阵、每模块适配器快照和模板副本，不尝试正则解析 C++。新增公开头必须且仅归入一个分组；每个 `integrationModules` 模块必须至少归入一个已声明方案；方案要求的模块缺失、适配器未分类或模板缺失都会使生成失败。

```powershell
python -B tools/UpdateUsageSkills.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/tests/UsageSkillsTests.py
cmake --build --preset release --target VioletUI.Recipes SlateUI.Recipes
ctest --preset release -R 'Recipes|Tools.UsageSkills'
```

--check 不修改文件；新增头、公开声明、方案、模板或版本未同步会失败。source-manifest.json 记录来源 SHA-256、已声明方案与适配器映射；SKILL.md 路由和代理元数据由维护者审阅。仓库 Skill 更新后，重新复制到本机技能目录更新安装副本。

## 提交和交付边界

产品 Skill、用法资料和模板随所属产品源码包交付。安装 Skill 不依赖工作区开发指令或另一产品；保留完整目录结构及来源摘要。导出与独立消费检查见[发布指南](Publishing.md)。
