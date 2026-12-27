# 表格与调用方数据

**中文** | [English](Table.en.md)

显式包含 `<violet_ui/components/Table.h>`。`Table<Entry>` 展示借用的类型化行跨度和列描述。
记录、稳定行键、选择、筛选、分页切片和命令请求由应用拥有。Table 不查询、排序或分页数据，也不执行应用业务。

## 有界分配与滚动

`TableOptions.width`、`height` 是 border-box LU，默认均为 `0`，分别填满父级当前可用宽度和高度。
**`height=0` 要求父容器提供有界高度**，不是根据行数计算自然高度。
菜单使用 `MenuOptions.pageScroll=false`；有界 Card 使用 `CardOptions.bodyScroll=false`。
放入 Tabs 时，Tabs 用 `height=0.f` 或正总高度限定分配，并设置 `TabsOptions.bodyScroll=false`；
外层菜单或 Card 也应关闭正文滚动。

只有表格正文行纵向滚动。表头固定在自身纵向分配位置，并跟随正文横向滚动偏移，保持标题与列对齐。
筛选区、工具栏和页脚各自固定，页脚 Pagination 不随行滚动。对应容器共同处理溢出裁剪与命中。
尺寸使用 LU，按当前系统 DPI 换算一次。

表格外框统一扣一次 `components.card.padding`。筛选、工具栏、网格、页脚共享这层内边距，
可见区块之间使用 `components.table.sectionGap`，固定插槽不再额外缩进。
工具栏在网格上方；`TableColumn.header` 只替换某一列的标题内容。列头和正文单元格都由表格扣除
`components.table.paddingX/Y` 后再传入内容尺寸。

插槽继承调用处的控件间距。测量和绘制使用同一份参数与传入宽度，分栏页脚各用自己的宽度。
多个控件可自然排列，或用 Row/Column 自定方向和 gap；不要再次扣内边距或补空行模拟区块间距。

```cpp
// 在 DrawMenu 的页面回调中使用，recordsState 跨帧保留。
violet_ui_examples::DrawTable(context, recordsState);
// 外层 DrawMenu 传 {.pageScroll = false}。
```

完整组合见 [samples/recipes/Table.h](../samples/recipes/Table.h)，由 [Menu.h](../samples/recipes/Menu.h)
作为第五页使用。组件演示拥有独立的数据展示页，包含 360 条记录、选择模式、筛选、有界列宽、自定义单元格和固定分页。

## 列与自定义单元格

| 列字段 | 约定 |
|---|---|
| `id`、`title` | 列的稳定唯一身份与可独立变化的显示标题。 |
| `width` | 可选的显式 LU 列宽；未设置表示自动分配。 |
| `minWidth`、`maxWidth` | 默认最小宽度为 64 LU，最大宽度可选；边界约束列宽分配。 |
| `weight` | 自动列的正分配权重，默认为 1。 |
| `pin` | `TableColumnPin::Left` 或 `Right` 将显式宽度列固定在表格左右边缘；默认 `None`。 |
| `align` | 未显式设置时，固定宽度列默认居中，自动宽度列默认左对齐。 |
| `text` | 从类型化行生成显示文本；默认文本使用省略号、`align` 与 `tone`。 |
| `cell` | 覆盖 `text`，同步组合自定义控件。 |
| `header` | 可选的自定义表头，接收扣除单元格内边距后的内容宽度和高度。 |
| `verticalAlign` | 正文、表头及自定义内容整体的垂直对齐：`Top`、`Center`（默认）、`Bottom`。 |
| `cellMeasure`、`headerMeasure` | 按实际内容宽度纯测量自然高度 LU，确保自定义内容首帧精确对齐。 |

默认表头文字使用 `TextSize::Small`，默认正文文字使用 `TextSize::Body`，两者均在分配的表头/行内容区中
垂直居中，让标题与数据视觉区分。`align` 只控制默认文字的水平对齐，`verticalAlign` 控制所有内容的整体垂直对齐，
包括自定义 `header`、`cell`。多控件内部排列由调用方完成，不再额外为整个单元格补居中偏移。

自定义内容每帧至多执行一次。`cellMeasure`、`headerMeasure` 使用同样的字体、宽度和布局，返回不含单元格 padding 的自然高度；
不得绘制控件或写业务数据。未提供测量时，首帧或宽度/DPI 缓存失效帧从顶部绘制，后续用实际高度缓存对齐；
内容高度变化也可能延后一帧收敛。需要首帧准确定位时提供纯测量。

全部显示列为内置单行文字时只提交视口及键盘导航所需的行。每个自定义列都提供 cellMeasure 时，
表格按分配宽度每行每列纯测量一次，以所有列的最大自然高度和 rowHeight 最小值统一行几何；
正文与左右固定列共享同一组可变行高、裁剪和滚动范围。可见内容不再重复测量，屏幕外 cell/text 可能不执行。
测量必须涵盖实际绘制高度；低估会明确拒绝。任何自定义列未提供测量时，保留完整逐行提交并允许控件撑高。
key/selectable 始终检查全部行；宽度、DPI 和内容变化在本次调用重新测量，不跨帧猜测行高。
未设置自定义空状态时，表格复用 Empty 控件并在主体区域垂直居中。

自动列在扣除显式列和选择区域后，**按权重分配剩余宽度**，同时遵守各自最小、最大宽度。
2:1 权重表示在边界允许时按两份与一份分配剩余空间，并非按内容自动测宽。
最小宽度之和放不下时保留最小宽度并允许横向溢出，不把列压到最小值以下。固定列必须显式设置
`width`，表头和单元格都会固定在对应边缘；其余列仍使用同一横向滚动区。操作列通常放在配置末尾并设为
`pin = TableColumnPin::Right`。固定宽度列将 `align` 设为 `TextAlign::Center`，至少保留一列不设 `width`
并设置合适的 `minWidth`。全部自动列达到最大宽度后可能留下空白。调整演示窗口宽度可观察列宽重新分配和横向滚动。

鼠标停在固定列上时，滚轮同样滚动表格正文。选择列和两侧固定列占满视口时，所有列暂按声明顺序横向滚动，
恢复空间后自动重新固定。列头和单元格中的自动填宽控件使用扣除左右内边距后的宽度。

`TableCellContext` 提供当前跨度内的 `rowIndex`、稳定 `rowKey`、选中状态，以及不含单元格 padding 的
内容 `width`、`height`。自定义控件应适配这块分配；需要时增加行高最小值。
不要把 `rowIndex` 当作持久身份。`"status"`、`"inspect"` 等局部 ID 可以在 Table 的行、列作用域内重复。
组合公开 Tag、Button 等控件；单元格操作与整行激活独立。

```cpp
violet_ui::TableColumn<Record> action{
    .id = "action", .title = "操作", .width = 100.f, .minWidth = 100.f,
    .pin = violet_ui::TableColumnPin::Right,
    .cell = [&](const Record &record, const violet_ui::TableCellContext &cell) {
        if (violet_ui::Button(ui, "inspect", "查看", cell.width))
            inspectRequested = record.key; // 调用方请求，在绘制外消费。
    }};
```

列描述、跨度、视图和回调仅在同步调用期间借用。底层行和字符串必须存活到调用返回。
`rowKey` 必须返回借用的非空键，并在本次行跨度内唯一；应返回记录中保存的键视图，不能返回临时字符串或页内下标。

## 选择与返回结果

`TableSelection` 在调用方状态中拥有 `vector<string> keys`，提供 `Contains`、`SelectOnly`、
`SetSelected`、`Clear`。筛选、分页或重排后，同一键仍代表同一记录。

一次 Table 调用使用入口选择快照，行成员查询为常数时间；索引构建为预期 O(N+S)，不会因部分选择退化为逐行扫描选择数组。
表格的行选择、复选框和全选交互即时刷新本次快照。用户内容回调直接修改 keys 或调用选择方法时，
修改保留在调用方状态中，下次 Table 调用显示；不要依赖后续单元格在本次调用观察这些直接修改。

| `selectionMode` | 交互 |
|---|---|
| `None`（默认） | 无选择交互；是否保留已有键由应用决定。 |
| `Single` | 选择一个稳定键；`allowDeselect` 控制用户取消选择。 |
| `Multiple` | 多键选择，包含当前页全选。 |

表头全选或取消全选仅修改**当前传入行跨度**内允许选择的行。调用方已分页时，这就是当前页。
其他页以及被筛选隐藏的已选键都会保留。`TableData.selectable` 可排除不可选行；未设置表示全部可选。
记录删除或切换模式后何时清理键，由应用决定。演示在多选切换为单选时显式保留一个键，另设清空全部选择操作。

`selectOnRowClick`、`allowDeselect` 默认均为 true。`disabled` 禁用交互，祖先禁用仍优先。
`TableResult.selectionChanged` 比较调用前后的最终选择数组，包括用户回调造成的改变。
`rowActivated` 是行点击或键盘激活产生的自有 optional 稳定键；自定义单元格控件不会触发行激活。
`scroll` 返回滚动指标。业务命令请求应在绘制外消费。

## 插槽与分页组合

`TableSlots.filters`、`toolbar`、`footerStart`、`footerEnd` 各为独立 `TableSlot`。
`footerStart` 放左侧附加信息，例如已选记录数；`footerEnd` 放右侧 Pagination。
`TableOptions.footerStartWidth` 可覆盖左侧分配宽度，右侧使用页脚剩余宽度；两区固定并分别测量自身内容。
原 `footer` 保留为全宽替代方案；使用 `footerStart` 或 `footerEnd` 时应留空 `footer`，两种页脚形式不能混用。
`content(float width)` 接收分配的 LU 宽度，在有可用分配时每帧同步最多执行一次。
显式 `height` 优先于 `measure`；否则 `measure(float width)` 必须通过纯计算或公开 `Measure...`
接口返回高度，不绘制控件、不修改业务状态。提供明确高度或纯测量即可避免自然高度的一帧收敛。

两者均未设置时，自然插槽高度使用上一帧观测值：首次出现或动态变化可能需要一帧收敛。
不得为测量回放内容。自定义 `empty`、`loading` 回调接收分配的 LU 大小，可组合一次状态展示。
插槽只呈现 UI 并记录调用方意图，不执行网络请求、文件操作或其他业务命令。

配方展示两种即时尺寸方式：

```cpp
slots.toolbar.height = violet_ui::MeasureButton(ui, clearLabel).preferred.height;
slots.footerStart.content = [&](float width) {
    violet_ui::Text(ui, "已选 " + std::to_string(selection.keys.size()),
        {.layout = violet_ui::TextLayout::Ellipsis, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed});
};
slots.footerStart.measure = [&](float width) {
    return violet_ui::MeasureText(ui, "已选 0",
        {.layout = violet_ui::TextLayout::Ellipsis, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed}).preferred.height;
};
slots.footerEnd.content = [&](float width) {
    violet_ui::Pagination(ui, "pages", total, page, width);
};
slots.footerEnd.measure = [&](float width) {
    return violet_ui::MeasurePagination(ui, total, page, width).preferred.height;
};
```

调用方先筛选记录，使用 `GetPaginationInfo` 获得钳制后的范围，再把对应切片传给 Table。
配方中的筛选和页脚编辑在下一帧数据快照中生效；空范围传空跨度。
Pagination 只修改调用方页码、条数，不获取数据。远程加载和刷新策略由应用负责。
省略文本需要组合 Tooltip 才能查看完整值。自定义单元格示例按分配宽度测量文本，只有实际溢出时才启用 Tooltip。
Table 负责基于确定行几何的可见行提交；排序、分页和远程数据获取由调用方基于自己的数据状态实现。

搜索字段使用 `InputOptions.prefixIcon=IconName::Search`，在输入框内显示装饰前缀，与占位文字和清空操作
独立，不自动完成筛选。`MeasureInput` 与 `Input` 应传同一份 InputOptions，见[输入与表单](Components.md#输入与表单)。

`striped`、`showHeader`、`loading`、外框最小/最大尺寸、`rowHeight`、`headerHeight` 控制展示。
未设置的行高、表头高度继承产品 Theme。精确默认值见[公开头文件](../include/violet_ui/components/Table.h)，
独立分页约定见[分页指南](Pagination.md)。
