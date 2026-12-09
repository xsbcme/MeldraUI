# VioletUI 0.12.0 · 表单、输入与选择

**中文** | [English](api-forms.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- Input(buffer,width,options) 返回 InputResult，changed/submitted/cleared 独立；无 Options 重载只返回 bool changed。Textarea 的 Enter 换行。
- InputNumber 的 commitOnEnter 不等于失焦提交；step=0 不画步进按钮。Slider 区间和宽度是位置参数，不存在 SliderOptions。
- Select 用 optional<int>，每项 value/id 唯一，未知值保留；选择框宽度不包含独立清空按钮。
- Form 管配置与禁用继承；FormItem 有 content/measure 插槽，required/status/help/message 只展示调用方状态，不内置校验。
- Keybind 编辑调用方持有的可空 Binding；点击录入、松开提交、Esc 取消。录入与释放屏蔽由 Runtime 统一管理；Hold/Toggle 和冲突校验属于业务。
- ColorSwatch 只展示；ColorPicker 内嵌编辑；ColorField 组合字段和 Popover。ColorRgba 由调用方持有，颜色/透明度为有限 0..1；不会被动量化。alpha=false 仅禁止 Alpha 编辑，仍显示实际透明效果。
- ColorField width=0 绘制时填充可用宽度，测量时取 220 LU；MeasureColorField 只测收起字段，FormItem.measure 接收实际分配宽度。showHex 仅控制收起字段；窄空间自动省略 HEX，保留色块、透明度和箭头。popupWidth/popupMaxHeight 包含内边距。
- HEX 接受 #RRGGBB 或 #RRGGBBAA（RGBA 顺序）；6 位保留精确 Alpha，alpha=false 拒绝 8 位。HEX/通道草稿 Enter 或失焦校验，非法值不提交；Esc 先恢复草稿，再次 Esc 关闭。合法修改立即生效，关闭不回滚。readOnly 可展开查看，disabled/祖先禁用不可打开或编辑。
- InputOptions.prefixIcon 为可选 IconName 装饰；搜索框使用 IconName::Search，不自动筛选或触发命令。MeasureInput 与 Input 传同一份选项。

## violet_ui/widgets/Input.h

```cpp
#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct InputOptions
{
    std::string_view placeholder;
    bool readOnly = false, password = false, clearable = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
    std::optional<IconName> prefixIcon; // Drawn inside the field before editable text.
};
struct InputResult
{
    bool changed = false;   // Actual buffer change, including native Escape restoration.
    bool submitted = false; // Enter; independent of changed. Read-only fields never submit.
    bool cleared = false;
};
ControlSize MeasureInput(Context &ui, float width, const InputOptions &options = {});
InputResult Input(Context &ui, const char *id, std::span<char> buffer, float width,
                  const InputOptions &options);
// Inside DrawMenu/StyleScope. Writable zero-terminated buffer; true on each edit.
bool Input(Context &ui, const char *id, std::span<char> buffer, float width);
} // namespace violet_ui
```

## violet_ui/widgets/Textarea.h

```cpp
#pragma once
#include "Input.h"
namespace violet_ui
{
struct TextareaOptions
{
    float height = 96; // LU; native editor owns selection, IME and scrolling.
    bool readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
};
ControlSize MeasureTextarea(Context &ui, float width, const TextareaOptions &options = {});
// Enter inserts a newline. True only when the caller's buffer actually changes.
bool Textarea(Context &ui, const char *id, std::span<char> buffer, float width,
              const TextareaOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/InputNumber.h

```cpp
#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <optional>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct InputNumberOptions
{
    bool commitOnEnter = false; // Keep native edit text private; update the public value only on Enter.
    std::optional<double> minimum, maximum;
    double step = 0;   // 0 hides step buttons; integer overload requires integer bounds/step.
    int precision = 2; // Float display and committed rounding, 0..9.
    bool readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
};
ControlSize MeasureInputNumber(Context &ui, float width, const InputNumberOptions &options = {});
// Inside DrawMenu/StyleScope. No stepping buttons; true when the caller-owned value changes.
bool InputNumber(Context &ui, const char *id, int &value, float width);
bool InputNumber(Context &ui, const char *id, float &value, float width);
bool InputNumber(Context &ui, const char *id, int &value, float width, const InputNumberOptions &options);
bool InputNumber(Context &ui, const char *id, float &value, float width, const InputNumberOptions &options);
} // namespace violet_ui
```

## violet_ui/widgets/Keybind.h

```cpp
#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <meldra/input/Binding.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
enum class KeybindLanguage
{
    Chinese,
    English
};
enum class KeybindPhase
{
    Idle,
    Arming,
    Listening,
    WaitingRelease
};
struct KeybindOptions
{
    bool allowKeyboard = true, allowMouse = true, allowModifiers = true, allowModifierOnly = true;
    bool clearable = true, readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
    KeybindLanguage language = KeybindLanguage::Chinese;
};
struct KeybindResult
{
    KeybindPhase phase = KeybindPhase::Idle;
    bool started = false, submitted = false, changed = false, cleared = false, cancelled = false;
    bool rejected = false;
};
// Pure display formatting; persistence uses input::BindingIdentifier, never this localized text.
std::string FormatBinding(const meldra::input::Binding &binding,
                          KeybindLanguage language = KeybindLanguage::Chinese);
ControlSize MeasureKeybind(Context &ui, float width, const KeybindOptions &options = {});
// Caller owns value. Click/Enter starts; Escape cancels. Initial held keys are ignored.
// Commit after release; rebinding the same value submits without changed. Clearing is separate.
// Runtime::InputState/RenderFrame::hostEffects report capture and its release barrier.
KeybindResult Keybind(Context &ui, const char *id, std::optional<meldra::input::Binding> &value, float width,
                      const KeybindOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Switch.h

```cpp
#pragma once
#include "ControlSize.h"
#include <violet_ui/Context.h>
namespace violet_ui
{
// Pure measurement in DrawMenu/StyleScope. Allocates a full field-height hit target.
ControlSize MeasureSwitch(Context &ui);
// Owns only its hit area, track and knob. Caller owns value and accompanying label/layout.
bool Switch(Context &ui, const char *id, bool &value);
} // namespace violet_ui
```

## violet_ui/widgets/Slider.h

```cpp
#pragma once
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
// Inside DrawMenu/StyleScope. Native continuous drag/navigation, no input popup. True on changes.
// LU width; minimum 40. Numeric badge is omitted below 100 LU to preserve an operable track.
ControlSize MeasureSlider(Context &ui);
bool Slider(Context &ui, const char *id, int &value, int min, int max, float width);
bool Slider(Context &ui, const char *id, float &value, float min, float max, float width);
} // namespace violet_ui
```

## violet_ui/widgets/Checkbox.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct CheckboxOptions
{
    bool disabled = false;
    bool indeterminate = false; // Visual only; caller derives this from its selection model.
    float width = 0;            // LU; 0 uses natural width, bounded by available content.
};
ControlSize MeasureCheckbox(Context &ui, std::string_view label);
// Release/keyboard activation toggles the caller-owned value. True on change.
bool Checkbox(Context &ui, const char *id, std::string_view label, bool &value,
              const CheckboxOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Radio.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct RadioOptions
{
    bool disabled = false;
    float width = 0;
};
ControlSize MeasureRadio(Context &ui, std::string_view label);
// True only when an unselected option is activated. Caller owns the selection value.
bool Radio(Context &ui, const char *id, std::string_view label, bool selected,
           const RadioOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Segmented.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct SegmentedItem
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct SegmentedOptions
{
    bool disabled = false;
    bool vertical = false; // Horizontal automatically becomes vertical when labels cannot fit.
};
ControlSize MeasureSegmented(Context &ui, std::span<const SegmentedItem> items, float width,
                             const SegmentedOptions &options = {});
// width is LU; 0 fills available content. Does not own pages or silently select an unknown value.
bool Segmented(Context &ui, const char *id, std::span<const SegmentedItem> items, int &selected,
               float width = 0, const SegmentedOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/ColorPicker.h

```cpp
#pragma once
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ColorRgba.h>
#include <violet_ui/widgets/ControlSize.h>

namespace violet_ui
{
struct ColorPickerOptions
{
    bool disabled = false;
    bool alpha = true;     // False hides opacity editing and preserves the caller's alpha.
    bool readOnly = false; // Inspect all values; editing disabled without dimming the preview.
    ColorLanguage language = ColorLanguage::Chinese;
};
// Pure measurement in LU at the supplied width; 0 measures the product's preferred width.
ControlSize MeasureColorPicker(Context &ui, float width = 0, const ColorPickerOptions &options = {});
// Inline SV/hue, labeled opaque/actual-alpha previews, HEX, 0..255 channels and opacity slider.
// HEX accepts #RRGGBB (preserves alpha) or #RRGGBBAA (requires alpha=true).
// Text drafts commit on Enter/blur; invalid text never changes value. Escape restores a draft first.
// width is LU; 0 fills available content, respecting the minimum readable width.
// Requires finite components in 0..1. True only when the caller-owned color actually changes.
bool ColorPicker(Context &ui, const char *id, ColorRgba &value, float width = 0,
                 const ColorPickerOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/CheckboxGroup.h

```cpp
#pragma once
#include <string_view>
#include <vector>
#include <violet_ui/widgets/Checkbox.h>
namespace violet_ui
{
struct CheckboxOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct CheckboxGroupOptions
{
    bool disabled = false;
    bool vertical = false;
    bool wrap = true;
    float gap = -1; // LU; -1 inherits Theme, 0 removes the gap.
};
ControlSize MeasureCheckboxGroup(Context &ui, std::span<const CheckboxOption> items, float width,
                                 const CheckboxGroupOptions &options = {});
// Unknown values are retained, allowing the caller to filter visible options without losing selection.
bool CheckboxGroup(Context &ui, const char *id, std::span<const CheckboxOption> items,
                   std::vector<int> &selected, const CheckboxGroupOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/RadioGroup.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/widgets/Radio.h>
namespace violet_ui
{
struct RadioOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct RadioGroupOptions
{
    bool disabled = false;
    bool vertical = false;
    bool wrap = true;
    float gap = -1; // LU; -1 inherits Theme, 0 removes the gap.
};
ControlSize MeasureRadioGroup(Context &ui, std::span<const RadioOption> items, float width,
                              const RadioGroupOptions &options = {});
// An unknown selected value renders no selection; drawing never silently selects an option.
bool RadioGroup(Context &ui, const char *id, std::span<const RadioOption> items, int &selected,
                const RadioGroupOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Form.h

```cpp
#pragma once
#include <functional>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class LabelPosition
{
    Auto,
    Left,
    Top
};
struct FormOptions
{
    bool disabled = false;
    LabelPosition labelPosition = LabelPosition::Auto;
    float labelWidth = 0; // Logical units; 0 uses the product's responsive allocation.
    float itemGap = -1;   // LU; -1 inherits Theme, 0 removes the gap.
};
// Borrowed synchronous scope passed to Form's content slot. Never retain it past the callback.
class FormContext
{
  public:
    Context &Ui() const
    {
        return ui_;
    }
    const FormOptions &Options() const
    {
        return options_;
    }
    FormContext(const FormContext &) = delete;
    FormContext &operator=(const FormContext &) = delete;

  private:
    FormContext(Context &ui, const FormOptions &options) : ui_(ui), options_(options)
    {
    }
    Context &ui_;
    const FormOptions &options_;
    friend void Form(Context &, const char *, const FormOptions &,
                     const std::function<void(FormContext &)> &);
};
// Inside DrawMenu/StyleScope. Supplies defaults and disabled state; no implicit data/model registry.
// Entire content runs once. Data and cross-field logic remain explicit caller-owned C++ values.
void Form(Context &ui, const char *id, const FormOptions &options,
          const std::function<void(FormContext &)> &content);
} // namespace violet_ui
```

## violet_ui/components/FormItem.h

```cpp
#pragma once
#include "Form.h"
#include <functional>
#include <optional>
#include <string_view>
#include <violet_ui/widgets/ControlSize.h>
#include <violet_ui/widgets/FieldStatus.h>
namespace violet_ui
{
struct FormItemOptions
{
    float contentHeight = 0; // LU; positive overrides measure; 0 uses measure or the native field height.
    std::optional<LabelPosition> labelPosition;
    std::optional<float> labelWidth;
    bool disabled = false;
    bool required = false; // Marker only; validation remains with the caller.
    FieldStatus status = FieldStatus::Default;
    std::string_view help, message; // message overrides help; borrowed for this call only.
};
struct FormItemSlots
{
    std::function<void(float contentWidth)> content;
    // Optional pure measurement at the actual allocated LU width, once before content.
    // Only preferred.height is used. Never draw controls or change caller data here.
    std::function<ControlSize(float contentWidth)> measure;
};
// Optional wrapped label and default content slot. Content runs once and may combine controls.
// Inherits Form defaults; item label options override them. Disabled Form always disables descendants.
// No binding, validation registry, label-to-input focus inference or implicit whole-item click.
void FormItem(FormContext &form, const char *id, std::string_view label,
              const std::function<void(float contentWidth)> &content, const FormItemOptions &options = {});
void FormItem(FormContext &form, const char *id, std::string_view label, const FormItemSlots &slots,
              const FormItemOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Select.h

```cpp
#pragma once
#include <optional>
#include <span>
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
#include <violet_ui/widgets/FieldStatus.h>
namespace violet_ui
{
struct SelectOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct SelectOptions
{
    std::string_view placeholder = "请选择";
    float maxHeight = 280;
    bool clearable = false, disabled = false, readOnly = false;
    FieldStatus status = FieldStatus::Default;
};
// Pure measurement; explicit available LU width. Readable minimum may overflow a tiny parent.
ControlSize MeasureSelect(Context &ui, float width, const SelectOptions &options = {});
// nullopt is empty; unknown values are preserved and display the placeholder. No model copy.
// Width=0 uses available LU width. True only when selection/clear changes the caller's value.
// Popup outer width matches the selection field; a separate clear button is excluded.
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width = 0, const SelectOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/ColorRgba.h

```cpp
#pragma once

namespace violet_ui
{
// Caller-owned normalized RGB and opacity. No automatic color-space conversion.
struct ColorRgba
{
    float r = 1, g = 1, b = 1, a = 1;
    bool operator==(const ColorRgba &) const = default;
};
enum class ColorLanguage
{
    Chinese,
    English
};
} // namespace violet_ui
```

## violet_ui/widgets/ColorSwatch.h

```cpp
#pragma once
#include "ColorRgba.h"
#include "ControlSize.h"
#include <violet_ui/Context.h>

namespace violet_ui
{
enum class ColorSwatchMode
{
    Split, // Left: opaque RGB. Right: actual opacity over a checkerboard.
    Opaque,
    Alpha
};
struct ColorSwatchOptions
{
    ColorSwatchMode mode = ColorSwatchMode::Split;
    bool disabled = false;
};
// Pure measurement. Both dimensions are finite positive LU, never available-space sentinels.
ControlSize MeasureColorSwatch(Context &ui, float width, float height,
                               const ColorSwatchOptions &options = {});
// Display only; no input, ID, popup or business state. Finite normalized components required.
void ColorSwatch(Context &ui, const ColorRgba &value, float width, float height,
                 const ColorSwatchOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/ColorField.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/widgets/ColorPicker.h>
#include <violet_ui/widgets/FieldStatus.h>

namespace violet_ui
{
struct ColorFieldOptions
{
    bool disabled = false;
    bool readOnly = false; // Opens an inspection popup; cannot edit.
    bool alpha = true;     // Editing policy only: previews always show actual opacity.
    bool showHex = true;   // Hidden automatically when the closed field is too narrow.
    FieldStatus status = FieldStatus::Default;
    std::string_view label; // Popup heading; empty uses the localized default.
    ColorLanguage language = ColorLanguage::Chinese;
    float popupWidth = 350, popupMaxHeight = 640; // LU, including Popover padding.
};
// Pure measurement of the CLOSED field only. Width 0 measures a preferred width of 220 LU.
ControlSize MeasureColorField(Context &ui, float width = 0, const ColorFieldOptions &options = {});
// Width 0 fills available content; minimum width preserves swatch, opacity and open affordance.
// Caller owns value. True only on actual accepted edits; closing never rolls back accepted values.
// Disabled (including ancestor Form) cannot open. Read-only can inspect. Stable id required.
bool ColorField(Context &ui, const char *id, ColorRgba &value, float width = 0,
                const ColorFieldOptions &options = {});
} // namespace violet_ui
```
