# Pagination / 分页

**中文** | [English](Pagination.en.md)

入口为 `violet_ui/components/Pagination.h`。这是产品组合组件，视觉和样式留在 VioletUI；公共 Layout 负责排版，UiCore 不保存页码、数据或分页策略。组件组织参考 Element Plus Pagination 的 total / sizes / prev / pager / next / jumper，不承诺完整兼容第三方 API。

## 基础用法

```cpp
#include <violet_ui/components/Pagination.h>

violet_ui::PaginationState pagination; // 调用方跨帧持有，默认第一页，每页 10 条。

// 在 DrawMenu 页面或独立 StyleScope 中逐帧调用。
const auto result = violet_ui::Pagination(ui, "records", total, pagination);
if (result.Changed()) {
    // 调用方刷新本地列表或发起自己的请求；组件不执行数据获取。
}
const auto range = violet_ui::GetPaginationInfo(total, pagination);
// range.firstItem / lastItem 是从 1 开始的闭区间；空数据都为 0。
```

`currentPage` 从 1 开始，`pageSize` 必须为正，`total` 支持 0 到 `INT_MAX`。GetPaginationInfo 是无 ImGui 依赖的纯计算入口，返回有效页码、页数及范围，不修改传入值。总数为 0 时 pageCount=1，保留不可操作的第一页，前后翻页与跳页禁用。

绘制前将越界 currentPage 限制到有效范围；总数减少时收敛到最后一页。即使 disabled 或 hideOnSinglePage 生效，数据规范化仍执行，并通过 currentPageChanged 报告一次。非法 total/pageSize/Options/ID 在修改调用方值之前拒绝。

返回值提供 currentPageChanged / pageSizeChanged，只有调用方值实际变化才为 true；Changed() 是二者的并集。不保存业务回调、第二份页码、异步状态或组件注册表。外部修改 pageSize 时按当前页码规范化；用户从条数列表选择另一项时同时回到第一页。当前 pageSize 不在候选项中时仍按原值展示，不自动改为首项。

## 组合与交互

```cpp
constexpr violet_ui::PaginationPart layout[]{
    violet_ui::PaginationPart::Total,
    violet_ui::PaginationPart::Sizes,
    violet_ui::PaginationPart::Previous,
    violet_ui::PaginationPart::Pager,
    violet_ui::PaginationPart::Next,
    violet_ui::PaginationPart::Jumper
};
constexpr int sizes[]{10, 20, 50, 100};
violet_ui::Pagination(ui, "records", total, pagination, 0, {
    .layout = layout, .pageSizes = sizes, .pagerCount = 7,
    .background = true
});
```

- layout 是本次调用借用的有序部件列表，每种部件至多一次；默认 Previous / Pager / Next。空列表不提交控件或占位。无需用字符串解析布局。
- Total 展示总条数。Sizes 组合既有 Popover / Button，默认候选为 10/20/50/100；候选必须为正且不重复，启用 Sizes 时不能为空。只在打开时绘制候选项，长列表由既有 Popover 的高度约束和滚动处理。
- Previous / Next 在首页/末页禁用。Pager 始终保留当前页与首末页，大量页码使用省略号；悬停或键盘聚焦省略号可见双箭头，激活后按当前窗口容量减二的步长快速翻页，目的页始终有效。
- pagerCount 为奇数 5..21，表示包含省略号的最大页码按钮数。与部分前端库仅计算数字按钮的含义不同。完整行放不下时直接自动切换为简约分页，不逐级折叠页码或换行；计算和控件数量不随总页数增长。
- Jumper 组合 Text / InputNumber，按 Enter 提交完整整数；合法越界数值限制到有效页码，无效或溢出文本保留原值。Esc 或未按 Enter 就离开输入框不翻页。原生文本编辑持有临时输入文本，不向调用方分页状态增加草稿。
- disabled 作用于全部交互，祖先 Form/宿主禁用优先。按钮和条数浮层复用原生鼠标、键盘与焦点；不实现第二套输入。
- background 控制普通页码和前后按钮的底色，当前页使用主题强调填充。hideOnSinglePage 在零条或仅一页时隐藏全部部件，无占位。

## 布局与主题

width 为 LU，绘制时 0 使用当前位置可用宽度。MeasurePagination 的 width 必须显式传入，0 只表示零可用宽度；测量不读游标、不修改值、不提交控件。测量和绘制共用同一布局构建过程，通过公共不换行 Row 与 gap 排版。根据当前字体、主题、页码和所有已配置部件的实际自然宽度判断：完整行放不下且布局含 Pager 时，自动改为单行“上一页 · 当前页 / 总页数 · 下一页”，隐藏 Total / Sizes / Jumper，宽度恢复后自动还原完整组合。只保留原布局已有的 Previous / Pager / Next 及其顺序，不增加未配置的导航按钮；不含 Pager 的自定义布局保持原部件单行展示。切换不修改页码或每页条数、不报告数据变化，不改变前后按钮身份与禁用边界。简约形式也放不下的极小区域保留字号和命中尺寸，由父容器裁剪/滚动，不压缩字体。

`Theme.components.pagination` 提供 itemSize / gap / radius / paddingX / jumperWidth，默认继承 button.height、spacing.xs、control.radius、control.paddingX 和 64 LU。itemSize / jumperWidth 为正；最终高度优先容纳文字。Options.gap=-1 继承主题，0 明确取消间距。页码填充、文字、悬停、按下和聚焦复用产品语义色与线宽；禁用/宿主 Alpha 各应用一次，系统 DPI 统一换算一次。条数候选 Button 和 Popover 各自继承原有主题。

每个实例通过 Context 与稳定 ID 隔离；页面文案、总数或页码变化不改变按钮身份。组件不依赖 Menu、渲染器、平台、列表组件或图片/图标字体。演示页为“导航 · 分页”（--page=10），包括列表联动、完整组合、禁用、窗口容量、自动简约及恢复、空数据和单页隐藏。

参考：Element Plus 官方仓库 `docs/en-US/component/pagination.md` 的组件组织和常用交互，非源码复制。
