# 组件核对清单

**中文** | [English](component-checklists.en.md)

只读受影响组件及所链 API。共同约定：LU 只换算一次、稳定 ID、状态由调用方持有、纯测量、内容只提交一次。新问题验证后更新 docs/usage.json 对应条目并重新生成，不手改此文件。

## 上下文、主题与公共辅助

| 组件 | 核对项 |
|---|---|
| [Context](api-foundation.md) | ☐ 绑定 Runtime；跨帧保存，UI 线程使用。 |
| [Style](api-foundation.md) | ☐ 独立控件需 StyleScope 和容器；退出恢复字体与样式。 |
| [Theme](api-foundation.md) | ☐ 复制 GetTheme 后修改；在所有本实例 StyleScope 外 SetTheme。 |
| [Version](api-foundation.md) | ☐ 核对实际包版本、头文件与链接库；更新技能不会更新 SDK。 |
| [Widgets](api-foundation.md) | ☐ 仅聚合基础控件；Table 等组合组件需显式包含头文件。 |
| [ControlSize](api-foundation.md) | ☐ minimum/preferred 是当前字体下的 LU；测量和绘制选项一致。 |
| [FieldStatus](api-foundation.md) | ☐ 只展示调用方校验结果，不执行校验。 |

## 基础展示与操作

| 组件 | 核对项 |
|---|---|
| [Text](api-basic.md) | ☐ 布局分配宽度用 Fixed（含零）；测量与绘制同字号、宽度、布局。 |
| [Icon](api-basic.md) | ☐ 核对实际 IconName；尺寸为 LU。 |
| [Button](api-basic.md) | ☐ 激活、selected、Primary 独立；width=0 为自然宽度，不是填满。 |
| [IconButton](api-basic.md) | ☐ 字形尺寸与命中区独立；说明文字另组合 Tooltip。 |
| [CloseButton](api-basic.md) | ☐ 返回关闭意图；显示状态由调用方更新。 |
| [Avatar](api-basic.md) | ☐ 只传所属 Runtime 的 ImageHandle，不传 GPU 地址。 |
| [Divider](api-basic.md) | ☐ 分隔线自带少量纵向 inset；避免重复补同一间距。 |
| [Tag](api-basic.md) | ☐ 只读单行；精确首帧对齐需测自然高度，不能猜文本行高。 |
| [Badge](api-basic.md) | ☐ content 只执行一次；布局已预留徽标外伸，勿重复补偿。 |

## 表单、输入与选择

| 组件 | 核对项 |
|---|---|
| [Input](api-forms.md) | ☐ 可写零结尾缓冲区；区分 changed/submitted/cleared；前缀图标不执行搜索。 |
| [Textarea](api-forms.md) | ☐ 可写零结尾缓冲区；测量使用实际宽度及相同选项。 |
| [InputNumber](api-forms.md) | ☐ commitOnEnter 决定公开值何时更新；整数边界和 step 必须为整数。 |
| [Keybind](api-forms.md) | ☐ 可空绑定由调用方持有；松开提交、Esc 取消；冲突与 Hold/Toggle 属于业务。 |
| [Switch](api-forms.md) | ☐ 跨帧保存 bool；返回值表示变化，不是当前开关值。 |
| [Slider](api-forms.md) | ☐ 连续拖动，无输入弹窗；最小 40 LU，低于 100 LU 隐藏数值徽标。 |
| [Checkbox](api-forms.md) | ☐ 调用方保存勾选值；勾选变化与表格行激活分开。 |
| [Radio](api-forms.md) | ☐ 同组选项共享一个选中值，ID 各自稳定唯一。 |
| [Segmented](api-forms.md) | ☐ 窄宽自动纵排；未知选中值不会自动改成第一项。 |
| [ColorPicker](api-forms.md) | ☐ 有限 0..1 RGBA；不自带弹窗；alpha=false 仅禁止 Alpha 编辑。 |
| [CheckboxGroup](api-forms.md) | ☐ 过滤隐藏的未知选中值保留；wrap/gap 需与测量一致。 |
| [RadioGroup](api-forms.md) | ☐ 选项值与 ID 稳定唯一；测量与绘制使用相同宽度和选项。 |
| [Form](api-forms.md) | ☐ 配置与禁用继承；不负责模型校验或业务提交。 |
| [FormItem](api-forms.md) | ☐ measure 与绘制同宽同配置；contentHeight 优先；测量不提交控件。 |
| [Select](api-forms.md) | ☐ optional<int> 表示空值；选项身份与文案分离，业务筛选另处理。 |
| [ColorRgba](api-forms.md) | ☐ 有限 0..1 浮点；非用户编辑不要主动量化。 |
| [ColorSwatch](api-forms.md) | ☐ 只展示颜色；编辑使用 ColorPicker/ColorField。 |
| [ColorField](api-forms.md) | ☐ 测量仅收起字段；弹窗宽含 padding；HEX 在 Enter/失焦校验，Esc 先恢复草稿。 |

## 导航与分页

| 组件 | 核对项 |
|---|---|
| [NavigationMenu](api-navigation.md) | ☐ 只做流式导航，不带路由、页面或滚动条；宿主分配空间。 ☐ iconSlot 为只绘图的 Canvas 回调，使用传入屏幕像素框和 tint，不再缩放、不提交交互；激活标记预留独立间距，长标签省略并显示 Tooltip。 |
| [Dropdown](api-navigation.md) | ☐ reference 遵守单项锚点；只在激活帧返回动作，不保存选择。 |
| [Tabs](api-navigation.md) | ☐ height 未设为自然布局，0 填满有界父级；表格页设 bodyScroll=false；表头不换行。 |
| [TabPane](api-navigation.md) | ☐ 值和 ID 唯一；只借用本次调用；未知选择不绘制内容。 |
| [Pagination](api-navigation.md) | ☐ 调用方保存页码/页长并切片取数；组件不请求数据。 |

## 数据展示与表格

| 组件 | 核对项 |
|---|---|
| [Table](api-data.md) | ☐ 默认垂直居中；align 仅水平，verticalAlign 设垂直；固定列与自动列水平默认不同。 ☐ cell/header 每帧只画一次；纯 cellMeasure/headerMeasure 返回相同宽度、字体、布局下的自然高度 LU，不含单元格 padding，不写业务。 ☐ 无测量：首帧或宽度/DPI 缓存失效帧从顶部绘制，后续按实际高度缓存对齐；内容高度变化也可能延后一帧；复杂内容只对整体盒对齐，内部由项目排版，勿再补垂直偏移。 ☐ height=0 需有界父级；按层关闭 Menu.pageScroll/Card.bodyScroll/Tabs.bodyScroll，正文滚动由库处理；轨道已预留，不再扣宽。 ☐ rowKey 非空、唯一、稳定且借用已存数据；固定列需显式宽度，放不下时解除固定；左右 footer 各按分配宽度测量，不混用全宽 footer。 ☐ 外框、单元格 padding 已扣；sectionGap 只隔区块。插槽继承控件间距，内部自排，测绘同宽同配置。 ☐ 新增字段须用同版头文件和静态库并重新链接；C++ 指定初始化顺序遵循头文件，cellMeasure 在 cell/header 后。 |

## 产品菜单与容器

| 组件 | 核对项 |
|---|---|
| [Menu](api-containers.md) | ☐ 填满子容器滚动时关闭 pageScroll；overlay 中提交弹窗；导航独立滚动，顶部品牌、底部折叠按钮与版本信息固定。 ☐ sidebarCollapsible 默认 false，保留图标栏；启用后 sidebarExpandedWidth 由项目指定，窗口变窄只折叠，不按比例挤压。sidebarAutoCollapse 按 sidebarBreakpoint 和正文最小分配临时折叠，自动折叠时隐藏按钮并归还导航空间。 ☐ MenuState::sidebarCollapsed 只保存手动偏好；自动折叠不覆盖，窗口恢复后还原。应用自行持久化；按钮释放后更新偏好，下一帧变更布局，不重复提交插槽。sidebarCollapseLabel/sidebarExpandLabel 可本地化。 ☐ brandText/brandIconSlot 提供紧凑的 Logo + 名称，折叠后只显示居中 Logo；brandSlot 可覆盖整行，接收扣除内边距的 LU 宽高及有效 collapsed，最多执行一次且受区域裁剪；Page.iconSlot/NavigationItem.iconSlot 使用 Canvas、屏幕像素矩形、含透明度的 tint 和 active，只绘图，不提交控件或输入。Page 含回调，用 const 数组而非 constexpr。 ☐ 启用可折叠侧栏且未显式设置 components.menu.navigationTop 时，品牌行到导航使用 spacing.xl 分区留白（默认 24 LU），展开和折叠一致，不复用菜单项间距。底部按钮默认区域高 38 LU，上下各留 6 LU；显式 navigationTop 仍控制导航起点。 |
| [Layout](api-containers.md) | ☐ 子回调按分配框自动填充、换行；嵌套用 Border 锚点。纯测量可重复，交互一次。 ☐ 手工组装带 children 的 Node 必须显式设置 kind，优先用 Row/Column/Box 工厂；Leaf 不能包含 children，Measure 会抛 invalid_argument。 |
| [Card](api-containers.md) | ☐ Card(ui,id,slots,options) 的 width/height 复用 Dimension，默认 Fill 宽度、Auto 高度；Fixed/Fill 高度用于有界滚动正文，Auto 超出父级时由外层滚动。min/max 约束边框盒。 ☐ Auto 高度及 MeasureCard 要求所有现有插槽的纯 measureHeader/measureBody/measureFooter；返回实际内容宽度下的内容高度，不计内部 padding/divider/轨道。绘制通过当前可用宽度，最多执行一次。 ☐ MeasureCard 只返回指定已分配宽度下的自然边框盒，不读取父级空间或应用 options.width/height。已由父布局排布时使用 Card(sizeLU,slots)，显式尺寸覆盖 Options 的宽高。 ☐ footerHeight 是含分隔线的总页脚高度，显式值优先且无需 measureFooter。未提供页脚测量的 Fixed/Fill 调用保留上一帧缓存，首帧为零；有测量即可首帧分配。仅正文伸缩和滚动。 |
| [Scrollbar](api-containers.md) | ☐ 正文尺寸已排除独立轨道，勿再扣宽；可拖拽不代表宿主已转发滚轮。 |
| [Collapse](api-containers.md) | ☐ 展开状态由调用方保存；重排后仍用稳定项值和 ID。 |
| [CollapseItem](api-containers.md) | ☐ 仅展开时同步执行 content；上下已有 collapse.gap，内部自排。 |

## 反馈、消息与提示

| 组件 | 核对项 |
|---|---|
| [Progress](api-feedback.md) | ☐ 有限 fraction，夹到 0..1；显示状态不代表业务任务完成。 |
| [Spinner](api-feedback.md) | ☐ 仅活动提示；不启动任务、不报告完成比例。 |
| [Loading](api-feedback.md) | ☐ 只组合遮罩和内容；任务启动、取消由业务处理。 |
| [Empty](api-feedback.md) | ☐ feedback.gap 只隔区块；插槽内部自排，MeasureEmpty 只测默认内容。 |
| [Alert](api-feedback.md) | ☐ 返回关闭意图；调用方决定是否移除。 |
| [Message](api-feedback.md) | ☐ UI 线程排队；最多三条；duration=0 仍可被上限淘汰；DrawMenu 绘制一次。 |
| [Tooltip](api-feedback.md) | ☐ 紧跟目标项；只显示文字，交互内容用 Popover。 |

## 气泡与模态弹窗

| 组件 | 核对项 |
|---|---|
| [Popover](api-overlays.md) | ☐ reference 最后一个条目为锚点；宽度含 padding，内部用 ContentWidth；失焦关闭。 |
| [Dialog](api-overlays.md) | ☐ 在菜单 overlay 提交；模态范围为 Runtime；失焦保留打开状态。 |
| [DialogActions](api-overlays.md) | ☐ 按实际宽度/文案纯测量；只返回当帧动作，关闭和业务由调用方处理。 |
| [ConfirmDialog](api-overlays.md) | ☐ 区分 Confirmed/Cancelled/Dismissed；只在动作帧消费，不保留业务回调。 |
