# VioletUI 0.12.0 · Context, theme and utilities

[中文](api-foundation.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Theme owns product primitives, semantics and component overrides; options affect the current call. Widgets.h is only an aggregate include.
- Context.Messages is instance-owned, never a global singleton. GetBuildInfo reports the product version and build-directory revision.

## violet_ui/Context.h

```cpp
#pragma once
#include "Theme.h"
#include "components/Message.h"
#include <meldra/geometry/Geometry.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace violet_ui
{
namespace style
{
struct ResolvedTheme;
struct ThemeAccess;
} // namespace style
namespace detail
{
struct UiAccess;
class MenuSurfaceScope;
} // namespace detail
class StyleScope;
struct CardSlots;
struct CardOptions;
class Context
{
  public:
    // Runtime must outlive this product context; all access is on the runtime's UI thread.
    explicit Context(meldra::Runtime &runtime, meldra::FontHandle font = {});
    ~Context();
    Context(const Context &) = delete;
    Context &operator=(const Context &) = delete;
    const meldra::display::ScaleContext &Scale() const;
    MessageService &Messages();
    bool HasMenuSurface() const;
    meldra::geometry::Rect MenuBounds() const;
    void SetTheme(const Theme &theme);
    const Theme &GetTheme() const;
    meldra::Runtime &Runtime() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend struct detail::UiAccess;
    friend struct style::ThemeAccess;
    friend class detail::MenuSurfaceScope;
    friend class StyleScope;
    friend void Card(Context &, const char *, meldra::Vec2, const CardSlots &, const CardOptions &);
};
} // namespace violet_ui
```

## violet_ui/Style.h

```cpp
#pragma once
#include "Context.h"

namespace violet_ui
{
// Use between NewFrame/Render, around balanced window and widget scopes.
// Applies this instance's Theme once at the supplied system DPI; restores font/style on exit.
// Nested scopes also restore the enclosing scale. Outermost exit keeps the latest frame DPI snapshot.
// BeginDisabled may surround this scope or be nested inside it. Context must outlive the scope.
// SetTheme is not allowed until all scopes for that instance have ended.
class StyleScope
{
  public:
    StyleScope(Context &ui, const meldra::display::DisplayMetrics &display);
    ~StyleScope();
    StyleScope(const StyleScope &) = delete;
    StyleScope &operator=(const StyleScope &) = delete;
    StyleScope(StyleScope &&) = delete;
    StyleScope &operator=(StyleScope &&) = delete;

  private:
    Context &ui_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace violet_ui
```

## violet_ui/Theme.h

```cpp
#pragma once
#include <meldra/core/Types.h>
#include <optional>

namespace violet_ui
{
// Product-owned source colors. Packed RGBA is unscaled and does not include disabled/host alpha.
struct Palette
{
    meldra::Color primary = meldra::Rgba8(150, 140, 255, 255);
    meldra::Color shell = meldra::Rgba8(12, 12, 17, 255), background = meldra::Rgba8(20, 20, 28, 255);
    meldra::Color surface = meldra::Rgba8(26, 26, 35, 255), control = meldra::Rgba8(35, 35, 46, 255);
    meldra::Color border = meldra::Rgba8(47, 47, 61, 255), text = meldra::Rgba8(206, 206, 224, 255);
    meldra::Color muted = meldra::Rgba8(128, 128, 150, 255), onPrimary = meldra::Rgba8(240, 239, 255, 255);
    meldra::Color success = meldra::Rgba8(100, 205, 165, 255), warning = meldra::Rgba8(235, 188, 102, 255);
    meldra::Color danger = meldra::Rgba8(230, 119, 139, 255);
    meldra::Color checkerDark = meldra::Rgba8(42, 42, 54, 255), checkerLight = meldra::Rgba8(72, 72, 87, 255);
};
// All dimensions are logical units at 96 DPI. The display adapter alone applies system DPI.
struct SpacingTokens
{
    float xxs = 4, xs = 6, sm = 8, md = 12, lg = 16, xl = 24;
};
struct TypographyTokens
{
    float body = 15, small = 12, title = 22, brand = 32;
};
struct RadiusTokens
{
    float xs = 3, sm = 4, md = 6, lg = 12, xl = 14;
};
struct BorderTokens
{
    float width = 1, focusWidth = 2, iconWidth = 1.5f;
};
struct StateTokens
{
    float disabledAlpha = 0.6f;
};
struct MotionTokens
{
    float response = 14;
}; // 0 means immediate feedback, no animation.

// nullopt derives from Palette, including hover/press/focus and native ImGui controls.
// An explicit value remains fixed when its source palette changes; reset() restores inheritance.
struct TonalColors
{
    std::optional<meldra::Color> surface, border;
};
struct StatusColors
{
    TonalColors neutral, primary, success, warning, error;
};
struct SemanticColors
{
    // Shared by Tag, Alert and Message; nullopt derives from the corresponding semantic tone.
    StatusColors status;
    std::optional<meldra::Color> onPrimary;
    std::optional<meldra::Color> selected, selectedHovered, selectedPressed, selectedBorder;
    std::optional<meldra::Color> textSelection;
    std::optional<meldra::Color> avatarSurface, avatarBorder;
    std::optional<meldra::Color> accent;
    std::optional<meldra::Color> shell;
    std::optional<meldra::Color> body;
    std::optional<meldra::Color> card;
    std::optional<meldra::Color> element;
    std::optional<meldra::Color> border;
    std::optional<meldra::Color> text;
    std::optional<meldra::Color> muted;
    std::optional<meldra::Color> hovered;
    std::optional<meldra::Color> pressed;
    std::optional<meldra::Color> primary;
    std::optional<meldra::Color> primaryHovered;
    std::optional<meldra::Color> primaryPressed;
    std::optional<meldra::Color> toggleHovered;
    std::optional<meldra::Color> togglePressed;
    std::optional<meldra::Color> knob;
    std::optional<meldra::Color> success;
    std::optional<meldra::Color> warning;
    std::optional<meldra::Color> error;
    std::optional<meldra::Color> tooltipSurface;
    std::optional<meldra::Color> popoverSurface;
    std::optional<meldra::Color> colorCheckerDark;
    std::optional<meldra::Color> colorCheckerLight;
    std::optional<meldra::Color> scrollbarTrack;
    std::optional<meldra::Color> scrollbarThumb;
    std::optional<meldra::Color> scrollbarHovered;
    std::optional<meldra::Color> scrollbarActive;
    std::optional<meldra::Color> navigationSelected;
    std::optional<meldra::Color> navigationHovered;
    std::optional<meldra::Color> navigationPressed;
    std::optional<meldra::Color> frameHovered;
    std::optional<meldra::Color> frameActive;
    std::optional<meldra::Color> focus;
    std::optional<meldra::Color> messageSurface;
    std::optional<meldra::Color> loadingBackdrop;
    std::optional<meldra::Color> dialogSurface;
    std::optional<meldra::Color> dialogBackdrop;
};

// Per-component overrides inherit the common tokens unless explicitly supplied.
struct ControlStyle
{
    std::optional<float> height;
    std::optional<float> paddingX;
    std::optional<float> paddingY;
    std::optional<float> radius;
    std::optional<float> itemGap;
};
struct MenuStyle
{
    std::optional<float> width;
    std::optional<float> height;
    std::optional<float> railWidth;
    std::optional<float> headerHeight;
    std::optional<float> radius;
    std::optional<float> brandTop;
    std::optional<float> brandSize;
    std::optional<float> navigationTop;
    std::optional<float> navigationBottom;
    std::optional<float> headingX;
    std::optional<float> headingY;
    std::optional<float> descriptionY;
    std::optional<float> contentInset;
    std::optional<float> contentPadding;
    std::optional<float> contentBottom;
};
struct NavigationStyle
{
    std::optional<float> itemSize;
    std::optional<float> gap;
    std::optional<float> radius;
    std::optional<float> markerInset;
    std::optional<float> markerWidth;
    std::optional<float> markerHeight;
};
struct CardStyle
{
    std::optional<float> padding;
    std::optional<float> radius;
};
struct ButtonStyle
{
    std::optional<float> height;
    std::optional<float> minimumWidth;
    std::optional<float> preferredWidth;
    std::optional<float> radius;
    std::optional<float> paddingX;
    std::optional<float> paddingY;
};
struct CloseButtonStyle
{
    std::optional<float> size, glyphSize, radius;
};
struct ToggleStyle
{
    std::optional<float> width;
    std::optional<float> trackHeight;
    std::optional<float> knobRadius;
};
struct FormStyle
{
    std::optional<float> breakpoint;
    std::optional<float> fieldWidth;
    std::optional<float> labelGap;
    std::optional<float> stackedLabelGap;
    std::optional<float> itemGap;
};
struct ChoiceStyle
{
    std::optional<float> boxSize;
    std::optional<float> gap;
    std::optional<float> radius;
    std::optional<float> paddingY;
};
struct SliderStyle
{
    std::optional<float> trackHeight;
    std::optional<float> thumbRadius;
    std::optional<float> grabSize;
    std::optional<float> valueGap;
    std::optional<float> valuePadding;
    std::optional<float> valueBreakpoint;
    std::optional<float> minimumWidth;
    std::optional<float> preferredWidth;
    std::optional<float> radius;
};
struct SelectionStyle
{
    std::optional<float> padding;
    std::optional<float> gap;
    std::optional<float> radius;
    std::optional<float> itemRadius;
    std::optional<float> itemPadding;
    std::optional<float> minimumWidth;
};
struct TabsStyle
{
    std::optional<float> gap;
    std::optional<float> radius;
    std::optional<float> padding;
    std::optional<float> contentGap;
    std::optional<float> indicatorWidth;
};
struct TableStyle
{
    std::optional<float> rowHeight, headerHeight, paddingX, paddingY, sectionGap;
};
struct CollapseStyle
{
    std::optional<float> indent;
    std::optional<float> gap;
    std::optional<float> radius;
    std::optional<float> labelInset;
    std::optional<float> endPadding;
    std::optional<float> iconInset;
};
struct ProgressStyle
{
    std::optional<float> trackHeight;
    std::optional<float> valueGap;
    std::optional<float> valuePadding;
    std::optional<float> valueBreakpoint;
};
struct ColorPickerStyle
{
    std::optional<float> minimumWidth;
    std::optional<float> preferredWidth;
    std::optional<float> channelMinimum;
    std::optional<float> barWidth;
    std::optional<float> gap;
    std::optional<float> labelGap;
    std::optional<float> previewHeight;
    std::optional<float> checkerSize;
};
struct PopoverStyle
{
    std::optional<float> radius;
    std::optional<float> boundaryPadding;
    std::optional<float> padding;
};
struct TooltipStyle
{
    std::optional<float> paddingX;
    std::optional<float> paddingY;
    std::optional<float> radius;
    std::optional<float> boundaryPadding;
};
struct AvatarStyle
{
    std::optional<float> borderWidth;
    std::optional<float> textInset;
};
struct TagStyle
{
    std::optional<float> minimumWidth;
    std::optional<float> height;
    std::optional<float> paddingX;
    std::optional<float> paddingY;
    std::optional<float> radius;
};
struct BadgeStyle
{
    std::optional<float> dotSize;
    std::optional<float> height;
    std::optional<float> paddingX;
    std::optional<float> paddingY;
};
struct DividerStyle
{
    std::optional<float> gap;
};
struct ChoiceGroupStyle
{
    std::optional<float> gap;
};
struct MessageStyle
{
    std::optional<float> width, padding, gap, inset, radius;
    std::optional<float> iconSize, iconGap; // Zero iconSize hides the status icon and its gap.
};
struct PaginationStyle
{
    std::optional<float> itemSize, gap, radius, paddingX, jumperWidth;
};
struct DialogStyle
{
    std::optional<float> padding, headerHeight, footerHeight, radius, sectionGap;
};
struct ComponentStyles
{
    struct IconStyle
    {
        std::optional<float> size, buttonSize;
    } icon;
    struct SpinnerStyle
    {
        std::optional<float> size, stroke;
    } spinner;
    struct FeedbackStyle
    {
        std::optional<float> padding, gap, radius;
    } feedback;
    ControlStyle control;
    MenuStyle menu;
    NavigationStyle navigation;
    CardStyle card;
    ButtonStyle button;
    CloseButtonStyle closeButton;
    ToggleStyle toggle;
    FormStyle form;
    ChoiceStyle choice;
    SliderStyle slider;
    SelectionStyle selection;
    TabsStyle tabs;
    TableStyle table;
    CollapseStyle collapse;
    ProgressStyle progress;
    ColorPickerStyle colorPicker;
    PopoverStyle popover;
    TooltipStyle tooltip;
    AvatarStyle avatar;
    TagStyle tag;
    BadgeStyle badge;
    DividerStyle divider;
    ChoiceGroupStyle choiceGroup;
    MessageStyle message;
    PaginationStyle pagination;
    DialogStyle dialog;
};
// A copyable product configuration, with no ImGui context, GPU resources or mutable global state.
// Edit a copy and call Context::SetTheme before entering any StyleScope for that Context.
struct Theme
{
    Palette palette;
    SpacingTokens spacing;
    TypographyTokens typography;
    RadiusTokens radii;
    BorderTokens border;
    StateTokens state;
    MotionTokens motion;
    SemanticColors colors;
    ComponentStyles components;
};
} // namespace violet_ui
```

## violet_ui/Version.h

```cpp
#pragma once
#include <cstdint>
#include <string_view>
namespace violet_ui
{
struct BuildInfo
{
    std::string_view version;
    std::uint64_t revision;
    std::string_view label;
};
// Immutable identity of the compiled library; views remain valid for its lifetime.
BuildInfo GetBuildInfo() noexcept;
} // namespace violet_ui
```

## violet_ui/Widgets.h

```cpp
#pragma once
// Convenience includes only. Individual controls never depend on this aggregate or on components.
#include "widgets/Avatar.h"
#include "widgets/Button.h"
#include "widgets/Checkbox.h"
#include "widgets/CloseButton.h"
#include "widgets/ColorPicker.h"
#include "widgets/ColorSwatch.h"
#include "widgets/Divider.h"
#include "widgets/Input.h"
#include "widgets/InputNumber.h"
#include "widgets/Keybind.h"
#include "widgets/Progress.h"
#include "widgets/Radio.h"
#include "widgets/Segmented.h"
#include "widgets/Slider.h"
#include "widgets/Switch.h"
#include "widgets/Tag.h"
#include "widgets/Text.h"
#include "widgets/Tooltip.h"

#include "widgets/Icon.h"
#include "widgets/IconButton.h"
#include "widgets/Spinner.h"
#include "widgets/Textarea.h"
```

## violet_ui/widgets/ControlSize.h

```cpp
#pragma once
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
namespace violet_ui
{
struct ControlSize
{
    meldra::geometry::Size minimum, preferred; // Logical units, using the current scoped font.
};
} // namespace violet_ui
```

## violet_ui/widgets/FieldStatus.h

```cpp
#pragma once
namespace violet_ui
{
// Caller-owned validation result; controls never execute business validation.
enum class FieldStatus
{
    Default,
    Success,
    Warning,
    Error
};
} // namespace violet_ui
```
