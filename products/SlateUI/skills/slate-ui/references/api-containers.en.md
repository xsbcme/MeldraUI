# SlateUI 0.3.0 · Menu and card

[中文](api-containers.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Page has id/title only. DrawMenu has no MenuOptions, overlay callback or footerText. Card provides a title and body slot only.
- Pass allocated logical sizeLU; the body scrolls within the card. Do not assume VioletUI CardSlots/CardOptions exist.

## slate_ui/Menu.h

```cpp
#pragma once
#include "Context.h"
#include <functional>
#include <meldra/containers/Container.h>
#include <meldra/core/Types.h>
#include <span>
#include <string_view>
namespace slate_ui
{
struct Page
{
    const char *id;
    std::string_view title;
};
struct MenuState
{
    int selectedPage = 0;
    meldra::containers::Placement placement;
};
void DrawMenu(Context &ui, const char *id, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage);
} // namespace slate_ui
```

## slate_ui/containers/Card.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <slate_ui/Context.h>
#include <string_view>
namespace slate_ui
{
// Minimal fixed-title/body composition. sizeLU comes directly from an allocated layout rectangle.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &body);
} // namespace slate_ui
```
