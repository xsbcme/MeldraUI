# VioletUI · 用法与组合模板

**中文** | [English](Usage.en.md)

VioletUI 0.15.0 是完整深色产品；本资料只覆盖它及其公开共享机制，不代表其他风格拥有相同组件。

## 帧与状态

- Runtime、Context、MenuState 和业务值创建一次并跨帧保存。组件只返回意图或修改调用方值，业务命令在绘制外处理。
- 真实窗口中先转发输入，再 BeginFrame → DrawMenu → End → 提交 RenderFrame → Present。DrawMenu 自带 StyleScope；独立控件需 StyleScope 和实际容器。
- 使用系统当前窗口的 DPI 和客户区，所有组件尺寸传 LU；不要提供额外的应用缩放或把像素直接当 LU。示例 main 中固定显示参数仅用于无窗口验证。
- 稳定 ID 与显示文案分开；std::span/string_view 和插槽同步借用，不保存临时地址。Input 缓冲区可写、容量固定并含零结尾。
- SetTheme 使用 GetTheme 副本，需在本实例所有 StyleScope 之外调用。只修改本产品主题，不引入跨产品控件或全局主题。

## 参数与返回值

| 参数 | 约定 |
|---|---|
| `ui` | 所属产品 Context 的引用，绑定到一个 Runtime；不同产品类型不能互换。 |
| `id / instanceId` | 稳定且在作用域内唯一的零结尾 ID；不使用会变动的文案或排序下标。 |
| `width / sizeLU` | 96 DPI 基准 LU；0、负数继承值和最小宽度语义逐控件读取声明，不能统一假定。 |
| `buffer / value / state` | 调用方持有的可写数据；Input 缓冲区需含零结尾，optional<int> 区分 Select 空值。 |
| `options / spans / slots` | Options 为当前调用配置；跨度、文案视图与插槽只在同步调用中借用。 |
| `result` | 按具体函数区分激活、变化、提交和关闭；不是统一事件总线或双向绑定注册。 |

## 可组合模板

### 菜单外壳、卡片和主题

组合六个页面，包含固定标签栏、独立滚动正文和填满父区域的 Table，并在独立 overlay 插槽提交弹窗。ConfigureAppearance 需在绘制作用域外调用。 菜单模板演示自定义 Logo 和菜单图标、固定展开宽度及调用方持有的折叠偏好；跨进程保存由应用在绘制之外处理。

[Menu.h](../samples/recipes/Menu.h)

### 表单与可写业务数据

组合 Form/FormItem、Input、Switch、Slider、InputNumber 与 Select。较高字段使用纯 Measure 插槽；Save 仅设置调用方请求。

[Settings.h](../samples/recipes/Settings.h)

### 颜色气泡、确认框与消息

ColorField 展示并编辑当前颜色；确认框在 overlay 提交，业务请求在绘制外消费并清零。

[Overlays.h](../samples/recipes/Overlays.h)

### 分页与业务数据切片

分页只改变页码与条数；应用消费 refreshRequested，按 GetPaginationInfo 返回的范围自行取数。

[Pagination.h](../samples/recipes/Pagination.h)

### 固定标签栏与独立滚动正文

Tabs.height=0.f 填满无滚动的父区域；Menu.pageScroll=false 或 Card.bodyScroll=false。选中值由调用方持有，缩窄后箭头浏览不会改变当前页。

[Tabs.h](../samples/recipes/Tabs.h)

### 稳定行键、自定义单元格与表格分页

Table.height=0 填满有界且不滚动的父区域，只有正文纵向滚动、表头横向同步；自动列按权重分配剩余宽度并遵守最小/最大值，固定宽度列默认居中，固定列可停靠左右边缘，过窄时横向滚动。调用方筛选、切片并持有单选/多选稳定键，本页全选保留跨页选择。Tag/Button 单元格只记录意图；筛选/工具栏/页脚用明确高度或纯测量避免自然高度的一帧收敛，插槽只执行一次且不执行业务。详见配套表格指南。 搜索框使用 prefixIcon=IconName::Search；footerStart 显示已选数，footerEnd 放 Pagination。默认表头小字号、正文 Body，默认文字垂直居中。

[Table.h](../samples/recipes/Table.h)

### Card 尺寸参数与通用 Grid 布局

同一 Card 通过 height=Auto 获取自然高度；纯测量计算内部空间。通用 Grid 在 Rows/Masonry 间切换，混排 Card 和普通文字；隐藏项不占位，外层负责滚动。

[CardLayouts.h](../samples/recipes/CardLayouts.h)

模板由 `samples/Recipes.cpp` 一起编译；打开 `MELDRA_UI_BUILD_SAMPLES=ON`，构建 `VioletUI.Recipes`。所有样例只链接产品公开目标。

参数声明：[API](api/index.md)
