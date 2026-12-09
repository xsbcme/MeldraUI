# 组件库样式标准

**中文** | [English](Style-Standards.en.md)

此规范适用于每套独立交付的风格产品。工作区统一设计变量的分层、职责和使用规则；每个产品在自己的公开接口与私有实现中维护具体样式。公共 Layout / UiCore 不读取产品 Theme，不建立跨产品皮肤注册中心。

## 分层与目录

| 层次 | 内容 | 位置 |
|---|---|---|
| 基础值 | 色板、间距档位、字体等级、圆角、边框、状态透明度、动效 | 产品公开 Theme 配置 |
| 语义值 | 文本、背景、表面、强调、成功/警告/错误、悬停/按下/聚焦 | 产品公开可选覆盖；产品私有默认推导 |
| 组件值 | 控件高度、内边距、圆角、表单间隔、导航尺寸等 | 产品公开的组件配置 |
| 实现 | 校验、继承解析、引擎中立样式映射、自绘辅助 | 产品 src/style |
| 使用 | 组合组件与业务布局，明确的局部配置 | 产品示例或客户代码 |

VioletUI 的入口为 include/violet_ui/Theme.h、Context::GetTheme / SetTheme；实现为 src/style/Theme.cpp 和 Style.cpp。各产品遵守相同核心语义，但可以拥有不同的组件变量和默认算法；不为新风格强制继承同一个 Theme 或控件基类。

## 值、继承与覆盖

- 所有配置为类型明确的值对象。调用方编辑副本，通过实例入口校验并整体替换；禁止可变全局主题、字符串属性表、万能样式字典和逐控件注册。
- 基础变量命名反映角色或档位，不在组件实现中散落具体品牌颜色。VioletUI 间距档位为 xxs/xs/sm/md/lg/xl，字体为 body/small/title/brand，圆角为 xs/sm/md/lg/xl。
- 语义默认值从基础值生成。例如 primary 变化后，悬停、按下、导航选中和滚动条颜色自动推导。显式覆盖的颜色保留不变，清除覆盖后恢复继承。
- 组件配置默认继承基础/语义值。VioletUI 使用 optional<float> 表达“继承”与“明确设为 0”的区别。可配置圆角、边框、间距为 0 时必须确实关闭对应效果，不能因 ImGui 的默认描边规则重新画成一像素。
- 覆盖顺序是基础默认值 → 语义/组件覆盖 → 组件实例的显式 Options。实例 Options 不反向修改 Theme。
- 既有浮点 Options 使用明确记录的继承值：Form.itemGap、选择组 gap、Popover.padding 的 -1 表示继承；显式 0 保留原有“无间距/无内边距”含义。其他负值仍拒绝。
- 不把几何比例、图标路径、纹理纯白调制、抗锯齿容差和锁定 ImGui 版本的技术常量机械地公开为主题变量。
- 业务数据（例如 ColorPicker 正在编辑的颜色、进度、头像图片）不属于主题。演示特殊配色覆盖时必须明确说明其作用范围。

## 状态与绘制一致性

正常、悬停、按下、聚焦、禁用和组件支持的选中状态使用明确语义。持续 selected 与按钮 Primary 变体独立。聚焦宽度可统一配置，禁用透明度与宿主 Alpha 各应用一次；不能把 Alpha 预乘并缓存到解析后的颜色中。

导航焦点身份与焦点提示可见性分离：鼠标点击可以保留键盘导航目标，但不因此绘制焦点框；键盘/手柄导航时按照引擎的可见焦点状态绘制。产品自绘统一消费私有交互协议的 FocusVisible，不直接使用“最后被聚焦的控件”代替。应用失焦时隐藏焦点框，不重置业务选择或清除导航目标。Input / InputNumber / Textarea 的 Active 编辑反馈独立于导航提示，鼠标进入编辑时仍显示，结束编辑或应用失焦时消失。选中项的强调色、勾选、指示线与焦点框分别定义。

原生 Input / InputNumber 与自绘 Button / Switch / Slider 必须读取同一实例的解析值。产品生成中立样式，原生映射集中于 engines/ImGui；Theme 是正式配置入口。旧的无 Context Text 重载继承当前作用域的 Text / TextDisabled 颜色。

测量、交互区域和绘制使用同一组参数。尺寸指可读内容约束下的基准/最小值，字体或组件图形更大时保留内容尺寸，不能静默裁小字体。FormItem 内组合更高组件时提供纯 measure 插槽或显式 contentHeight；measure 接收实际分配宽度，不能硬编码示例宽度代替。插槽不因主题或测量重复执行。

## DPI、生命周期与资源

- 配置尺寸保持 96 DPI 基准 LU；字体保持逻辑字号。系统 DPI 由宿主提供，公共显示适配负责倍率；Theme 不提供手动 DPI、分辨率或整窗缩放开关。
- 原生映射与自绘使用一致换算，不能让 ScaleAllSizes 的截断造成产品原生字段和自绘几何的尺寸偏差。每次从逻辑值重建，不累乘已缩放样式。
- Theme 属于 Context 实例。只能在 UI 线程和该实例所有 StyleScope 之外替换。替换先校验再生效，失败不改变当前配置。
- 替换使依赖样式的测量缓存失效；不重置客户业务值、菜单当前位置/已调整大小或稳定控件 ID。
- StyleScope 通过 RAII 恢复字体、完整宿主样式；同实例嵌套退出一并恢复外层缩放，含异常退出。最外层退出保留本帧系统 DPI 快照，维持帧外读取 Context::Scale 的既有行为。支持实例隔离；主题不管理宿主字体资源、窗口或渲染后端。
- 尺寸要求有限、非负且不超过实现上限；字体、实际命中尺寸、棋盘格步长等要求正值；部件关系需校验。VioletUI 的维度上限为 100000 LU，disabledAlpha 为 0..1，motion.response=0 表示即时反馈。

## 扩展和验收

新增组件必须先定义语义角色、样式来源、需要覆盖的尺寸与状态，随后实现测量和绘制。新增变量必须有实际消费者，不预建空目录或无人读取的参数。

至少验证基础变量联动、显式覆盖/清除、原生与自绘一致、局部 Options 优先、嵌套作用域、不同实例、Alpha 一次、DPI 往返和非法配置的原子拒绝。每套产品提供可操作的样式演示；运行时调整同一产品配置不等于多产品运行时换肤。

## 新组件样式

Table 的 components.table 提供 rowHeight、headerHeight、paddingX、paddingY、sectionGap 覆盖，默认从控件尺寸和间距推导。行高与表头高度为最小值，保留基础控件可读尺寸。表头、行悬停、选中、分隔线和导航焦点复用 element、card、hovered、selected、border、focus 语义，不引入独立硬编码色板。

VioletUI 提供 `components.icon`、`components.spinner`、`components.feedback` 覆盖，默认继承字号、字段高度、线宽、间距与圆角。Loading 的 `colors.loadingBackdrop` 未覆盖时由卡片背景推导。Select、Textarea、InputNumber 和 FormItem 统一使用 FieldStatus 与字段边框，默认继承外层状态，退出恢复。

SlateUI 的浅色样式归自身 Theme 和私有 style 模块，状态色从本产品 accent 推导，不读取 VioletUI Theme。每套产品可以使用合适的变量数量，不为接口同形建立共享继承树。

## 样式审计和消费约定（2026-12-01）

审计覆盖完整链路：公开变量 → 解析/校验 → 纯测量/交互尺寸 → 实际绘制/原生字段映射 → 示例。存在 Theme 字段不等于控件已经应用，新增角色必须检查真实绘制结果；不得仅对解析函数写同构测试。

VioletUI 当前 139 个解析尺寸/行为值都有实现消费者。统一字段配置覆盖 Input、Textarea、InputNumber、Select；组合组件继续继承基础组件，不能因为没有同名组件配置就再复制一套变量。字体资源由 Runtime 提供，排版、颜色与组件尺寸留在产品 Theme；公共层不获取产品配置。图形比例、图标路径、色彩数学/棋盘格算法等技术常量不机械转换成主题字段。

新增语义：

- `colors.onPrimary` 用于强调底色上的文字/标记，默认继承 palette.onPrimary；与交互圆点 `knob` 分离。Button Primary、Badge、Checkbox 标记、Segmented 和 Pagination 读取对应角色；Tabs 文字读取 text，不再借用 knob。
- `colors.selected/selectedHovered/selectedPressed/selectedBorder` 描述值选中状态。Checkbox、Radio、Segmented、IconButton、分页和下拉选项使用它们；Button 的 selected 只用 selectedBorder。primary/primaryHovered/primaryPressed 专门负责主按钮填充；导航保留自身 navigationSelected 等可选角色。
- `colors.textSelection` 单独控制编辑文字的选区背景。修改主按钮覆盖不会修改业务选中态或文字选区；修改 palette.primary 仍默认联动各派生语义。
- `colors.status` 下的 neutral/primary/success/warning/error 各含可选 surface/border，统一供 Tag、Alert、Message 消费。Message 未指定该语义 surface 时从 messageSurface 派生；显式语义 surface 跨三者生效。Alert 当前只绘制表面，border 由支持描边的 Tag/Message 使用。默认混色只存在于 style 解析中，不在组件重复推导。
- `colors.avatarSurface/avatarBorder` 是头像的实际绘制来源。
- `TextOptions.size` 选择 Inherit/Body/Small/Title/Brand。Inherit 保持周围字体作用域；其余角色来自 typography，测量/绘制使用相同字号并恢复字体，不能修改后续控件字号。Select/Dropdown 的原生选项也使用产品 FocusVisible 和 FocusOutline，focusWidth=0 必须隐藏键盘提示，不能漏回底层默认线宽。此轮不引入未实现的字重、阴影、CSS 层级或字符串样式规则。

基础组件的展示入口按职责分类，源文件位置与菜单一致，详见 Component-Demos.md。更换顺序不得改变组件 ID 或用数字下标猜图标；不要再追加“新增组件”“Library”之类历史聚合页面。
