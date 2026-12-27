# Layout

**中文** | [English](README.en.md)


公开目标：`MeldraUI.Layout`。纯 C++20 几何计算，仅依赖标准库；不读取窗口、输入、Theme 或 UI 会话。

## 能力与入口

| 入口 | 用途 |
|---|---|
| `meldra/layout/Layout.h` | Node、Spec、Row/Column/Box、Spacer、Measure/Arrange |
| `meldra/layout/BoxModel.h` | Size、Rect、Insets、BoxModel、BoxRects |
| `meldra/layout/Grid.h` | 纯 Row/Column 组合的响应式网格与最短列瀑布流、原项索引映射 |
| `Dimension` / `Fixed` / `Fill` | Auto 是默认 sizing；Fixed 固定边框盒；Fill 按权重分剩余空间 |
| `Spec` | 宽高与 min/max/shrink、gap、wrap、align/alignSelf、justify |
| `Node.box` | 测量/安排后的 margin、border、padding、content 四层矩形 |

没有 `Dimension::Auto()` 函数；默认构造的 Dimension 使用 Auto。布局结果不自动绘制，不生成可点击控件、裁剪或滚动条。

## 接入与嵌套

在工作区或源码包根已经定义目标后：

```cmake
target_link_libraries(MyApplication PRIVATE MeldraUI.Layout)
```

```cpp
#include <meldra/layout/Layout.h>

namespace l = meldra::layout;
l::Node MakeLayout(float availableWidthLU)
{
    l::Node field;
    field.preferred = {160, 32};
    field.spec.width = l::Dimension::Fill(1, 120);
    l::Node action;
    action.preferred = {96, 32};
    action.spec.width = l::Dimension::Fixed(96);
    action.spec.width.shrink = 0;
    auto row = l::Row({field, action}, {
        .box = {.padding = l::Insets::Uniform(12)},
        .gap = 8, .wrap = true});
    const auto required = l::Measure(row, availableWidthLU);
    l::Arrange(row, {0, 0, availableWidthLU, required.height});
    return row;
}
```

这是可直接放进客户 `.cpp` 的纯布局函数：输入和结果均为 LU。可把 Row 放进 Column、用 Box 包裹任意子树；使用 `Spacer(length, horizontal)` 固定占位、`FlexibleSpacer(weight, horizontal)` 分配余量。不要用空白字符串假装间距。

`Measure` 接收可用外占位宽度，返回含 margin 的所需外占位；`Arrange` 接收 margin box 分配矩形并写回各 Node.box。固定 width/height 与 min/max 描述 border-box；preferred 与叶子 measure 描述 content。margin 非负且不折叠；gap 只插在可见直接子项之间。

## 将布局结果用于组件

布局不规定节点如何映射到内容。产品的 DrawLayout 适配器负责将矩形交给绘制回调；用实际矩形宽度绘制控件，不能再次扣相同 padding。根通常按 Margin 锚定，递归提交已定位子树使用 Border 锚定，详见[盒模型](../../docs/Box-Model.md)。需要滚动/裁剪时组合 UiRuntime，不让 Layout 处理输入。

节点可按帧构建或由调用方复用；不要跨帧保存临时 children 地址。单次 Measure 或 Arrange 内，相同节点与实际内容宽度的纯测量结果会复用；不同宽度仍独立测量。缓存随本次操作销毁，不写入 Node、不跨帧保存，下一次操作会重新读取内容与约束。`measure(width)` 是叶子纯测量，可多次调用；不能绘制控件、改业务值或发请求。真实交互插槽只提交一次。

## 响应式网格

`Grid(items, availableWidth, options)` 返回已安排自然高度的 GridLayout。options 支持 minimumColumnWidth、maximumColumns（零不限）、gap、mode 和标准 BoxModel。
Rows 模式让同一行的自动高度项等高、末行靠左，显式高度与 min/max 仍保留；Masonry 按原项顺序放入最短列、并列选左。隐藏项不测量、不占位。
`root.children` 为行或列，`indices[group][cell]` 对应原始项下标；沿树递归 DrawLayout 时使用 Border 锚点。
Grid 控制单元宽度，保留盒模型与 min/max；宽度/内容改变后重建，测量回调保持纯粹，不持有 UI 或业务状态。
最短列选择、自然高度测量与最终排布共用一次内部测量上下文；移动子树时转移根节点的测量身份，子孙地址保持稳定。同一节点、相同实际内容宽度只测量一次，不跨帧缓存。不同宽度仍分别测量。

## 溢出与验证

`wrap=true` 允许重排；最小尺寸优先，无法容纳时检查 `root.overflow`，由外层选择滚动或其他布局。隐藏子树不占位。边框厚度只是几何，不自动画线。

在启用测试的完整工作区执行：

```powershell
ctest --preset release -R '^Layout\.(Geometry|BoxModel|Grid)$'
```

覆盖嵌套、弹性分配、盒模型、隐藏节点、真实溢出与小数精度恰好放下的换行边界。目录不作为独立 CMake 根；从工作区/源码包构建。更多见[架构](../../docs/Architecture.md)。
