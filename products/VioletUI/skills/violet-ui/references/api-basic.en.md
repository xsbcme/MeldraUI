# VioletUI 0.12.0 · Basic display and actions

[中文](api-basic.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Button returns release/keyboard activation; selected is independent of Primary emphasis. CloseButton reports intent without closing a business window.
- Text Fixed width accepts zero without becoming automatic. Configure Wrap, Ellipsis and Align separately. Avatar.texture takes a Runtime ImageHandle.
- Icon/Text are display primitives. Tag/Badge status colors come from the product Theme; they do not own routing.

## violet_ui/widgets/Text.h

```cpp
#pragma once
#include "ControlSize.h"
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class TextTone
{
    Normal,
    Muted,
    Primary,
    Success,
    Warning,
    Danger
};
enum class TextLayout
{
    Natural,    // Explicit newlines only.
    Wrap,       // Native plain-text word wrapping.
    SingleLine, // First line, clipped to the allocated width.
    Ellipsis    // First line, shortened at UTF-8 code point boundaries with "...".
};
enum class TextWidthMode
{
    Auto, // width=0 follows the standalone layout mode; positive width is an allocation.
    Fixed // width is an allocation, including zero. Use for layout-assigned rectangles.
};
enum class TextSize
{
    Inherit, // Keep the surrounding font scope.
    Body,
    Small,
    Title,
    Brand
};
enum class TextAlign
{
    Left,
    Center,
    Right
};
struct TextOptions
{
    TextTone tone = TextTone::Normal;
    TextLayout layout = TextLayout::Natural;
    float width = 0; // LU; positive = allocated width. Must be finite and nonnegative.
    TextWidthMode widthMode = TextWidthMode::Auto;
    TextSize size = TextSize::Inherit;
    TextAlign align = TextAlign::Left; // Align each line within the allocated width; no vertical positioning.
};
// Pure measurement in DrawMenu/StyleScope; returns LU, never submits an item or reads cursor/available space.
// Auto width=0 measures natural width. Fixed accepts zero and reserves one line without glyphs.
ControlSize MeasureText(Context &ui, std::string_view text, const TextOptions &options = {});
// Same layout calculation as MeasureText. With Auto width=0, Natural uses natural width; other modes
// use current available width. Fixed never reads available width, including at zero.
// Ignores the caller's wrap scope; inherits disabled alpha once. No state or ID.
void Text(Context &ui, std::string_view text, const TextOptions &options = {});
// Inside DrawMenu/StyleScope; wrapping follows the caller's current text-wrap scope.
// Kept for source compatibility, including Text(text, true). Plain text, no markup or rich text.
void Text(std::string_view text, bool muted = false);
} // namespace violet_ui
```

## violet_ui/widgets/Icon.h

```cpp
#pragma once
#include "ControlSize.h"
#include "Text.h"
namespace violet_ui
{
enum class IconName
{
    Close,
    Check,
    ChevronDown,
    ChevronLeft,
    ChevronRight,
    Search,
    Plus,
    Minus,
    Info,
    Warning,
    Error,
    Refresh,
    Settings,
    Folder,
    Grid,
    Menu,
    User,
    Sliders,
    Palette
};
struct IconOptions
{
    float size = 0;
    TextTone tone = TextTone::Normal;
};
ControlSize MeasureIcon(Context &ui, const IconOptions &options = {});
// Read-only vector glyph; no texture, font dependency or input capture.
void Icon(Context &ui, IconName name, const IconOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Button.h

```cpp
#pragma once
#include "ControlSize.h"
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class ButtonVariant
{
    Secondary,
    Primary
};
struct ButtonOptions
{
    float width = 100; // Logical units; 0 uses measured preferred width. Positive widths respect minimum.
    ButtonVariant variant = ButtonVariant::Secondary;
    bool selected = false; // Caller-owned state, independent of emphasis and activation.
};
// Pure measurement in DrawMenu/StyleScope: no item submission or state change.
ControlSize MeasureButton(Context &ui, std::string_view text);
// Stable ID is independent of text. True on release inside or native keyboard activation.
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options);
// Convenience form; primary affects emphasis only. Selection uses ButtonOptions.
bool Button(Context &ui, const char *id, std::string_view text, float width = 100, bool primary = false);
} // namespace violet_ui
```

## violet_ui/widgets/IconButton.h

```cpp
#pragma once
#include "Icon.h"
namespace violet_ui
{
struct IconButtonOptions
{
    float size = 0; // LU; 0 inherits Theme. Glyph size is independent of the hit area.
    bool background = false;
    bool selected = false;
    bool disabled = false;
};
ControlSize MeasureIconButton(Context &ui, const IconButtonOptions &options = {});
// Activation only; caller composes Tooltip and decides the action.
bool IconButton(Context &ui, const char *id, IconName icon, const IconButtonOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/CloseButton.h

```cpp
#pragma once
#include "ControlSize.h"
#include <violet_ui/Context.h>
namespace violet_ui
{
ControlSize MeasureCloseButton(Context &ui);
// Icon-only, neutral at rest; uses native release/keyboard activation and disabled ownership.
bool CloseButton(Context &ui, const char *id);
} // namespace violet_ui
```

## violet_ui/widgets/Avatar.h

```cpp
#pragma once
#include "ControlSize.h"
#include <meldra/core/Types.h>
#include <optional>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class AvatarShape
{
    Circle,
    Square
};
struct AvatarOptions
{
    float size = 32; // Exact square size in LU; finite and positive. Never shrinks the scoped font.
    AvatarShape shape = AvatarShape::Circle;
    // Borrowed, optional host texture. Must remain valid for this backend/device through rendering.
    // The host loads/uploads/releases it and handles device recovery. No file/network/GPU work here.
    std::optional<meldra::ImageHandle> texture;
    meldra::Vec2 uv0{0, 0}, uv1{1, 1}; // Finite UVs, including flipped regions; host chooses aspect/crop.
};
// Pure LU measurement in DrawMenu/StyleScope, with no item submission or resource access.
ControlSize MeasureAvatar(Context &ui, const AvatarOptions &options = {});
// Read-only: no activation, focus, selection, tooltip, or image loading. One noninteractive item.
// Stable ID is separate from fallback text. No state is stored; inherited disabled alpha applies once.
// Without texture, shows up to two UTF-8 code points of the first line (letters or Chinese); empty = "?".
// Text uses the scoped font, clips to a safe inset, and drops trailing code points if necessary.
// Circle images use a UV-mapped circular mesh with an alpha fringe, never a rectangular image mask.
void Avatar(Context &ui, const char *id, std::string_view text = "?", const AvatarOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Divider.h

```cpp
#pragma once
#include <violet_ui/Context.h>
namespace violet_ui
{
// Inside DrawMenu/StyleScope. Product separator with its own small vertical inset.
void Divider(Context &ui);
} // namespace violet_ui
```

## violet_ui/widgets/Tag.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class TagTone
{
    Neutral,
    Primary,
    Success,
    Warning,
    Danger
};
struct TagOptions
{
    TagTone tone = TagTone::Neutral;
};
// Read-only status text. Natural single-line width, clipped to available content; no close action.
void Tag(Context &ui, const char *id, std::string_view label, const TagOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Badge.h

```cpp
#pragma once
#include <functional>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct BadgeOptions
{
    bool dot = false;
    bool hidden = false;
    bool showZero = false;
    int max = 99;
};
// Caller owns count. Draws the synchronous content slot once, then attaches a count/dot to its top right.
// Reserves badge overhang in the surrounding layout. Does not fetch messages or handle content actions.
void Badge(Context &ui, const char *id, int count, const std::function<void()> &content,
           const BadgeOptions &options = {});
} // namespace violet_ui
```
