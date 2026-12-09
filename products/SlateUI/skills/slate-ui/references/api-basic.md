# SlateUI 0.3.0 · 基础控件子集

**中文** | [English](api-basic.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- 只有 Button、Input 和 Select；Button 使用 ButtonOptions 而不是 VioletUI 的宽度/primary 便捷重载。
- Input 返回 bool changed，没有 placeholder/clearable/InputResult；Select 没有 SelectOptions。标签可用 Runtime.Draw().Text 绘制。
- 本产品没有 Form、Text、ColorPicker、Popover、Dialog、Message 或 Pagination；若用户需要，说明尚未实现，不能借用另一产品完成。

## slate_ui/widgets/Button.h

```cpp
#pragma once
#include <slate_ui/Context.h>
#include <string_view>
namespace slate_ui
{
struct ButtonOptions
{
    float width = 100;
    bool selected = false;
};
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options = {});
} // namespace slate_ui
```

## slate_ui/widgets/Input.h

```cpp
#pragma once
#include <slate_ui/Context.h>
#include <span>
namespace slate_ui
{
bool Input(Context &ui, const char *id, std::span<char> buffer, float width);
} // namespace slate_ui
```

## slate_ui/components/Select.h

```cpp
#pragma once
#include <optional>
#include <slate_ui/Context.h>
#include <span>
#include <string_view>
namespace slate_ui
{
struct SelectOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
// Minimal architecture probe: single selection, native keyboard and disabled options.
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width = 0);
} // namespace slate_ui
```
