# Card 尺寸与通用网格布局

**中文** | [English](Cards.en.md)

Card 在 DrawMenu 或 StyleScope 内使用。完整代码见 [CardLayouts.h](../samples/recipes/CardLayouts.h)，交互演示位于“布局 · 内容容器”。

## 同一 Card 的尺寸参数

自然高度是尺寸规则。`Card(ui, id, slots, options)` 的 options.width/height 直接使用公共 `meldra::layout::Dimension`，没有独立的自然高度卡片组件。

| 参数 | 默认值与行为 |
|---|---|
| width | `Dimension::Fill()`，使用当前位置可用宽度；也可设 Fixed 或 min/max |
| height | 默认 Auto，按实际宽度测量自然高度；Fixed(h) 固定边框盒高度；Fill() 填满当前位置剩余高度 |
| min/max | 与公共盒模型一致，约束边框盒；Auto 保留自然占位，不自动挤入父级 |
| bodyScroll | 默认 true，头尾固定，仅正文在溢出时滚动；false 时正文裁剪，由祖先或正文组件负责滚动 |
| footerHeight | 可选的整个页脚块高度，含分隔线；显式值优先，通常无需设置 |

默认构造的 Dimension 就是 Auto。父容器有界时可选 Fixed/Fill，或在外层组合 Scrollbar 容纳 Auto 的总高度。

```cpp
namespace l = meldra::layout;
violet_ui::CardSlots slots{
    .body = [&] {
        const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
        violet_ui::Text(ui, description, {.layout = violet_ui::TextLayout::Wrap,
            .width = width, .widthMode = violet_ui::TextWidthMode::Fixed});
    },
    .measureBody = [&](float width) {
        return violet_ui::MeasureText(ui, description,
            {.layout = violet_ui::TextLayout::Wrap, .width = width,
             .widthMode = violet_ui::TextWidthMode::Fixed}).preferred.height;
    }};
violet_ui::Card(ui, "description", slots,
    {.width = l::Dimension::Fill(), .height = {l::Sizing::Auto}});
// 固定高度：.height = l::Dimension::Fixed(240)
// 填满剩余空间：.height = l::Dimension::Fill()
```

CardSlots 保留原来的 header/body/footer 绘制插槽，新增可选 measureHeader/measureBody/measureFooter。Auto 高度及 MeasureCard 要求所有现有区域的纯测量；显式 footerHeight 可以代替 measureFooter。Fixed/Fill 仍接受没有测量的绘制插槽，也可逐区补充测量。
测量接收实际内容宽度，只返回内容高度 LU；不计 Card 的内边距、分隔线、区间间距或轨道，不提交控件、不修改业务状态。绘制从当前 AvailablePx 读取同一内容宽度，并保持相同字体与换行配置。测量可能重复；绘制每帧最多一次，完全裁剪时可以跳过。

`MeasureCard(ui, allocatedWidth, slots, options)` 返回完整的自然边框盒。它不读光标或父级空间、不写缓存，也不应用 options.width/height：已分配宽度由参数给出，最终高度约束由父布局或 Card 尺寸参数决定。
原生子区域宽度按实际像素分配测量，自然高度向上取整，避免小数宽度跨越换行阈值时首帧裁切。正文测量已避开默认滚动条轨道，使用方不再重复扣除。

父布局已经给出矩形时继续用 `Card(ui, id, sizeLU, slots, options)`；显式 sizeLU 覆盖 options.width/height，内部仍使用同一布局和绘制实现。零宽保持零宽，不解释成填满；低于原生最小尺寸的正文不创建子窗口。
旧标题重载保留。Fixed/Fill 中未提供 measureFooter/footerHeight 的页脚仍从上一帧缓存收敛，首帧预留零；有测量即可首帧分配。插槽、字符串视图与测量回调均仅同步借用。

## 通用 Grid 与瀑布流

`meldra/layout/Grid.h` 属于 shared/Layout，和 Row、Column、Box 一样只做纯测量与矩形分配，不绘制外观、不读取 Theme、不持有 ID、输入、滚动或业务状态。

`Grid(nodes, availableWidth, options)` 返回已按自然高度测量并排布的 GridLayout。任意组件、普通文字或嵌套布局都能作为 Node 参与。

| 选项 | 行为 |
|---|---|
| minimumColumnWidth=280 | 按实际内容宽度选择列数；不足一列时用实际宽度单列，不缩小字体 |
| maximumColumns=0 | 零为不限；正值限制最大列数 |
| gap=16 | 普通 LU 几何值；零关闭间隔，仅作用于相邻项；调用方可传主题间距 |
| mode=Rows | 按源顺序分行，自动高度项在各自行内等高；末行靠左，显式高度和 min/max 仍保留 |
| mode=Masonry | 按源顺序逐项分配至当前最短列，等高取最左列，保留各项自然高度 |
| box | 标准 margin/border/padding；availableWidth 含外边距，只扣一次 |

```cpp
std::vector<l::Node> items(2);
items[0].measure = [&](float width) { return violet_ui::MeasureCard(ui, width, slots); };
items[1].measure = [&](float width) {
    return violet_ui::MeasureText(ui, plainText,
        {.layout = violet_ui::TextLayout::Wrap, .width = width,
         .widthMode = violet_ui::TextWidthMode::Fixed}).preferred;
};
auto grid = l::Grid(std::move(items), allocatedWidth,
    {.minimumColumnWidth = 240, .gap = 16, .mode = l::GridMode::Masonry});
```

root.children 为行或列，indices[group][cell] 对应原始项目索引。通过 DrawLayout 递归提交，已经定位的子树使用 Border 锚点；根据索引调用任意内容，Card 接收分配后的显式矩形。示例直接混排 Card 与普通文字。
隐藏项不测量、不占位；调用方按映射跳过绘制并负责稳定 ID。分组后的绘制顺序按行/列遍历；瀑布流可能形成按列的键盘导航顺序，最短列分配不代表业务排序。
宽度或内容变化后重建布局；不保存临时 Node 地址。Grid 自身不滚动，外层负责高度约束、裁剪与滚动。最小尺寸不足时保留约束，并通过 root.overflow 报告溢出。
