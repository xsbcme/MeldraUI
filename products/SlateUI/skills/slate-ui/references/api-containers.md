# SlateUI 0.3.0 · 菜单与卡片

**中文** | [English](api-containers.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- Page 只有 id/title；DrawMenu 没有 MenuOptions、overlay 回调或 footerText。Card 只有标题与 body 插槽。
- sizeLU 从分配的逻辑尺寸传入，正文在卡片内独立滚动，不能假设有 VioletUI 的 CardSlots/CardOptions。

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
