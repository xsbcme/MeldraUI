# MeldraUI 组件规范

**中文** | [English](Component-Standards.en.md)

状态：2026-12-01。此规范适用于 VioletUI 和以后每套独立风格产品。当前完整组件实现为 VioletUI 0.12.0，SlateUI 0.3.0 为独立风格的少量组件验证。

## 标准化的范围

统一组件名称、职责、组合方式、数据所有权、禁用与布局选项的含义。每款产品在自己的命名空间、公开头文件和源码目录中重新实现视觉及完整控件；不建立共享 Widgets 库，不要求继承共同基类，不建立运行时换肤。

样式变量、继承与覆盖遵守 Style-Standards.md。VioletUI 的 Theme 是产品公开值配置，Context 拥有独立副本；组件读取实例解析结果。Form.itemGap、选择组 gap、Popover.padding 的 -1 表示继承主题，显式 0 不等于继承。正常/交互/禁用状态、原生控件和自绘必须使用同一语义参数。

参考 Element Plus 的 Form / FormItem、Card、Input / InputNumber、Switch、Slider 与 Space 的组件边界。参考的是组件组织惯例，不是复制 Vue 的响应式系统、DOM、CSS 或 JavaScript 数据模型；本规范不是对第三方完整 API 的兼容承诺。参考资料为官方仓库 docs/en-US/component 下的对应文档。

| 层次 | 名称 / 对应文件 | 职责 | 不承担 |
|---|---|---|---|
| 无风格布局 | shared/Layout 的 BoxModel、Row、Column、Box、margin/border/padding、gap、Spacer | 测量、矩形、嵌套与空间分配 | 文案、皮肤、业务值、输入 |
| 基础组件 | widgets/Button、Input、InputNumber、Switch、Slider、Text、Divider、Checkbox、Radio、Segmented、Progress、Tooltip、Tag、ColorPicker、Avatar | 自身交互或只读展示、产品外观和尺寸 | 表单标签、卡片标题、页面排列、业务命令 |
| 选择组合 | components/CheckboxGroup、RadioGroup | 选项组合、组配置与多选/互斥值 | 任意对象寻址、业务权限或保存 |
| 内容组合 | components/Tabs / TabPane、Collapse / CollapseItem | 标题、选中/展开内容插槽、嵌套与禁用继承 | 路由、异步加载、持久化页面 |
| 分页组合 | components/Pagination | 调用方页码与条数、页码窗口、导航、总数、条数选择和跳页 | 获取数据、保存列表、网络请求或业务缓存 |
| 附着展示 | components/Badge | 组合内容插槽，在右上方附着计数/圆点并预留空间 | 获取未读数、代理内容操作 |
| 交互浮层 | components/Popover | reference/content 插槽、产品表面和浮层组合 | Tooltip 文字提示、业务值、流内排版 |
| 容器组件 | containers/Card | 表面、内边距、裁剪和 header/body/footer 插槽 | 固定字段、页面状态、自动注册表单 |
| 公共基础容器 | UiRuntime/containers/Scrollbar | 内容插槽、统一几何、覆盖绘制、原生滚动交互和悬停显隐；产品只补充颜色 | 产品色板、业务值、菜单和卡片表面 |
| 表单组合 | components/Form | 配置作用域、整组禁用、标签布局默认值与项间距 | 保存或自动回滚任意 C++ 业务对象 |
| 表单项 | components/FormItem | 可选标签与默认内容插槽、父配置继承及局部覆盖 | 强制单控件、推测字段类型、整行捕获点击 |
| 产品外壳 | Menu | 导航、页面选择、正文区域与菜单外观 | 每个字段的数据与行为 |
| 页面 / 示例 | examples 或客户代码 | 业务值、可见性、字段联动、操作与页面组成 | 修改 shared 或复制控件实现 |

插槽提供内容，承载组件负责自身内边距、预留空间和直接区块间距。纯测量与绘制传入相同的内容宽度。
内部排版临时设置不得泄漏到插槽；插槽自行组合子项、指定方向和间距，不回放测量。

Space 一类的“子项间距”由布局 gap 表达，Spacer 表示实际占位，两者不混用。不因为页面用了水平排列，就新增一个 SettingRow 风格的业务布局控件。

## 公开模块和依赖

一个组件拥有独立公开头文件和对应实现。整数/浮点是 InputNumber、Slider 同一组件的重载，不是两个不同责任的组件。Widgets.h 仅汇总基础组件；Card、Form、FormItem、选择组、Tabs、Collapse、Badge 显式引用各自头文件。TabPane / CollapseItem 是带同步内容插槽的描述值，分别由 Tabs / Collapse 执行，没有单独的绘制实现。

基础组件不引用 Form / FormItem、Card、Menu、examples 或 Widgets.h。FormItem 可以组合基础 Text 和公共布局，Card 可以组合 Text / Divider 和 UiCore 内容容器。私有的稳定 ID 作用域与禁用作用域放 src/detail；仅按钮和开关共用的原生反馈片段留在 src/widgets/detail，不反向影响其他组件。

没有产品间依赖，没有跨产品万能 Options、控件注册表、全局事件总线或虚拟控件树。后续产品沿用本规范同名组件的核心语义；扩展变体必须在本产品文档声明，不把风格差异硬塞进公共完整控件。

## Form 与 FormItem

```cpp
FormOptions options;
options.disabled = model.busy;
options.labelPosition = LabelPosition::Auto;
options.labelWidth = 120; // LU；0 使用产品自动分配
options.itemGap = 8;

Form(ui, "settings", options, [&](FormContext& form) {
    FormItem(form, "name", "名称", [&](float width) {
        Input(ui, "value", model.name, width);
    });
    FormItem(form, "enabled", "启用", [&](float) {
        Switch(ui, "value", model.enabled);
    });
    FormItem(form, "actions", "操作", [&](float width) {
        Button(ui, "apply", "应用", width - 50);
        ui.Runtime().Draw().Inline();
        Switch(ui, "preview", model.preview);
    }, {MeasureButton(ui, "应用").preferred.height});
});
```

FormContext 是同步回调内的借用作用域，不能保存到下一帧。FormItem 显式接收它，不从可变全局变量查找“当前表单”。不同表单、卡片插槽和实例使用稳定 ID 隔离。

Form 联动控制 disabled、labelPosition、labelWidth 与 itemGap；FormItem 可以覆盖标签位置和宽度，并设置自身 disabled。Auto 根据实际可用逻辑宽度将标签切换到上方，Left / Top 显式表达排列意图。空标签不占用标签宽度和间距。

FormItem 可以传 FormItemSlots{content, measure}。measure 是可选纯函数，在标签宽度和重排方案确定后接收实际 contentWidth，仅消费返回 ControlSize.preferred.height；每次最多一次，不提交控件或写业务状态。正 contentHeight 优先且跳过 measure，两者均未提供则沿用单行默认高度。content 仍只执行一次。多行/组合控件使用 MeasureTextarea 等产品测量入口，禁止为探测高度回放绘制。

禁用优先级明确为：宿主 / 外层 Form 禁用 > 当前 Form 禁用 > 当前 FormItem 禁用 > 控件本地禁用。祖先禁用不能被后代重新启用，采用原生 ImGui 的作用域语义。这是本项目的明确契约，与部分前端库允许局部 disabled=false 覆盖父级的规则不同。

值联动由调用方的类型化 C++ 数据表达，例如 enabled 控制另一项的 disabled 或是否绘制。不存在字符串 prop 寻址任意对象、复制一份 model 或由 Form 接管按钮业务的机制。

当前 Form 不提供 size 预设、模型注册、rules、validate、resetFields、submit 或错误提示系统。后续需要时单独设计明确的类型化校验结果、错误展示、初始值和重置契约；禁止先放空接口，或把整组禁用宣传为完整表单管理。所有风格产品按同一新增契约独立实现。

## Card 插槽

```cpp
Card(ui, "profile", {360, 240}, CardSlots{
    .header = [&] { Text("配置"); },
    .body = [&] {
        Form(ui, "form", {}, [&](FormContext& form) {
            FormItem(form, "enabled", "启用", [&](float) {
                Switch(ui, "value", model.enabled);
            });
        });
    },
    .footer = [&] { Button(ui, "apply", "应用"); }
});
```

header / body / footer 都可省略；按顺序最多调用一次，不在测量阶段调用。插槽分别拥有 ID 范围。header / footer 固定在分配区域，只有 body 在实际溢出时滚动；正文可缩至零，此时不提交正文回调。字符串标题 + 正文回调只是便捷写法，不是卡片的固定内容模型。自然页脚首次和动态变化允许一帧适配，footerHeight 可提供明确的 LU 预留。

Card 可在任意宿主窗口的 StyleScope 中使用，也可嵌套，不依赖 DrawMenu。分配尺寸由外部布局决定；当前 sizeLU 使用逻辑单位，接入 DrawLayout 的像素分配结果时先用 ScaleContext::Lu 换算。正文通过产品配色入口复用公共 Scrollbar 与无视觉 ScrollArea；bodyScroll=false 时仅裁剪并把滚轮交给外层。极小卡片中头尾超过可用空间时按外层裁剪，不缩小字体。

## 状态、测量和绘制

所有控件按稳定 ID 识别，文案变化不改变身份。Button 的 primary 表示强调变体，selected 表示调用方拥有的持续选中状态，不能混用。按钮释放/键盘激活返回 true，值控件编辑变化返回 true；Form / Card 不自动处理这些结果。

正常、悬停、按下、焦点、禁用和可选的选中状态要有明确视觉。Button / Switch 的原生命中和自绘外观各提交一次，禁用 Alpha 只应用一次。控件不代替宿主管理原始输入、文本编辑或键盘导航。

MeasureButton / MeasureSwitch 返回 LU 的 minimum / preferred，不提交控件或修改动画。FormItem 默认按产品基础字段和当前字体预留高度；按钮、多行或多个控件的内容通过 contentHeight 显式传入测量结果。不得用绘制回调测量后再重绘。

Button 单行文字超宽时按 UTF-8 边界省略并独立裁剪；不缩小字体，不自动产生弹层。StyleScope 从系统 DPI 基线生成样式，支持独立组件与嵌套作用域，结束后恢复宿主字体和样式。

## 新风格产品验收

每个已实现组件都必须有可直接找到的演示，不能只埋在业务示例里。基础组件展示已支持的值类型、正常/禁用状态及可观察的交互结果；容器和组合组件展示插槽、嵌套、配置继承和局部覆盖。演示只组合公开接口，示例状态与产品临时交互状态分开。VioletUI 的具体清单见 Component-Demos.md；尚未实现的选项不得用演示文案宣称已经支持。

先按本表建立独立组件及组合示例，再定义本产品色板、尺寸和动效。验证基础控件独立使用、Card / Form / FormItem 任意合理嵌套、父子禁用、配置覆盖、多实例稳定身份、纯测量、窄区域重排和 DPI 往返。

公共机制仍按真实复用提取；源码导出复制依赖快照，每套风格可以单独构建和分发。统一组件标准不意味着完整控件必须共用实现或保持所有产品 ABI 可互换。

## 选择、内容与反馈组件契约（0.5.0）

- Checkbox 只拥有一个 bool；indeterminate 是由调用方推导的半选视觉，不构成第三份业务值。CheckboxGroup 拥有选项排列与多选组合，通过调用方 vector<int> 修改选择；全选/部分选中由页面根据可用项推导。
- Radio 只表示一个候选项，只有从未选中激活时返回 true。RadioGroup 修改调用方的单一 int，不把重复点击变成取消。组的未知选择保留，不能偷偷选择首项；CheckboxGroup 也保留当前不可见的已选值。
- 选项 ID 和 int value 在组内各自唯一。单项可禁用，祖先/组禁用优先。选项文字超宽按单行裁剪，组默认自动换行，也可纵向排列。测量函数只输出 LU，不提交 ImGui item、不修改动画或选择。
- Segmented 只负责少量互斥值。标题无法以可读宽度排成一行时改为纵向；不内置 TabPane 或业务路由。Tabs / TabPane 才负责标签和内容插槽；标题可换行，只有当前内容执行一次。外层或当前 pane 禁用同样作用于该内容。
- Collapse / CollapseItem 接收调用方 expanded vector<int>；默认多开，accordion 模式调用方必须传至多一项。打开新项会替换上一项；未知值在普通模式保留。展开内容同步绘制一次并参与自然布局，可嵌套。当前只动画箭头，不通过重复调用内容测量做高度动画。
- Tooltip 必须紧跟触发 item。仅显示普通文字，使用 ImGui 悬停、导航、延迟、裁剪和视口位置处理，可解释禁用控件。maxWidth 为 LU，并限制在视口宽度；disabled 只关闭提示。它不绘制触发项、不改变焦点、不作为任意交互浮层框架。
- Progress 只展示有限 fraction，显示时限制在 0..1；Normal / Success / Warning / Error 只改变语义色，不执行后台任务。showValue 可关数值，极窄时自动省略数值以保留轨道。
- Tag 只显示单行状态文字和 Neutral / Primary / Success / Warning / Danger 色，不等于按钮，不提供关闭或选择动作。Badge 组合一个同步内容插槽，预留附着计数/圆点的上方和右方空间；零值默认隐藏，max 以上显示 max+。数据和被包裹按钮的操作归调用方。
- Slider 继续使用原生连续输入及键盘导航；外观改为轨道、填充、圆形手柄和独立数值。宽度小于 100 LU 时省略数值，最小 40 LU。原生数值计算扩展为 ImS64 / double，公共 int / float 值不变；true 必须表示公共值实际变化。外观端点匹配固定 ImGui 1.92.5 的原生 grab 几何；升级 ImGui 时重新验证。

功能控件和有产品风格的组合组件在产品内独立实现；已确认复用的基础 Scrollbar 接口归 UiRuntime，产品只提供配色。不得把产品色板或业务状态放入 shared/Layout / UiCore；原生浮层的无视觉定位与所属 ID 清理由 UiRuntime/overlays 承担。纯显示组件也遵循宿主裁剪与禁用透明度。带插槽组件用 RAII 恢复 ID、分组、禁用、缩进等作用域；不保存本帧借用的回调。

## 内嵌颜色组件契约（0.7.0）

- ColorPicker 是独立基础组件，包含 SV 选色区域、色相条、可选透明度条、棋盘格颜色预览和 RGB / RGBA 通道输入。整套布局使用公共 Row / Column；选色使用原生输入，数值字段复用本产品 InputNumber。标签和业务说明由 FormItem 或调用方组合。
- ColorRgba 由调用方持有，r/g/b/a 为有限的 0..1 分量，不自动进行色彩空间转换。绘制不把颜色量化到 8 位；只有用户编辑某个 0..255 数值输入时，才钳制该通道并转换为归一化值。返回 true 必须表示调用方颜色实际变化。
- alpha=false 隐藏透明度条和 A 输入，显示不透明预览，同时保留调用方原有 a。disabled 只禁用当前面板；宿主或 Form 禁用优先，不能被局部 enabled 覆盖。预览为只读，不捕获点击。
- width 为 LU，绘制时 0 使用当前可用宽度；不足最小可读宽度时保留最小尺寸并由父级处理溢出。MeasureColorPicker 是纯测量，width=0 使用产品首选宽度；需要响应式高度时显式传入实际分配宽度。通道输入随宽度换行，不压缩字号。测量与绘制使用同一尺寸计算。
- 不开启颜色弹层、右键选项或颜色拖放；不修改调用方全局颜色编辑选项。SV、色相和透明度条使用鼠标操作；键盘可通过通道数值输入编辑同一颜色。不宣称原生二维选色区域支持方向键。
- 完整组件、预览绘制、色板与尺寸参数放在各产品，公共层不新增 ColorPicker 或颜色控件基类。固定版本的原生几何关系必须通过测量、真实输入和 DPI 回归验证。

## Popover 组合契约（0.7.0）

- 各产品使用 Popover 名称与 reference/content 插槽。reference 绘制一个原生触发项或显式 Group，返回点击 / 键盘激活；最后提交项的矩形是锚点。reference 每帧一次，content 只在打开时一次；不保存回调，不复制内容进行测量。
- Popover 是脱离布局流的非模态交互浮层，内容可组合按钮、表单、颜色面板或子 Popover。它不强制包装 Card，不内置标题、确认按钮或业务模型；ColorPicker 不反向依赖 Popover。
- 开关只有 ImGui 原生状态来源。PopoverResult.open 是返回时的观察结果，不是值变化事件，也不是调用方每帧重新打开的受控变量；首版提供点击 / 键盘激活，不声明 hover、manual 或 v-model 接口。相同原生层级遵守同层互斥规则。
- PopoverContext 为同步借用，ContentWidth 返回当前可用 LU 宽度，Close 精确关闭本层和后代；不可保存到下一帧。父子项、不同 Context 与同名入口通过稳定 ID 隔离。
- 点击内容不自动关闭，点击外部或原生 Escape 关闭相应层；编辑控件仍遵守原生键盘取消与导航。触发项完全裁剪、禁用或失焦立即关闭；本帧省略组件 / 整个菜单，在 EndFrame 清理；实例销毁仅清理所属浮层。
- side 支持 Top/Right/Bottom/Left，alignment 支持 Start/Center/End。跟随本帧锚点、滚动、菜单位置及 DPI；主方向不足时优先翻到空间更大的对向，再限制在工作区内。极小工作区仍受原生最小窗口与内容可读尺寸约束，不承诺无限缩小。
- width 是包含 padding 的外框 LU 宽度，maxHeight 是外框高度上限，gap 是触发项间隔。自然高度使用原生自动适配，首次打开允许原生隐藏测量帧；动态内容 / 换行 / DPI 变更的自然尺寸可能随后一帧收敛。Popover 内容超高仍使用原生滚动；独立 Scrollbar 用于显式组合的流内区域并自动预留轨道。
- 浮层机制无视觉，产品 Popover 默认绘制自己的背景 / 边框 / 圆角并设置内边距；surface=false 仅关闭表面，padding 独立配置。需要完全自绘时 surface=false 与 padding=0 组合。Popover 本身不包含箭头、hover 延迟或过渡动画；Dialog、ConfirmDialog、Dropdown 分别通过独立组件实现。

## 尺寸、滚动与只读展示（0.8.0）

- AutoResizer 是 UiRuntime 的无视觉空间提供器，内容回调接收当前位置非负可用 LU 大小，每次调用一次，无新窗口、无额外 item 和持久业务值；嵌套时读取各自的当前位置，不把子内容尺寸当成父可用尺寸。
- ScrollArea 接口属于 UiRuntime，负责原生裁剪、滚动状态与无视觉滚动条输入/几何。Scrollbar 同样属于 UiRuntime/containers，统一同步内容插槽、安全正文视口、轨道几何、显隐和绘制。产品同名入口只提供配色和实例身份，Options/Result 直接复用公共类型；公共层不引用产品色板，未提供颜色时继承当前作用域样式。菜单导航、正文和 Card 统一使用公共默认 4 LU 粗细，不另设区域专属参数。外框包含正文与轨道；每个启用轴在正文视口外固定预留 thickness + 2 * inset LU（默认 8 LU），即使当前无溢出或未显示也保留。正文可用尺寸、裁剪和命中排除轨道，使用方无需手动避让。低层 ScrollArea 保留覆盖式组合能力。尺寸/偏移为 LU，返回轨道/滑块矩形为 ImGui 屏幕绘制坐标。
- Scrollbar 默认 visibility=Hover：仅在鼠标位于滚动区域或其后代内容时显示，拖动期间移出仍显示，释放并离开后隐藏；没有溢出始终不画。Always 仅表示溢出时常显，不制造滚动范围。几何 visible 表示溢出，horizontalShown/verticalShown 表示本帧是否绘制，两者不得混用。显隐不改变正文尺寸、滚动偏移或内容执行次数。
- UiRuntime 的 ScrollArea::PaintOverlay 提供跟随所属区域裁剪、位于内容后代之上的无输入绘制层，由公共 Scrollbar 使用；自定义绘制也可直接使用这一低层机制。它保持原生窗口/浮层遮挡顺序，不使用全局前景列表，不参与布局，不提交交互控件；悬停策略、默认粗细和圆角绘制归公共 Scrollbar，颜色由宿主或产品提供。
- Card 用 Column 组合固定 header/footer 和可收缩的 body。页脚默认基于上一帧实测逻辑高度收敛，支持明确 footerHeight；不为测量重放业务回调。无内容溢出时滚轮继续交给父滚动容器。bodyScroll=false 只裁剪，不保留一套隐藏滚动状态。
- Text 只读展示，TextOptions 提供 Normal/Muted/Primary/Success/Warning/Danger 语义颜色，Natural/Wrap/SingleLine/Ellipsis 排版。width 为 LU；默认 TextWidthMode::Auto 保留 width=0 的独立使用行为，响应式模式绘制时读取当前可用宽度，纯 MeasureText 不读游标。布局分配后的文本必须使用 Fixed，包含明确的零宽：测量与绘制均保留一行高度，不画字符，不回退自动宽度。旧 Text(text, muted) 保留现有宿主换行语义。它不处理文本编辑、链接动作、富文本或剪贴板。
- Avatar 只读展示圆形/方形头像。size 为 LU，文字回退最多两个 UTF-8 码点，空值用占位符；不为放入更多文字压缩字号。图片使用 Runtime 注册的 ImageHandle 和 UV，调用方决定比例/裁切和设备生命周期；圆形纹理几何真实限制在圆内。点击、徽标、提示等通过 Button/Badge/Tooltip 组合，不塞进 Avatar。

两种展示组件各自独立头文件/实现和纯测量，不依赖 Form、Card 或 examples；不同风格产品按相同语义重新实现自己的完整外观。

## API 消息与菜单内 Dialog

- 产品 components/Message 提供 Context 拥有的实例服务，Info/Success/Warning/Error 按值保存文案，返回可关闭句柄；支持自动关闭、常驻、手动关闭、类型/文案合并。默认顶部居中、向下堆叠，悬停暂停计时；最多保留并展示三条，新增超限立即移除最旧项（含常驻或悬停项），合并只更新原项计数和计时，不占名额、不改变加入顺序。不成为全局消息总线。
- 消息默认按类型显示几何状态图标，视觉实现留在产品私有 components/detail，服务 API 不承担图标绘制；图标/关闭按钮的空间须在换行测量前扣除。图标尺寸与间距读产品 Theme 并按系统 DPI 换算，颜色复用消息语义，关闭入口组合独立 CloseButton，不依赖图标字体、GPU 纹理或平台后端。
- 产品 components/Dialog 使用调用方 DialogState 与 header/content/footer 插槽；稳定 ID 独立于 title。每次打开在所属菜单内水平及垂直居中，移动受菜单边界约束；正文滚动，头尾固定。可拖拽开关和 Escape/关闭按钮策略各自独立，首版不含调整大小或异步确认框。
- 公共 UiRuntime/overlays/DialogContainer 不绘制遮罩、表面、标题、页脚或按钮；产品重新实现各自视觉。OverlayContainer 只提供无视觉的局部覆盖窗口层级，不拥有消息队列。
- DrawMenu 的末尾 overlay 回调组合业务弹窗，随后自动绘制消息。同一 Context 每帧只提交一个消息宿主；独立菜单使用独立 Context。消息窗口不会因菜单重新获得焦点被压在菜单之下，也不会盖住位于所属菜单之上的独立宿主窗口。
- 几何与遮罩归菜单；Dialog 输入模态遵守原生 ImGui 上下文级规则，不建立第二套原始输入/焦点栈。应用失焦只取消拖动，保留模态状态、位置和业务数据；恢复焦点不生成 ConfirmDialog 结果。省略或销毁清理所属弹层，返回绘制后同步调用方 open，关闭时不回滚业务数据。
- 插槽只执行一次，异常路径恢复 popup、child、ID、样式及菜单边界作用域。详细接口和限制见产品 docs/Overlays.md。

### 弹窗操作与确认变体

- CloseButton 是独立 widgets 基础控件，仅负责关闭图标的原生激活和视觉，默认静止时不画填充或边框，悬停/按下/聚焦/禁用使用同一主题语义；不自行关闭窗口。
- Dialog 以公共 Column + Row 排版，正文 Fill、最小高度为零，header/footer 不随正文滚动；极小菜单才收缩固定分区，不创建零高原生 child。组件尺寸为 LU，样式来自产品 Theme，公共 DialogContainer 保持无视觉。
- DialogActions 只组合本产品 Button 与弹性布局，取消在前、主操作在后，靠右对齐、垂直居中，空间不足换行；MeasureDialogActions 是纯测量，footer 应预留测得高度。它返回当帧动作，不保存状态，不处理关闭或业务。
- ConfirmDialog 用 Dialog、Text、DialogActions 组合确认/取消变体，开关仍由调用方 DialogState 持有。返回 None / Confirmed / Cancelled / Dismissed，显式取消与叉号/Escape 区分；后续帧返回 None。外部先设置 open=false 是调用方命令，不合成为用户取消事件；省略后的清理由恢复提交时观察。没有 Promise、异步确认回调或全局 MessageBox 服务。

## Pagination 分页组合

- PaginationState 的 currentPage / pageSize 归调用方，页码从 1 开始；总数变化收敛有效页码，零数据保留不可操作的第一页。GetPaginationInfo 纯计算有效页码、页数与条目闭区间，空数据范围为 0/0。
- 以 PaginationPart 的借用列表组合 Total / Sizes / Previous / Pager / Next / Jumper；不建立字符串布局解释器。部件不重复，空布局无占位。页码窗口始终保留当前及首末页，省略号激活可快速翻页，构建数量不随总页数增长。
- Sizes 组合 Popover / Button，换每页条数回到第一页；Jumper 组合 Text / InputNumber，Enter 后才跳页，无效或溢出文本不写数据。InputNumber 的整数 commitOnEnter 选项复用原生 InputText 编辑及严格整数转换，不另建编辑系统。
- 当前页/条数实际改变通过独立结果标志报告；总数变化后的规范化也报告一次，即使 disabled/隐藏生效。组件不请求数据、不保存业务列表或回调。调用方自行处理刷新或切片。
- 外观/几何属于产品 Theme，公共不换行 Row 处理组合、嵌套与间距。含 Pager 的完整行放不下时自动简约为当前页 / 总页数及原有前后导航，隐藏附加部件；宽度恢复还原完整形式，数据和稳定 ID 保持不变。不含 Pager 的自定义布局保留原部件。保留可读字号，测量不提交交互。祖先禁用优先，稳定 ID、实例隔离、系统 DPI 和 Alpha 遵循既有规则。不同风格产品按同一语义独立实现。

## 输入、选择、反馈和独立导航

- Icon 是无交互矢量图标；IconButton 在本产品内组合图标绘制与原生按钮激活。尺寸、线宽和颜色读取 Theme，无图标字体或 GPU 资源。图标按钮由组合方补充 Tooltip 或相邻文字，不建立全局快捷键表。
- Input 使用调用方零结尾可写缓冲区。InputResult.changed 表示缓冲区实际改变，submitted 表示 Enter 提交，cleared 表示清空触发；提交不必同时发生数据变化。旧 bool 重载只返回 changed。placeholder/password/clearable/readOnly/disabled 分开配置；只读保留原生文本选择但不改值、不提交、不清空，禁用服从祖先作用域。
- Textarea 负责多行原生编辑，Enter 换行；height 为 LU，内部溢出原生滚动。它与单行 Input 分离。
- InputNumber 的 int/float 重载明确范围、步长、浮点精度与 Enter 提交。范围只在合法编辑或步进时应用，被动绘制不规范化调用方数据；无法解析、非有限或溢出文本不写回。commitOnEnter=true 时保留原生草稿，Enter 才写回，Esc/失焦不提交；步进立即修改合法数值。默认 step=0 不绘制加减按钮，窄宽度省略步进按钮保留输入。
- FieldStatus 为 Default/Success/Warning/Error。FormItem 提供 required 标记、help 与 message，message 优先；仅展示调用方校验结果，不执行规则、注册模型、提交或重置。嵌套字段 Default 继承 FormItem，显式状态覆盖，退出后恢复。Form 继续负责配置和禁用联动。
- Select 单选使用 optional<int> 区分空值；SelectOption 的 value/id 必须唯一。未知值保留并显示占位提示，空列表显示空提示，清空只报告一次。只读/禁用不能打开或清空。原生 Selectable 负责键盘导航、Enter/Space 选择与 Escape 关闭。
- Dropdown 是命令菜单，reference 回调绘制触发项；返回当帧 optional<int> 命令标识，不保存选中值、不执行或缓存业务回调。与 Select 复用产品私有选项绘制及公共浮层机制。
- NavigationMenu 是独立横向/纵向选择组件，支持图标、禁用和 iconOnly，不保存路由或执行页面。NavigationGroup 是带标题的同步内容作用域；嵌套折叠组合 Collapse。菜单侧栏通过适配调用它，不另建第二份导航绘制。
- Spinner 只绘制加载状态，speed=0 暂停；Loading 组合区域与同步内容插槽，可配置 blocking。阻止交互使用原生禁用作用域，遮罩使用 ScrollArea 局部 PaintOverlay，不建立第二套输入系统；区域内容可见时执行内容一次，不执行后台任务。
- Empty 提供 illustration/actions 插槽和默认图标、描述，按实际宽度换行，默认无背景。MeasureEmpty 只测默认内容，不重放自定义插槽和操作区。
- Alert 是流内持续反馈，支持语义色、图标、描述与可选关闭；bool 返回当帧关闭意图，调用方决定隐藏。Message 负责 API 临时消息，Dialog 负责模态内容。
- MeasureInput/MeasureTextarea/MeasureInputNumber/MeasureSelect/MeasureAlert 是纯测量，不提交 item 或修改值。宽度为 LU，响应式测量需传分配宽度。FormItem 包含清空/步进等更高控件时提供纯 measure 插槽或显式 contentHeight。Select/NavigationMenu 的高度包含主题图标；Alert 的内边距、图标和关闭入口、Empty 默认图示形成各自可读最小宽度，极窄分配下仍须一致测量和占位。

这些语义供后续产品对照重新实现，不构成共享完整控件或强制同形 API。SlateUI 0.3.0 仅验证少量 Button/Input/Select/Card/Menu 的独立实现、样式隔离与导出，不代表完整组件库。

## 下拉宽度一致性

Select 的下拉外框与实际选择触发框等宽，独立清空按钮不计入锚点宽度；Pagination 条数选择同样匹配触发框。Popover.width 已含内边距，组合组件不得再次叠加 padding。主题内边距进入必要的最小宽度计算；极窄空间保留最小尺寸，清空按钮空间不足时省略，避免产生负内容宽度。工作区不足时仍由公共浮层约束外框。

## 公共盒模型与组件边界（2026-12-01）

VioletUI 的 Card 通过 width/height 尺寸参数复用公共 Dimension（Auto/Fixed/Fill 与 min/max），CardSlots 统一承载绘制与可选纯测量。自然高度要求现有区域的纯测量，MeasureCard 只返回指定分配宽度下的自然边框盒；测量与绘制共用 Box/Column 与 Divider 布局树。固定/填满尺寸下未测量的页脚保留缓存约定。
Grid/瀑布流属于 shared/Layout 的通用布局方式，仅组合 Row/Column 与盒模型，提供按行等高/最短列纯几何和原项索引。它不依赖 Card 或其他组件，也不持有业务数据、输入状态或重复执行绘制插槽。

所有产品使用同一套公共 border-box 几何与嵌套锚点，详见 Box-Model.md。产品只提供 Theme 解析值并绘制外观，不再各自实现盒子相减。组件本身作为不透明叶节点时，preferred 使用它的完整测量尺寸、节点 padding 默认零；额外装饰通过 Box 组合，避免重复计入控件已有内边距。Card 用盒模型决定内容范围，Dialog 同时为实际边框预留厚度，FormItem 用布局组合字段与帮助文本，不再手动重复定位和占位。

## Table 数据展示

- Table 接收类型化行、列、稳定行键和调用方选择；不持有业务记录，不查询、筛选、排序、分页或执行命令。
- 外框默认填满有界父容器，筛选、工具栏、表头和页脚固定；正文独立纵向滚动，表头同步正文横向偏移。可组合独立 Pagination；表格外层关闭滚动，有界 Tabs 使用 bodyScroll=false。
- 显式列宽受 min/max 约束；未设置列宽时从最小宽度开始，按正权重分配剩余空间，达到最大值后重新分配。最小宽度不足时横向滚动，不缩字号或突破约束。
- None/Single/Multiple 分开定义，选择用稳定键而非行号；当前跨度全选仅修改允许选择的当前记录，保留其他键。记录删除、模式切换和跨页策略由调用方负责。
- 区域、表头和单元格插槽同步最多执行一次，不回放测量；纯 measure 或显式高度避免自然区域高度的一帧收敛。行内控件保留自身输入归属，不误触发行选择。
- 产品定义 Theme 和布局；私有无视觉网格协议仅提供单元格裁剪、列分配、行输入和局部绘制。原生网格限制和实现全部留在引擎。

## Empty 的对齐与内容边界（2026-12-01）

Empty 默认图示与说明逐行水平居中，图示、说明、操作区之间统一读取 feedback.gap；省略说明时不保留该段间距。只占自然内容高度，父容器负责整体垂直定位、背景与外留白。illustration/actions 各执行一次并接收完整 LU 宽度，插槽通过 Row 等布局自行排列内部内容；示例将自然宽的按钮与自定义图标居中。不得为自动居中回放插槽或缓存上一帧位置。TextOptions.align 提供 Left/Center/Right，逐行对齐且不改变分配宽度与测量高度；分行使用私有引擎协议，不暴露原生字体类型。
