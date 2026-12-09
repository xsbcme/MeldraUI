# 输入、选择、数据、反馈与导航

**中文** | [English](Components.en.md)

以下组件属于 VioletUI 0.12.0。都在 DrawMenu 或 StyleScope 中调用，业务数据由调用方持有；组件尺寸为 LU；Canvas 坐标和 DrawLayout 的 size 参数使用绘制像素，Rect 参数仍为 LU。稳定 ID 与显示文案分离。

## 输入与表单

```cpp
std::array<char, 128> name{};
auto result = violet_ui::Input(ui, "name", name, 260,
    {.placeholder="请输入名称", .clearable=true});
if (result.submitted) { /* 调用方保存数据 */ }
```

InputResult.changed 只在缓冲区实际变化时为 true；submitted 是 Enter，cleared 是清空，三者分别报告。默认 bool 重载兼容原有逐次编辑语义。readOnly 可选择文本但不改值/清空/提交；disabled 服从外层原生禁用，password 用于单行隐藏显示。

Textarea 使用同样的可写缓冲区，Enter 换行，height 控制区域高度；内部溢出使用原生滚动。

`InputOptions.prefixIcon` 为可选 `IconName` 装饰，默认未设置。搜索框用 `prefixIcon=IconName::Search`，
输入框在已分配宽度内为图标预留空间；它不新增操作或筛选行为，与占位文字、只读/禁用和清空独立。
`MeasureInput` 与 `Input` 传同一份选项，调用方继续持有可写文本与搜索策略。

```cpp
int quantity=2;
violet_ui::InputNumber(ui,"quantity",quantity,240,
    {.minimum=0,.maximum=10,.step=1});
float amount=1.25f;
violet_ui::InputNumber(ui,"amount",amount,240,
    {.commitOnEnter=true,.minimum=0,.maximum=100,.step=.25,.precision=2});
```

InputNumber 不在被动绘制时改值。合法编辑与步进按范围收敛；溢出/非有限/不完整文本不写回，浮点接受时按 precision 取整。Enter 模式草稿保留在原生编辑状态，Enter 才提交，Esc 或失焦不提交；步进按钮立即改值。step=0 隐藏步进，窄区域也会省略步进按钮。

FormItem 的 required 只画标记；status/help/message 只显示调用方校验反馈，message 优先于 help。Default 字段状态继承 FormItem，显式状态覆盖，退出后恢复。不提供模型注册或自动规则系统。FormItem 需要包含更高的清空/步进输入时，用相应 MeasureInput/MeasureInputNumber 的高度传给 contentHeight；Textarea 同理。

## 数据选择与命令

```cpp
constexpr violet_ui::SelectOption choices[]{
    {1,"balanced","均衡"},{2,"quality","画质"},{3,"locked","不可用",true}
};
std::optional<int> selected;
violet_ui::Select(ui,"mode",choices,selected,260,{.clearable=true});
```

Select 为单选，空值用 nullopt；未知值保留并显示占位文字，空选项显示空提示。每项 id/value 都须唯一，标签可重复。支持清空、只读、禁用和 FieldStatus；复用原生 Popover/Selectable，鼠标或键盘选择后关闭，Escape 关闭，焦点遵从原生栈。当前没有搜索、多选或虚拟列表。

Dropdown 接收 DropdownItem 列表与 reference 回调，返回当帧 optional<int> 操作标识；支持禁用项、图标、分隔线及语义色，不保存选中状态，不执行命令。业务方处理结果。reference/content 生命周期与 Popover 一致，回调不保存到下一帧。

## 反馈与导航

- Icon 是独立矢量图标；IconButton 加入按钮激活、禁用、选中与可选背景。调用方组合 Tooltip 或文字解释操作。
- Spinner 只绘制旋转状态，speed=0 停止动画，不管理任务。
- Loading 包裹明确 LU 大小的区域，内容可见时执行一次；active 控制遮罩，blocking 控制原生禁用联动。遮罩在所属区域上方绘制并受裁剪，不使用全局前景层。
- Empty 默认图标与描述，可替换 illustration 并提供 actions 插槽。默认图标与说明逐行水平居中，各段间距统一读取 components.feedback.gap（默认 spacing.sm）。只占自然内容高度，父级决定 Card 等背景及整体垂直位置。插槽接收完整 LU 宽度并自行组合内部布局；示例使用居中 Row 放置按钮和自定义图示，每个插槽只执行一次。MeasureEmpty 只测默认图标和描述，不含自定义插槽。
- Alert 在布局流中显示持续信息，tone 为语义色，可选图标、描述和关闭。返回关闭意图，由调用方隐藏；不同于临时 Message 与模态 Dialog。
- NavigationMenu 接收 NavigationItem 与调用方选中值，支持横向、纵向、图标和 iconOnly。NavigationGroup 提供标题及同步内容，嵌套展开组合 Collapse。组件不负责路由、页面、滚动或菜单外壳。

纯 Measure 接口不提交控件、不改数据、不执行插槽。需要换行的测量显式传分配宽度；绘制 width=0 的支持范围以各头文件说明为准。配置入口与继承关系见 Theme.md，演示按职责集中于输入（5）、选择（6）、导航（9）与页面反馈（11）等页，完整目录见[组件演示目录](../../../docs/Component-Demos.md)。

TextOptions.align 可选 Left（默认）/Center/Right，在已分配宽度中逐行对齐，包含自动换行；不改变测量高度或父容器定位。

## 颜色字段

ColorSwatch、ColorPicker 与 ColorField 的完整参数和输入约定见[颜色控件指南](Colors.md)。

## 标签页

Tabs 单行溢出通过两侧箭头浏览，切换后自动露出激活项。固定标签栏和正文独立滚动的参数、父容器组合见[标签页指南](Tabs.md)。

## 表格数据展示

`Table<Entry>` 借用类型化记录和列。默认 `height=0` 填满有界父区域，使用
`MenuOptions.pageScroll=false`、`CardOptions.bodyScroll=false`，或有界 Tabs 的 `bodyScroll=false`。
只有正文行纵向滚动，表头横向同步；筛选区、工具栏和页脚固定。
默认表头使用 `TextSize::Small`，正文使用 `TextSize::Body`，默认文字垂直居中。
页脚可拆为左侧 `footerStart` 统计和右侧 `footerEnd` Pagination，`footerStartWidth` 可覆盖左侧宽度；
原全宽 `footer` 是互斥的替代方案。
自动列按正权重分配剩余宽度并遵守最小/最大值，最小宽度放不下时横向溢出。
自定义单元格在分配的内容尺寸中组合公开 Tag、Button 等控件。

调用方持有稳定键 `TableSelection`，支持 None/Single/Multiple；本次行跨度全选保留跨页及筛选隐藏键。
应用自行筛选、切片，并在绘制外消费操作请求。插槽每帧最多一次且不执行业务；明确高度或纯测量
避免自然插槽高度的一帧收敛。Table 支持固定宽度列吸附左右边缘；排序、虚拟化和取数由调用方负责。
完整约定见[表格指南](Table.md)与[客户配方](../samples/recipes/Table.h)。
