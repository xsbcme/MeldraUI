# 公共盒模型与嵌套布局

**中文** | [English](Box-Model.en.md)

状态：2026-12-01，VioletUI 0.12.0 / SlateUI 0.3.0 已接入。此契约属于引擎中立的 shared/Layout；各独立风格产品复用几何，分别实现视觉。

## 单一几何来源

```text
margin box：父级为这个节点分配的完整占位
└─ border box：组件外框，width/height/min/max 的尺寸基准
   └─ padding box：边框内侧
      └─ content box：扣除内边距后，供后代布局使用
```

BoxModel.h 提供 Size/Rect/Insets、BoxModel 和 BoxRects；Layout.h 直接引用这些类型，没有复制第二份定义。BoxModel 只包含 margin/border/padding；颜色、圆角、阴影、纹理和动效仍归产品 Theme 与组件。Insets::Uniform 可表达四边相等的值，四边不相等时直接使用聚合字段。

Spec.box 保存输入，Node.box 保存本次 Arrange 的四层矩形。没有旧 rect 与新矩形的双份存储，也没有旧 padding 的兼容映射。ResolveBox 接收 margin box，依次得到 border/padding/content；Inset 是同一个饱和矩形内缩算法。原点和各层尺寸均为 LU。

## 尺寸和约束

- width/height/min/max 描述 border box；margin 另计。固定宽度 100、左右 border 各 1、左右 padding 各 12，得到内容宽度 74；左右 margin 各 8 时，对父级占用 116。
- preferred 和叶节点 measure 返回内容自然尺寸。Auto 添加 border/padding 后应用尺寸约束，再添加 margin。组件本身作为不透明叶节点时，preferred 直接使用组件完整测量尺寸，叶节点不再重复添加组件内部 padding；额外留白或装饰使用外层 Box。
- Measure 的 availableWidth 和返回尺寸都包含 margin；叶节点 measure 收到实际用于测量的内容宽度。纯测量可在伸缩/换行时多次运行，禁止调用控件、业务回调或写状态。
- Arrange 接收已经分配好的 margin box。父级伸缩仅分配 border 尺寸，margin 不参与 grow/shrink；min/max 也不包含 margin。保持最小尺寸而不能放下时报告 overflow。
- Row 换行、交叉轴对齐、Stretch、Justify 都计算 margin 占位。边框和 padding 不从另一套原生 Available 再扣一次。
- gap 只影响可见直接子项之间；margin 是节点的额外外留白，padding 是内部留白；三者分别计入。没有外边距折叠、负边距、自动边距、百分比或 CSS 字符串解析。
- 隐藏节点不占尺寸和 gap，Arrange 清空整棵隐藏子树的四层矩形及 overflow。
- 边距/边框超过外框时，内容区域饱和为零，原点保持在上一级盒内，Arrange 标记 overflow；不产生负尺寸或偷偷放大内容。
- 叶节点不能持有 children；Row/Column/Box 不接受叶节点 measure。Box 包装一个子布局，可把 Row/Column 作为其子节点自由嵌套。

根的 Arrange bounds 是调用方已经分配的最终矩形；根尺寸应由父级或调用方约束。overflow 表达布局几何放不下，不代替 ScrollArea 的实际内容/滚动范围。

## 组合入口

Row(children, spec)、Column(children, spec)、Box(child, spec) 只是构造本帧 Node 值，允许直接继续编辑 spec 或 children。没有父对象注册、持久 DOM、控件继承树或全局布局上下文。

下面组合一个有外留白、边框占位和内留白的按钮行；代码在 FrameScope 和产品 StyleScope/菜单内容作用域内使用：

```cpp
namespace l = meldra::layout;
const auto &theme = ui.GetTheme();
l::Node button;
button.preferred = violet_ui::MeasureButton(ui, "Action").preferred;
button.spec.width = l::Dimension::Fixed(120);
button.spec.height.shrink = 0;

auto root = l::Box(
    l::Row({button, button}, {.gap = theme.spacing.sm, .wrap = true}),
    {.box = {.margin = l::Insets::Uniform(theme.spacing.xxs),
             .border = l::Insets::Uniform(theme.border.width),
             .padding = l::Insets::Uniform(theme.spacing.md)}});
const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
l::Arrange(root, {0, 0, width, l::Measure(root, width).height});

// 纯盒模型不画表面；如需边框/背景，产品按 root.box 绘制。
violet_ui::DrawLayout(ui, root, [&](size_t, const l::Rect &, meldra::Vec2) {
    violet_ui::DrawLayout(ui, root.children[0],
        [&](size_t index, const l::Rect &area, meldra::Vec2) {
            violet_ui::Button(ui, index == 0 ? "first" : "second", "Action", area.width);
        }, l::LayoutAnchor::Border);
});
```

## 绘制锚点、命中与裁剪

DrawLayout 默认将当前游标对应到 root.box.margin。每个可见直接子项的回调只执行一次，游标位于该子项的 border box，回调收到边框盒 LU 矩形与像素尺寸。最终仅为根外占位保留一次流空间。隐藏根不执行回调、不占位。

在子回调里递归绘制同一个已定位的子节点时，显式使用 LayoutAnchor::Border：父级已经把游标放到它的边框，不能再次加入它自己的 margin。新建一个局部独立布局时保持默认 Margin。通过明确参数传递锚点，没有根据全局调用栈猜测父级的隐式行为。

原生按钮/输入等从 border box 提交自身命中；margin 仅占布局空间，不自动扩大命中。普通 Box 不提交透明交互项、不创建原生窗口、不抢焦点，也不自动建立裁剪。需要裁剪/滚动时，在分配的区域组合 ChildContainer、ScrollArea 或 Scrollbar；需要移动/调整大小时组合外层 Container，而非让每个布局节点持有输入状态。

DrawLayout 不缩放保存的 Node；LU 到当前绘制像素只通过 ScaleContext 转换一次。父裁剪与实际控件的原生输入裁剪继续生效。布局测量、几何输出与控件真实绘制分别负责，不通过执行内容两遍测量。

## 已迁移组件

- VioletUI Card：主题 padding 解析为一个 BoxModel，按卡片实际边框尺寸排布 header/body/footer；头尾固定、正文滚动。原生 padding 只用于建立相同内容范围与裁剪，布局不再把已扣 padding 的 Available 当作外框。自然页脚的一帧收敛约定保留。
- SlateUI Card：使用同一 ResolveBox 计算内容范围，修正标题/分隔线宽度及正文剩余高度，固定外壳不滚动。
- VioletUI Dialog：实际显示的边框厚度计入盒模型，padding 从其内侧开始；纯容器无表面时不保留产品边框。正文不足时保持零分配，不让原生零尺寸 fill 跨过固定头尾。
- FormItem：使用 Column + 字段行 + 带左 margin 的说明文本组合，不再手工重复移动光标和计算最后占位。字段的可选纯 measure 与真实内容仍各按原契约调用。
- 其他布局使用方和示例：统一迁移到 Spec.box.padding / Node.box.border；已有嵌套提交显式声明 Border 锚点。布局页新增 margin/border/padding 与加权伸展的可操作预览。

## 从旧布局 API 迁移

| 旧入口 | 当前入口 |
|---|---|
| node.spec.padding | node.spec.box.padding |
| node.rect | node.box.border |
| 单一已排布矩形 | node.box.margin / border / padding / content |
| 嵌套 DrawLayout 默认调用 | 已定位子节点显式传 LayoutAnchor::Border |

不保留兼容字段、重复布局引擎或旧计算分支。完整组件仍由各产品持有；共享盒模型不会限制产品的圆角、轮廓、装饰、交互或页面组合。
