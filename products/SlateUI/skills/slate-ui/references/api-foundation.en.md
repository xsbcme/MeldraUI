# SlateUI 0.3.0 · Context and theme

[中文](api-foundation.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Theme contains this product Palette and fontSize/gap/padding/radius/controlHeight values; do not use VioletUI token/semantic/component structures.

## slate_ui/Context.h

```cpp
#pragma once
#include "Theme.h"
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace slate_ui
{
namespace detail
{
struct UiAccess;
}
class StyleScope;
class Context
{
  public:
    explicit Context(meldra::Runtime &runtime, meldra::FontHandle font = {});
    ~Context();
    Context(const Context &) = delete;
    Context &operator=(const Context &) = delete;
    const Theme &GetTheme() const;
    void SetTheme(const Theme &theme);
    const meldra::display::ScaleContext &Scale() const;
    meldra::Runtime &Runtime() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend class StyleScope;
    friend struct detail::UiAccess;
};
} // namespace slate_ui
```

## slate_ui/Style.h

```cpp
#pragma once
#include "Context.h"
namespace slate_ui
{
// Restores native font/style and enclosing same-instance DPI. Outermost exit keeps the frame DPI.
class StyleScope
{
  public:
    StyleScope(Context &ui, const meldra::display::DisplayMetrics &display);
    ~StyleScope();
    StyleScope(const StyleScope &) = delete;
    StyleScope &operator=(const StyleScope &) = delete;

  private:
    Context &ui_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace slate_ui
```

## slate_ui/Theme.h

```cpp
#pragma once
#include <meldra/core/Types.h>
#include <optional>
namespace slate_ui
{
struct Palette
{
    meldra::Color accent = meldra::Rgba8(16, 120, 145, 255),
                    background = meldra::Rgba8(233, 238, 241, 255);
    meldra::Color surface = meldra::Rgba8(255, 255, 255, 255),
                    field = meldra::Rgba8(245, 248, 250, 255);
    meldra::Color text = meldra::Rgba8(28, 45, 56, 255), muted = meldra::Rgba8(92, 110, 120, 255),
                    border = meldra::Rgba8(190, 204, 213, 255);
};
struct Theme
{
    Palette palette;
    float fontSize = 15, gap = 8, padding = 16, radius = 2, controlHeight = 30, borderWidth = 1;
    float menuWidth = 780, menuHeight = 520, railWidth = 154;
    std::optional<meldra::Color> hovered, pressed, selected;
};
} // namespace slate_ui
```
