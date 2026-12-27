# 组件演示

**中文** | [English](Component-Demos.en.md)

VioletUI 共 16 页。DX9、DX11、DX12、Vulkan 使用相同的页面源码和目录，根目录 `RunDemo.cmd Dx11 Debug` 启动，默认打开“设计 · 样式标准”。直接运行可执行文件并传 `--page=5` 等参数定位页面，页码从 0 开始。切页正文回到顶部，正文与卡片只在实际溢出时滚动。

| 参数 | 页面 | 内容 | examples/component-demo/pages 目录 |
|---|---|---|---|
| 0 | 设计 · 样式标准 | 色板、全部间距/字号/圆角档位、边框、禁用/动效、组件覆盖与恢复继承、跨组件预览 | foundation/StyleControls |
| 1 | 布局 · 盒模型 | Row/Column/Box、margin/border/padding、Spacer、权重、嵌套、换行、菜单移动/调整大小开关 | layout/LayoutExamples |
| 2 | 布局 · 内容容器 | AutoResizer、Scrollbar、双轴滚动、Card 固定头尾/自然高度、通用 Grid/显式瀑布流、Collapse/嵌套 | layout/ContainerControls |
| 3 | 基础 · 操作 | Button 变体/选中/禁用、Icon、IconButton、CloseButton | basic/Actions |
| 4 | 基础 · 展示 | Text 语义/换行/裁剪/省略、Avatar、Tag、Badge、Divider | basic/Display |
| 5 | 表单 · 输入 | Input 基础/清空/密码/只读、Textarea、整数/浮点 InputNumber/步进/提交、Slider | form/Inputs |
| 6 | 表单 · 选择 | Switch、Checkbox/Group、Radio/Group、Segmented、Select/清空/只读/空列表 | form/Selection |
| 7 | 表单 · 颜色 | ColorSwatch/ColorPicker/ColorField、HEX、RGB/RGBA、透明度、只读/禁用与重排 | form/ColorControls |
| 8 | 表单 · 组合与校验 | Form/FormItem、标签配置、嵌套禁用/联动、required/help/message 与调用方校验 | form/Forms |
| 9 | 导航 · 菜单与标签 | NavigationMenu/Group、横纵方向、Dropdown 命令、Tabs/TabPane | navigation/Navigation |
| 10 | 导航 · 分页 | 列表联动、页码/条数/跳页、禁用/零数据、自动简约与恢复 | navigation/PaginationControls |
| 11 | 反馈 · 页面状态 | Progress、Spinner、Loading、Empty 插槽、Alert | feedback/Status |
| 12 | 浮层 · 提示与气泡 | Tooltip、Popover 自定义内容/嵌套、颜色面板组合 | overlays/PopoverControls |
| 13 | 浮层 · 消息与弹窗 | Message API/图标/三条上限/合并、居中可拖动 Dialog、ConfirmDialog | overlays/OverlayControls |
| 14 | 组合 · 工作空间 | 本地工作空间设置、实时预览、参数输入和联动 | composition/Workspace |
| 15 | 数据 · 表格 | 360 条稳定键记录、无选择/单选/多选、加权自动列/最小最大宽度、Tag/Button 单元格、筛选/工具栏/固定 Pagination | data/TableControls |

每个页面头文件只拥有该页示例状态；不依赖 DemoState 或其他页面状态。`DemoMenu.*` 组合这些状态并用静态目录分发页面与 overlay，不承载控件示例。目录项同时声明名称、描述、图标、绘制和可选 overlay；`DemoPage` 提供有名索引，编译期核对顺序。产品 Menu 的 Page.icon 由调用方提供，库内不再根据演示页下标选择图标。

`examples/component-demo/DemoCards.*` 只负责演示卡片的响应式排列。Card 的 header/footer 固定、body 独立滚动；纯测量不重放内容。组件自身的完整演示集中在对应分类；其他页面可以为说明组合而使用它。工作空间保留为组合示例，不充当基础组件目录。

Table 页填满有界页面，组件演示仅此页设置 `MenuOptions.pageScroll=false`。只有表格正文纵向滚动，表头横向同步，筛选区、工具栏和分页页脚固定。自动列按权重分配剩余宽度并遵守最小/最大值，放不下时横向溢出。本页全选保留跨页稳定键；筛选、切片及操作请求由调用方管理。插槽用纯测量避免自然高度的一帧收敛，每帧最多一次且不执行业务。客户组合见[Table 配方](../products/VioletUI/samples/recipes/Table.h)与[表格指南](../products/VioletUI/docs/Table.md)；嵌入有界 Tabs 时设置 `TabsOptions.bodyScroll=false`。

自动运行配置每页 24 帧，16 页共 384 帧。时长从 C++ 目录数量计算，CTest 不重复写页数；显式 `--frames=` 可覆盖。检查包括逐页启动/绘制、正文滚动以覆盖首屏以下的卡片插槽、菜单缩窄/恢复、消息及嵌套弹窗路径，不代替所有组件的人工视觉检查。当前目录数量不代表新增 Table 已完成验证；鼠标/键盘/DPI 回归和实际人工范围见 Validation.md。

## 第二套样式验证

SlateUI.Demo.Dx11 是独立浅色两页架构验证，包含独立 Button/Input/Select/Card/Menu。它复用宿主与公共机制，不依赖 VioletUI，也不是完整的第二套组件库。

## 卡片排列与页面回归

外层页面目录继续按行排列；内容容器页内的通用 Grid 混排演示可显式切换最短列瀑布流，不改变其他页面的默认排列。

同一布局分组的卡片集中提交给一次 Cards，按源码顺序从左到右、从上到下排布；两列最小内容宽度为 600 LU 加主题间距，不足时整组恢复单列。奇数可见项的最后一张留在左侧，隐藏卡片不留空位；不使用瀑布流。下一行的起点由上一行最大卡片底边加一次主题间距确定。工作空间保留由分隔线和操作区分开的常规/参数两组；分页页保留最上方的通栏组合示例，其余卡片统一排版。表单示例把配置作用域组合在卡片内容内，校验示例保持独立交互语义，同时共享页面排列。

VioletUI.Demo.Content 仅为内部演示内容库，供四个后端和 DemoLayout 回归复用，不是产品库的依赖。当前目录为 16 页；DemoLayout 使用真实菜单子窗口几何检查单双列、行间距、小数间距、滚动、隐藏项、工作空间标签切换和 96/120/144/192/96 DPI 往返，Table 作为独立填充页处理。实际通过范围以 Validation.md 为准，不能以目录扩充替代真实跨屏与逐像素视觉验收。
