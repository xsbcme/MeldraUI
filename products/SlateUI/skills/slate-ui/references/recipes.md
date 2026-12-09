# SlateUI · 用法与组合模板

**中文** | [English](recipes.en.md)

SlateUI 0.3.0 仅为独立浅色架构验证，提供 Button/Input/Select/Card/Menu 子集，不是完整第二组件库。

## 帧与状态

- Runtime、Context、MenuState 和业务值创建一次并跨帧保存。组件只返回意图或修改调用方值，业务命令在绘制外处理。
- 真实窗口中先转发输入，再 BeginFrame → DrawMenu → End → 提交 RenderFrame → Present。DrawMenu 自带 StyleScope；独立控件需 StyleScope 和实际容器。
- 使用系统当前窗口的 DPI 和客户区，所有组件尺寸传 LU；不要提供额外的应用缩放或把像素直接当 LU。示例 main 中固定显示参数仅用于无窗口验证。
- 稳定 ID 与显示文案分开；std::span/string_view 和插槽同步借用，不保存临时地址。Input 缓冲区可写、容量固定并含零结尾。
- SetTheme 使用 GetTheme 副本，需在本实例所有 StyleScope 之外调用。只修改本产品主题，不引入跨产品控件或全局主题。

## 参数与返回值

| 参数 | 约定 |
|---|---|
| `ui` | 所属产品 Context 的引用，绑定到一个 Runtime；不同产品类型不能互换。 |
| `id / instanceId` | 稳定且在作用域内唯一的零结尾 ID；不使用会变动的文案或排序下标。 |
| `width / sizeLU` | 96 DPI 基准 LU；0、负数继承值和最小宽度语义逐控件读取声明，不能统一假定。 |
| `buffer / value / state` | 调用方持有的可写数据；Input 缓冲区需含零结尾，optional<int> 区分 Select 空值。 |
| `options / spans / slots` | Options 为当前调用配置；跨度、文案视图与插槽只在同步调用中借用。 |
| `result` | 按具体函数区分激活、变化、提交和关闭；不是统一事件总线或双向绑定注册。 |

## 可组合模板

### 独立菜单与浅色主题

只组合 SlateUI 的 Menu/Card；Theme 副本在 StyleScope 外替换，不读取其他产品。

[Menu.h](../assets/recipes/Menu.h)

### 输入、选择与保存意图

用 Runtime.Drawing.Text 提供标签，组合 Input/Select/Button；不假设存在 Form 或双向绑定框架。

[Settings.h](../assets/recipes/Settings.h)

按原目录结构复制 assets，即可组合模板；`Recipes.cpp` 引用 `recipes/Menu.h`。`Frame.cpp` 是最小无图形设备样例。两者生成绘制数据，不创建窗口或呈现画面。

参数声明：[API](api-index.md)
