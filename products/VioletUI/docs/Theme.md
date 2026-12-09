# VioletUI 样式配置

**中文** | [English](Theme.en.md)

样式属于 VioletUI 产品，公开配置在 include/violet_ui/Theme.h。无需修改各个控件实现；基础色板、间距、字体、圆角、边框、动效和组件尺寸由同一个 Context 配置。渲染器与客户业务数据不参与主题解析。

## 最小用法

```cpp
#include <violet_ui/Context.h>
#include <violet_ui/Style.h>

// Runtime 先于产品创建，fontHandle 可来自 runtime.AddFont。
meldra::Runtime runtime;
violet_ui::Context ui(runtime); // 可选传入 runtime.AddFont 返回的 FontHandle。
auto theme = ui.GetTheme();
theme.palette.primary = meldra::Rgba8(65, 195, 165, 255);
theme.spacing.sm = 10;
theme.radii.xs = 5;
theme.typography.body = 16;
theme.components.control.height = 30.f;
theme.components.button.height = 34.f;
ui.SetTheme(theme);

// 之后照常 DrawMenu，或在 StyleScope 中绘制独立组件。
// DrawMenu 自己建立 StyleScope；不要为了它额外套一层作用域。
```

GetTheme 返回只读引用。配置按值复制进实例，随后修改调用方副本不会影响界面。SetTheme 只能在本实例 StyleScope 之外调用；若通过页面控件编辑配置，在整个 DrawMenu 返回后统一应用，下一帧显示新配置。示例的“样式标准”页展示这一方式。

## 基础、语义与组件变量

| 配置 | 用途 |
|---|---|
| palette | 主色、外壳、背景、卡片、控件、边框、正文/次要文字、状态色 |
| spacing | xxs=4、xs=6、sm=8、md=12、lg=16、xl=24 LU |
| typography | body=15、small=12、title=22、brand=32 LU 字号 |
| radii | xs=3、sm=4、md=6、lg=12、xl=14 LU |
| border | 普通边框、聚焦描边、图标描边宽度 |
| state / motion | 禁用透明度、反馈动画响应速率 |
| colors | 可选的语义颜色覆盖；未覆盖时自动推导 |
| components | 各组件可选的几何覆盖；未覆盖时继承产品默认值 |

palette.primary 是强调主色；colors.primary 是强调按钮等使用的深色填充，两者职责不同。悬停、按下、导航和滚动条默认随主色推导。colors.focus 可单独指定键盘聚焦色。颜色为未乘宿主 Alpha 的 packed RGBA；不要提前乘禁用透明度。

```cpp
auto theme = ui.GetTheme();
theme.components.card.padding = 20.f;
theme.components.form.itemGap = 10.f;
theme.components.slider.trackHeight = 4.f;
theme.components.button.radius = 0.f; // 仅按钮使用直角。
theme.colors.primary = meldra::Rgba8(40, 105, 85, 255); // 固定强调填充，覆盖自动推导。
ui.SetTheme(theme);

// 恢复继承，而非写回一份旧的计算结果。
theme.components.button.radius.reset();
theme.colors.primary.reset();
ui.SetTheme(theme);
```

按钮默认圆角继承 control.radius，再继承 radii.xs。卡片使用 radii.md，导航使用 radii.lg；改变一个档位只影响引用该档位的组件。不会按一个参数等比拉伸所有间距、字号或菜单结构。

组件实例的 Options 优先。例如 FormOptions.itemGap=0 取消当前表单间距，-1 使用主题；选择组 gap 与 Popover.padding 同样使用 -1 继承。滚动条的显式颜色覆盖也优先于主题，公共默认几何仍统一为 4 LU。尺寸检测、布局计算和公共滚动机制不拥有 VioletUI 配色。

菜单首选尺寸只用于初始化或调用方 Placement.Reset；更换配置不覆盖用户已经移动和调整的尺寸。Card 的页脚测量缓存会在更换主题时失效，自然页脚仍允许一帧适配；回调不重复执行。

## 限制与验证

所有主题尺寸为逻辑值，系统 DPI 自动换算。字号与最小可读内容优先，组件高度过小时不会通过缩小字体满足它。Theme 不加载字体、不管理 GPU 资源、不改变渲染器或宿主帧循环。

非法的非有限/负维度、零字号、零棋盘格步长、不一致的最小/首选宽度、无法容纳的开关部件等会在 SetTheme 时拒绝，旧主题保持可用。圆角、间距、边框和聚焦线可为 0；motion.response=0 关闭反馈缓动。

这是同一套 VioletUI 组件的参数化配置。不同绘制结构的新风格仍通过独立产品实现。完整工作区约定见[样式规范](../../../docs/Style-Standards.md)；本产品默认包同时带入该规范及本说明。

消息和弹窗使用同一体系：components.message 提供 width/padding/gap/inset/radius/iconSize/iconGap；components.dialog 提供 padding/headerHeight/footerHeight/radius/sectionGap；colors.messageSurface/dialogSurface/dialogBackdrop 可覆盖语义颜色。DialogOptions 中 padding/headerHeight/footerHeight 的 -1 表示继承，0 为显式零值。消息语义色来自 accent/success/warning/error，不维护第二套产品色板。message.iconSize=0 隐藏图标且不留空位，iconGap=0 仅移除图文间距，线宽继承 border.iconWidth。

components.closeButton 提供 size/glyphSize/radius；命中尺寸与图标尺寸为正值，图标不能超过命中区域。线宽继承 border.iconWidth，悬停/按下/聚焦/禁用继承统一语义。DialogActions 直接复用 Button 的尺寸、颜色与 control.itemGap；ConfirmDialog 继承 Dialog/Text/DialogActions，不另建重复的样式配置。

components.pagination 提供 itemSize/gap/radius/paddingX/jumperWidth，默认分别继承 button.height、spacing.xs、control.radius、control.paddingX 和 64 LU。itemSize、jumperWidth 为正；实际命中区优先容纳文字。gap/radius/paddingX 可为 0，实例 PaginationOptions.gap=-1 继承、0 取消间距。颜色复用 selected/selectedHovered/selectedPressed、text/onPrimary、hovered/pressed/focus 等语义，不维护独立色板。Sizes 中 Popover/Button 保留各自主题职责。


组件覆盖还包括 components.icon.size/buttonSize、components.spinner.size/stroke、components.feedback.padding/gap/radius；默认继承基础字号、按钮高度、图标线宽和间距圆角。colors.loadingBackdrop 默认继承卡片色并使用加载遮罩透明度。输入的 FieldStatus 复用 success/warning/error，与 FormItem 的边框和反馈文字一致；Default 继承当前字段作用域。

## 0.12.0：明确状态语义与消费范围

主按钮与值选中态分开：colors.primary 系列只影响主操作按钮；colors.selected 系列影响选择项、分段、分页和下拉选项，selectedBorder 也用于 ButtonOptions.selected 的描边。colors.textSelection 控制文字选区。它们未覆盖时各自由基础色板推导，因此改变 palette.primary 仍能联动；此前通过 colors.primary 改分页/分段的调用方应改用 colors.selected。

强调底色上的字使用 colors.onPrimary（默认 palette.onPrimary），与 Switch/Slider 的 knob 分离。头像背景/边框可用 colors.avatarSurface/avatarBorder 覆盖。Tag、Alert、Message 共享 colors.status 的 neutral/primary/success/warning/error 表面和边框；Alert 当前无描边，读取表面。消息的 surface 未覆盖时仍继承 messageSurface 派生。

```cpp
auto theme = ui.GetTheme();
theme.colors.selected = meldra::Rgba8(53, 73, 106);
theme.colors.textSelection = meldra::Rgba8(67, 85, 130);
theme.colors.status.success.surface = meldra::Rgba8(24, 63, 49);
theme.colors.status.success.border = meldra::Rgba8(62, 145, 106);
ui.SetTheme(theme);
// 取消某个覆盖时使用 reset()，不写回一份派生结果。
```

| 消费对象 | 实际样式来源 |
|---|---|
| Text | text/muted/accent/success/warning/error；TextOptions.size 对应 typography，默认 Inherit |
| Input / Textarea / InputNumber / Select | control 高度/内边距/圆角、element/frameHovered/frameActive、border/focus/FieldStatus、textSelection |
| Button / CloseButton / IconButton | 对应组件尺寸、普通/主按钮/选中语义、text/onPrimary、focus |
| Checkbox / Radio / Segmented / Pagination | choice/selection/pagination 尺寸、selected 系列与相应文字/标记 |
| Switch / Slider / ColorPicker | 对应几何、强调/交互/圆点；颜色值与 HSV 不是主题变量 |
| Tag / Badge / Avatar | tag/badge/avatar 几何、status / onPrimary / avatarSurface 与 avatarBorder |
| Progress / Spinner / Loading / Empty / Alert | progress/spinner/icon/feedback 几何、状态色、loadingBackdrop/status |
| Form / FormItem | form、control、FieldStatus，字段内部继承基础控件样式 |
| Tabs / Collapse / NavigationMenu | tabs/collapse/navigation 几何与各自语义、text/muted、focus |
| Menu / Card / Dialog / ConfirmDialog | menu/card/dialog 几何与表面；ConfirmDialog 组合 Dialog/Text/DialogActions，不重复存样式 |
| Tooltip / Popover / Dropdown | tooltip/popover 几何与表面；Dropdown 组合选项和 Popover |
| Message | message 几何、status 各类型表面/边框/图标文字，组合 CloseButton |
| Scrollbar | 公共统一几何；本产品 scrollbarTrack/Thumb/Hovered/Active 配色 |

字号等级可直接组合：

```cpp
violet_ui::Text(ui, "页面标题", {.size = violet_ui::TextSize::Title});
violet_ui::Text(ui, "辅助说明", {.tone = violet_ui::TextTone::Muted,
    .layout = violet_ui::TextLayout::Wrap, .size = violet_ui::TextSize::Small});
```

“设计 · 样式标准”（--page=0）提供全档位基础配置、组件可选覆盖/恢复继承、独立语义覆盖及实际控件预览；不是把所有组件变量复制成第二份配置表。所有尺寸保持 LU，系统 DPI 自动生效。

菜单品牌标识由本产品独立绘制，采用无底座的细线 V，左笔读取 muted、右笔读取 accent，线宽继承 border.iconWidth；不复用选中项底色或边框。components.menu.brandSize 默认继承 typography.brand（32 LU），brandSize=0 隐藏；brandTop 默认 30 LU，保持缩小后标识的视觉中心。移除失去消费者的 brandRadius；标识路径比例不作为样式变量。侧栏底部 footerText 使用 typography.small/muted 并固定在导航滚动区域外。
