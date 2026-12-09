# SlateUI 0.3.0 · Basic control subset

[中文](api-basic.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Only Button, Input and Select are available. Button uses ButtonOptions instead of VioletUI width/primary convenience overloads.
- Input returns bool changed without placeholder/clearable/InputResult; Select has no SelectOptions. Use Runtime.Draw().Text for labels.
- This product has no Form, Text, ColorPicker, Popover, Dialog, Message or Pagination. Report missing support rather than importing another product.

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
