# 按键绑定

**中文** | [English](Keybind.en.md)

`widgets/Keybind.h` 提供 Keybind、纯测量 MeasureKeybind 和键名格式化 FormatBinding。
普通表单中传入稳定 ID、调用方持有的 `std::optional<meldra::input::Binding>` 和 LU 宽度。
未绑定使用 nullopt，不能传入无效主键。MeasureKeybind 会报告确保取消入口可操作的最小宽度。

## 操作与结果

点击或用 Enter/Space 激活，先等待已有按键松开，再录入一个主键和修饰组合。
支持现有 Key 枚举中的实体键、五个鼠标键，以及单独的左右修饰键；不支持按键序列或滚轮。
组合键在全部按键松开后提交，Esc 取消，尾部 × 在平时清除、录入期间取消。
鼠标键只在录入主区域内接受，外部点击取消且不穿透。失焦、禁用、裁剪、省略或销毁会结束捕获。

KeybindResult 的 phase 是持续状态；started/submitted/cancelled/cleared 是当帧事件。
changed 仅在实际值变化时为真；录入相同值仍 submitted，但 changed=false。
清除独立于提交。禁用与只读字段不能录入或清除。language 可选择中英文提示与键名。
clearable=false 仅关闭清除，录入状态的取消入口仍然可用。

## 输入归属

每个 Runtime 只允许一个捕获所有者。控件使用引擎活动项与按键所有权；不轮询平台、不另取事件队列。
`Runtime::InputState()` 返回引擎本帧已处理的输入快照，包含 focused、textEditing、bindingCapture
和 bindingInputBlocked。RenderFrame.hostEffects 同步暴露后两项；宿主应据此阻断业务输入。
bindingInputBlocked 包含录入结束后的释放屏蔽，不能仅在 submitted 那一帧跳过业务判断。

业务触发应在绘制之外处理；UI 消失时仍需推进 Runtime 帧和业务输入判断。
`input::Matches` 严格匹配修饰键，失焦或绑定录入屏蔽时返回 false。
它不是全局快捷键注册器，不会自动阻止宿主另外轮询的输入源。

## 数据与扩展边界

Binding 由主键的 Key/MouseButton 变体和 Modifiers 构成。
`BindingIdentifier` / `ParseBinding` 提供中立配置标识，例如 `mouse:Right`、`keyboard:K:ctrl`。
未知键、重复修饰键、无效枚举和汇总伪键会被拒绝；持久化不能保存本地化显示文字或枚举序号。
未绑定的配置表达由调用方负责，例如 JSON null。

Hold/Toggle、功能作用域、重复绑定和保留键均由业务层处理。

可编译组合见 samples/recipes/Settings.h；交互演示位于 component-demo 的输入页面。
