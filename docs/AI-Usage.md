# AI 使用指南与可编译模板

**中文** | [English](AI-Usage.en.md)

每套产品维护独立 Skill，面向源码使用者，说明组件、公开参数、组合模板与生命周期。它不是开发代理的项目规范，也不包含库实现。

| 产品 | 使用说明 | API | Skill |
|---|---|---|---|
| VioletUI 0.13.0 | [用法与模板](../products/VioletUI/docs/Usage.md) | [完整索引](../products/VioletUI/docs/api/index.md) | [violet-ui](../products/VioletUI/skills/violet-ui/SKILL.md) |
| SlateUI 0.3.0 | [用法与模板](../products/SlateUI/docs/Usage.md) | [完整索引](../products/SlateUI/docs/api/index.md) | [slate-ui](../products/SlateUI/skills/slate-ui/SKILL.md) |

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

## 宿主接口重构资料

接入前阅读[宿主接口重构与迁移](Host-Integration-Migration.md)。两个产品 Skill 均增加按需读取的 `references/host-integration.md/.en.md` 和 `references/api-host.md/.en.md`，覆盖执行器契约、平台绑定撤销、渲染器/着色器注入、关闭排空和源码/静态包区别。API 快照只采集本产品清单声明的可选模块；资料存在不表示默认源码包包含这些模块。

以上资料由同一生成器同步。`source-manifest.json` 的 `inputs` 记录随基本源码包提供的来源，`optionalInputs` 记录可选接入头的摘要，允许纯 UI 包省略对应实现。Skill 的 assets 仍是源码接入模板；使用静态包时采用包内 CMake 导入目标，不能直接照搬 assets 的 add_subdirectory。

新项目、预览入口和包升级先执行 Skill 入口的接入检查：核对实际链接快照，为每种输入确定来源，确认滚轮参数/单位和页面滚动归属。通用问题维护在宿主参考中，由两个产品 Skill 同步携带；产品专属容器设置留在对应入口，不引用具体消费项目。遇到“能拖拽但不能滚轮”时，按参考中的分层证据定位，不能把演示成功等同于当前宿主已通过。

## 模板有哪些

| 产品 | 模板 | 内容 |
|---|---|---|
| VioletUI | recipes/Menu.h | 跨帧状态、主题、菜单、五个页面、卡片与 Table |
| VioletUI | recipes/Settings.h | Form/FormItem、输入、开关、滑块、数字与下拉 |
| VioletUI | recipes/Overlays.h | ColorField 颜色字段、确认框、消息 |
| VioletUI | recipes/Pagination.h | 页码、范围计算与刷新意图 |
| VioletUI | recipes/Tabs.h | 固定单行标签栏与独立滚动正文 |
| VioletUI | recipes/Table.h | 稳定行键、调用方筛选/分页/选择、Tag/Button 单元格与固定页脚 |
| SlateUI | recipes/Menu.h、recipes/Settings.h | 浅色菜单与已有基础控件组合 |
| 两者 | Frame.cpp、Recipes.cpp、CMakeLists.txt | 最小帧流程与可直接构建的模板工程 |

模板生成绘制数据，不打开系统窗口。真实运行按接入指南转发输入、获取系统显示参数、提交 RenderFrame 并 Present。调用方跨帧持有状态，网络/文件等业务在绘制回调之外处理。

组合 Table 时先读取 `data` API 分组与[表格指南](../products/VioletUI/docs/Table.md)，复用第五页配方。
`height=0` 填满有界且不滚动的父区域；嵌入有界 Tabs 时设置 `TabsOptions.bodyScroll=false`，让 Table 自行处理正文滚动。
稳定键选择保留跨页数据，筛选与切片由应用完成；插槽使用明确高度或纯测量，每帧最多一次且不执行业务。

从工作区根验证 VioletUI 模板工程：

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release --target Usage
.\build\skill-violet\Release\Usage.exe
```

SlateUI 替换 Skill 路径和构建目录。安装后的 Skill 不依赖原工作区位置：-S 指向该 Skill 的 assets，MELDRA_UI_SOURCE_DIR 指向匹配产品源码包。客户无需先生成文档才能构建。

## 维护方式

公开头文件和产品 samples/recipes 是参数与模板的来源；docs/usage.json 保存分组、场景说明和参数语义。生成器同步人类 API 文档、Skill references 与模板副本，不尝试正则解析 C++。新增公开头必须且仅归入一个分组，另一产品的头不能混入。

```powershell
python -B tools/UpdateUsageSkills.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/tests/UsageSkillsTests.py
cmake --build --preset release --target VioletUI.Recipes SlateUI.Recipes
ctest --preset release -R 'Recipes|Tools.UsageSkills'
```

--check 不修改文件；新增头、公开声明、模板或版本未同步会失败。source-manifest.json 记录来源 SHA-256；SKILL.md 路由和代理元数据由维护者审阅。仓库 Skill 更新后，重新复制到本机技能目录更新安装副本。

## 提交和交付边界

产品 Skill、用法资料和模板随所属产品源码包交付。安装 Skill 不依赖工作区开发指令或另一产品；保留完整目录结构及来源摘要。导出与独立消费检查见[发布指南](Publishing.md)。
