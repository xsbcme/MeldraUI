# 颜色控件

**中文** | [English](Colors.en.md)

`ColorSwatch` 只绘制颜色；`ColorPicker` 是内嵌编辑面板；`ColorField` 组合收起字段与 Popover。应用持有 `ColorRgba`，所有通道必须有限且在 0..1 内；组件不执行保存或其他业务命令，不做颜色空间转换，不在被动绘制时量化浮点值。

```cpp
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/FormItem.h>

// Context 与颜色在多帧间持久化；在 DrawMenu/StyleScope 内调用。
violet_ui::ColorRgba accent{0.58f, 0.43f, 1.f, 0.8f};
// 每帧：
if (violet_ui::ColorField(ui, "accent", accent, 220, {.label = "强调颜色"}))
    settingsDirty = true; // 保存等业务工作在绘制之外执行。
```

## ColorFieldOptions

| 参数 | 默认值 | 语义 |
|---|---|---|
| disabled | false | 禁用打开与编辑；不能覆盖祖先 Form 的禁用 |
| readOnly | false | 可打开查看，内部不能修改；预览保留真实颜色 |
| alpha | true | 允许 Alpha 编辑；false 保留调用方 Alpha，仍预览透明效果 |
| showHex | true | 收起字段显示 HEX；空间不足自动省略，不影响展开编辑 |
| status | FieldStatus::Default | 继承表单状态；支持显式 Success/Warning/Error |
| label | 空 string_view | 弹层标题；空时按 language 使用默认标题；仅同步借用 |
| language | ColorLanguage::Chinese | 中文或 English，控制内置标题、说明与校验文字 |
| popupWidth | 350 | LU，包含内边距；受 Popover 工作区约束 |
| popupMaxHeight | 640 | LU，包含内边距；超出时沿用 Popover 滚动 |

`ColorField` 返回 bool，只表示本次调用颜色实际改变。width 为有限非负 LU；0 绘制时填充可用宽度、测量时采用 220 LU 首选值。小于最小宽度会提升至最小可操作宽度；窄字段保留色块、透明度和箭头，不缩小字号。`MeasureColorField` 只测收起字段，不执行内容或打开浮层，不把弹层高度计入表单。

色块左半为不透明 RGB，右半为棋盘底上的实际 Alpha 合成色。即使 Alpha 为 0，原色仍可辨认。收起 HEX 为大写 #RRGGBB，透明度单独显示百分比；展开后同时标明“不透明原色”和“实际透明效果”。

## ColorPickerOptions 与输入

`disabled=false`、`alpha=true` 与原接口兼容；新增 `readOnly=false`、`language=ColorLanguage::Chinese`。宽度 0 测量采用主题首选宽度，绘制填充可用空间，至少保留主题最小可读宽度；通道输入按实际宽度换行。选色面板不创建浮层。

- HEX 接受 #RRGGBB 或 #RRGGBBAA，8 位顺序为 RGBA。6 位保留精确 Alpha；alpha=false 拒绝 8 位，并提示六位格式。
- R/G/B/A 输入只接受 0–255 整数；Enter 或失焦校验并提交。未完成、超范围、非法输入保留草稿与错误提示，不改颜色。
- Esc 优先恢复正在编辑的草稿；再次 Esc 由 Popover 关闭。已接受的修改即时生效，关闭不回滚。
- 外部更新会同步非活动输入，活动草稿不被逐帧覆盖。禁用、页面省略后草稿不会在稍后意外提交。
- 透明度条与数值同步。关闭 Alpha 编辑隐藏编辑入口，不改变实际透明预览。
- 内部草稿和 HSV 记忆属于 Context 与稳定控件 ID，互不共享业务值；临时关闭、裁剪、失焦、销毁沿用原生浮层生命周期。

## ColorSwatchOptions

`mode=ColorSwatchMode::Split`，可选 `Opaque`（原色）、`Alpha`（实际透明效果）；`disabled=false`。`ColorSwatch(ui,color,width,height,options)` 没有 ID、输入或返回事件。`MeasureColorSwatch` 的 width/height 都为有限正 LU，0 不是特殊值。预览与绘制保持相同占位，祖先禁用透明度只应用一次。

## FormItem 与主题

```cpp
violet_ui::FormItem(form, "accent", "强调颜色", violet_ui::FormItemSlots{
    .content = [&](float width) {
        settingsDirty |= violet_ui::ColorField(ui, "value", accent, width, {.label = "强调颜色"});
    },
    .measure = [&](float width) { return violet_ui::MeasureColorField(ui, width); }
});
```

主题复用字段底色、边框、焦点、图标、Popover 与 `components.colorPicker` 的 minimumWidth/preferredWidth/channelMinimum/barWidth/gap/labelGap/previewHeight/checkerSize。组件不新增另一套主题或全局颜色管理器。完整声明及默认值见 [forms API](api/forms.md)，可编译模板见 [Overlays.h](../samples/recipes/Overlays.h)。
