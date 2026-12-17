# VioletUI 0.13.0 · 产品菜单与容器

**中文** | [English](api-containers.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- DrawMenu 的 Page 包含 id/title/description/icon，MenuOptions 提供 movable/resizable/minimum/footerText，overlay 回调在页面之后。
- Card 的 sizeLU 传逻辑尺寸，header/body/footer 各最多一次，正文独立滚动。自动页脚高度首次用上一帧结果，可显式给 footerHeight。
- 产品 Scrollbar 复用通用层：4 LU、hover 显示，每个启用轴在正文视口外固定预留 8 LU 轨道，无需调用方补边距。Collapse 的开关状态由调用方持有。
- MenuOptions.pageScroll 默认 true；固定标签页使用 false，由 Tabs.height=0.f 管理正文滚动。Card 中同样使用 bodyScroll=false，避免嵌套外层滚动。

## violet_ui/Menu.h

```cpp
#pragma once
#include "Context.h"
#include "widgets/Icon.h"
#include <functional>
#include <meldra/containers/Container.h>
#include <meldra/core/Types.h>
#include <span>
#include <string_view>
namespace violet_ui
{
struct Page
{
    const char *id;
    std::string_view title, description;
    IconName icon = IconName::Grid;
};
struct MenuState
{
    int selectedPage = 0;
    meldra::containers::Placement placement;
};
struct MenuOptions
{
    bool movable = true;
    bool resizable = true;
    meldra::geometry::Size minimum{360, 300};
    std::string_view footerText; // Borrowed for this call; fixed below navigation. Empty hides the footer.
    bool pageScroll = true; // false: bounded page viewport; the page owns scrolling (e.g. Tabs.height=0).
};
// Caller owns page selection and all business data. Callback draws exactly one selected page.
// Call inside Runtime::BeginFrame/FrameScope::End. The caller owns window and device submission.
void DrawMenu(Context &ui, const char *instanceId, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage, const MenuOptions &options = {},
              const std::function<void(Context &)> &drawOverlays = {});
} // namespace violet_ui
```

## violet_ui/Layout.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/layout/DrawLayout.h>
#include <violet_ui/Context.h>
namespace violet_ui
{
// Local LU boxes; callback starts at child border. Border anchor composes an already placed child.
void DrawLayout(Context &ui, meldra::layout::Node &root, const meldra::layout::DrawChild &drawChild,
                meldra::layout::LayoutAnchor anchor = meldra::layout::LayoutAnchor::Margin);
} // namespace violet_ui
```

## violet_ui/containers/Card.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <optional>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct CardSlots
{
    std::function<void()> header;
    std::function<void()> body;
    std::function<void()> footer;
};
struct CardOptions
{
    bool bodyScroll = true;
    // Reserved footer block height in LU, including its divider. Must be finite and nonnegative.
    // nullopt uses the previous rendered height; the first frame reserves zero. Width/content
    // changes settle one frame later; DPI changes discard the cached height. Slots are never replayed.
    std::optional<float> footerHeight;
};
// Header/footer keep their natural height; the body fills the remainder and may shrink to zero.
// Only the body scrolls, and only on overflow; otherwise the wheel reaches a scrolling ancestor.
// bodyScroll=false clips the body without scrolling and forwards the wheel to an ancestor.
// Slots run in header/body/footer order at most once. Fully clipped cards skip their slots;
// bodies below the native 4px minimum skip their callback/child. Oversized fixed slots are clipped by the
// card.
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots);
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options);
// Container component inside DrawMenu/StyleScope. sizeLU is the allocated drawing size.
// Empty title omits the header. Owns surface/padding/clipping; content supplies all controls/layout.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent);
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent, const CardOptions &options);
} // namespace violet_ui
```

## violet_ui/containers/Scrollbar.h

```cpp
#pragma once
#include <meldra/containers/Scrollbar.h>
#include <meldra/core/Types.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
using ScrollbarVisibility = meldra::containers::ScrollbarVisibility;
using ScrollbarOptions = meldra::containers::ScrollbarOptions;
using ScrollbarResult = meldra::containers::ScrollbarResult;

// Thin product adapter: supplies VioletUI colors and instance identity only.
// Geometry, overlay painting, hover policy and input belong to UiRuntime's shared Scrollbar.
ScrollbarResult Scrollbar(Context &ui, const char *id, meldra::geometry::Size size,
                          const std::function<void()> &content, const ScrollbarOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Collapse.h

```cpp
#pragma once
#include <vector>
#include <violet_ui/Context.h>
#include <violet_ui/components/CollapseItem.h>
namespace violet_ui
{
struct CollapseOptions
{
    bool disabled = false;
    bool accordion = false; // In this mode the caller must supply at most one expanded value.
};
// Expanded values belong to the caller. Unknown values are retained; opening in accordion mode replaces them.
bool Collapse(Context &ui, const char *id, std::span<const CollapseItem> items, std::vector<int> &expanded,
              const CollapseOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/CollapseItem.h

```cpp
#pragma once
#include <functional>
#include <string_view>
namespace violet_ui
{
// Borrowed synchronous slot; content is called only while its caller-owned value is expanded.
struct CollapseItem
{
    int value;
    const char *id;
    std::string_view label;
    std::function<void()> content;
    bool disabled = false;
};
} // namespace violet_ui
```
