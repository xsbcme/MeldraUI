# 标签页与滚动

**中文** | [English](Tabs.en.md)

Tabs 使用调用方的 `int selected` 与同步借用的 TabPane 列表。每项 value、id 必须唯一，id 与显示文案分离。
只有选中项的内容插槽会在可见分配中执行一次；未知值保留且不绘制正文。返回 true 仅表示本帧用户改变了选项。

标签始终保持单行，宽度不足时在左右两侧显示箭头。到达边缘的箭头禁用；空间恢复后自动隐藏箭头。
箭头每次移动约可视宽度的 80%，只浏览标题，不切换页面。选中项变化、容器宽度变化、文字或主题引起尺寸变化、组件重新出现时，自动将激活标签移入可视区域。
手动浏览的位置会保留，直到这些变化发生。单个标签宽于视口时保留可读字号并显示其起始部分。
键盘沿用原生焦点导航，聚焦标签自动移入视口，Enter/Space 激活；禁用项跳过，祖先禁用同时作用于箭头、标签和正文。
滚动目标在原生子区域开始时应用；初次出现、切换或键盘聚焦后的调整最迟在下一帧收敛。

| 参数 | 默认值 | 语义 |
|---|---|---|
| TabsOptions.disabled | false | 禁用整组标签、箭头和当前正文；祖先禁用优先。 |
| TabsOptions.height | nullopt | 未设置时正文按自然高度参与父布局，随父区域滚动。 |
| TabsOptions.bodyScroll | true | 有界正文是否由 Tabs 滚动；false 提供固定裁剪分配，适合内部自行滚动的 Table。自然高度模式不使用此选项。 |
| height = 0.f | — | 填满父区域当前剩余高度，标签栏固定，正文独立滚动。 |
| height > 0 | — | 总高度，单位 LU，包含标签栏、主题间距和正文；最大 100000。 |
| MenuOptions.pageScroll | true | false 时菜单提供固定页面分配，由页面组件管理滚动。 |

固定标签栏需要父区域有确定高度且不滚动，否则整个 Tabs 仍会跟随外层移动。在菜单中使用：

```cpp
violet_ui::DrawMenu(ui, "menu", pages, menuState, display,
    [&](violet_ui::Context &context, int page) {
        violet_ui::Tabs(context, "tabs", panes, selected, {.height = 0.f});
    }, {.pageScroll = false});
```

在 Card 中使用 `CardOptions.bodyScroll=false`，并在正文插槽提交 `Tabs(..., {.height=0.f})`。
Table 等组件自行管理正文滚动时使用 `Tabs(..., {.height=0.f, .bodyScroll=false})`，避免在表格外增加滚动区。
过小分配不能容纳正文时，不创建零高原生滚动区域，也不执行正文插槽。各标签正文保留自己的滚动位置。
标签栏与正文的裁剪和命中由真实子区域负责，不通过覆盖层模拟固定标题。

几何与颜色继承产品 Theme：`components.tabs` 的 gap、radius、padding、indicatorWidth、contentGap，以及按钮测量、图标和交互反馈。
尺寸使用 LU，系统 DPI 换算一次。selected 和业务值归调用方；滚动位置与短期交互记录归所属 Context，稳定 ID 隔离不同实例。

可编译组合：[Tabs.h](../samples/recipes/Tabs.h)、[Menu.h](../samples/recipes/Menu.h)。完整声明：[导航 API](api/navigation.md)、[容器 API](api/containers.md)。
