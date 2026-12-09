# VioletUI theme configuration

[中文](Theme.md) | **English**

Theme is product-owned and declared in include/violet_ui/Theme.h. One Context configures palette, spacing, font roles, radii, borders, motion and component geometry. Renderers and business values do not participate in theme resolution.

## Apply a configuration

```cpp
#include <violet_ui/Context.h>
#include <violet_ui/Style.h>

meldra::Runtime runtime;
violet_ui::Context ui(runtime);
auto theme = ui.GetTheme();
theme.palette.primary = meldra::Rgba8(65, 195, 165, 255);
theme.spacing.sm = 10;
theme.radii.xs = 5;
theme.typography.body = 16;
theme.components.control.height = 30.f;
theme.components.button.height = 34.f;
ui.SetTheme(theme);
```

GetTheme returns a read-only reference; copying/editing then SetTheme validates and copies into the instance. Later edits to your copy do not change the UI. Call SetTheme on the UI thread outside this instance's StyleScopes. If controls edit a draft theme, apply it after DrawMenu returns for use next frame. DrawMenu already owns its StyleScope; standalone controls need one.

## Layers and defaults

| Configuration | Contents/defaults |
|---|---|
| palette | Brand/action, shell, background, card, control, border, text and status base colors |
| spacing | xxs=4, xs=6, sm=8, md=12, lg=16, xl=24 LU |
| typography | body=15, small=12, title=22, brand=32 LU |
| radii | xs=3, sm=4, md=6, lg=12, xl=14 LU |
| border | Normal, focus and icon stroke widths |
| state/motion | Disabled opacity and feedback response |
| colors | Optional semantic overrides |
| components | Optional component geometry overrides |

Palette primary is a base accent; colors.primary is the derived primary-action fill override. Hover/press/navigation/scrollbar defaults follow base values. colors.focus overrides keyboard focus. Packed RGBA values are straight alpha; do not preapply disabled or host opacity.

```cpp
auto theme = ui.GetTheme();
theme.components.card.padding = 20.f;
theme.components.form.itemGap = 10.f;
theme.components.slider.trackHeight = 4.f;
theme.components.button.radius = 0.f;
theme.colors.primary = meldra::Rgba8(40, 105, 85);
ui.SetTheme(theme);
// Restore inheritance instead of storing an old resolved result:
theme.components.button.radius.reset();
theme.colors.primary.reset();
ui.SetTheme(theme);
```

Button radius inherits control.radius then radii.xs; cards use radii.md and navigation radii.lg. Changing one role affects its consumers, not every dimension proportionally. Explicit Options take precedence. Form itemGap, group gap and Popover padding use -1 to inherit and 0 to remove space. Shared scrollbar geometry stays 4 LU while colors can be overridden.

Menu preferred size initializes or resets placement and does not overwrite a moved/resized menu after a theme change. Style-dependent Card footer measurements are invalidated; natural footer sizing may take one frame to converge without replaying callbacks.

## State semantics and consumers

primary/primaryHovered/primaryPressed control primary actions. selected/selectedHovered/selectedPressed/selectedBorder control values selected in choice controls, Segmented, Pagination and dropdown options; Button selected uses selectedBorder. textSelection independently controls editing selection. To migrate code that used colors.primary for pager/segment selection, use colors.selected.

onPrimary is text/mark color on emphasis surfaces and is separate from Switch/Slider knob. avatarSurface/avatarBorder draw Avatar. colors.status contains neutral/primary/success/warning/error surface/border overrides shared by Tag, Alert and Message; Alert currently uses surface only. Message falls back to messageSurface-derived surfaces when no status surface is provided.

```cpp
auto theme = ui.GetTheme();
theme.colors.selected = meldra::Rgba8(53, 73, 106);
theme.colors.textSelection = meldra::Rgba8(67, 85, 130);
theme.colors.status.success.surface = meldra::Rgba8(24, 63, 49);
theme.colors.status.success.border = meldra::Rgba8(62, 145, 106);
ui.SetTheme(theme);
```

TextOptions.size selects Inherit/Body/Small/Title/Brand; actual measurement and drawing use the same font role and restore the previous one. Text tones use text/muted/accent/status colors. Fields share control geometry, element/frameHovered/frameActive, border/focus/FieldStatus and textSelection. FormItem composes these instead of duplicating a field theme.

Message geometry includes width/padding/gap/inset/radius/iconSize/iconGap. iconSize=0 removes icon and gap; iconGap=0 removes only the gap. Icon stroke uses border.iconWidth. Dialog uses padding/headerHeight/footerHeight/radius/sectionGap and dialogSurface/dialogBackdrop; applicable Dialog option -1 inherits and zero is explicit.

CloseButton has size/glyphSize/radius with positive hit and glyph dimensions and a fitting glyph. DialogActions reuses Button and control.itemGap. ConfirmDialog composes Dialog/Text/DialogActions rather than keeping duplicate tokens.

Pagination has itemSize/gap/radius/paddingX/jumperWidth, defaulting to button.height, spacing.xs, control.radius, control.paddingX and 64 LU. Height accommodates text. itemSize/jumperWidth are positive; gap/radius/paddingX may be zero. Options.gap=-1 inherits. Page-size Popover/Button keep their own theme responsibilities.

Icon, Spinner and feedback components have dedicated optional geometry with base inheritance. Loading backdrop derives from card color unless overridden. FieldStatus uses success/warning/error; Default inherits its scope. Tabs/Collapse/navigation use their product roles; dropdowns/popovers and cards/menu use their own surfaces and geometry.

The brand is a thin-line V without a backing tile: muted left stroke, accent right stroke, border.iconWidth. Menu brandSize inherits brand typography (32 LU), zero hides it, and brandTop defaults to 30 LU. Path proportions are implementation details. The fixed sidebar footer uses small/muted text outside navigation scrolling.

## Validation and scope

Dimensions remain LU; system DPI converts once. Fonts and readable minimums take priority over too-small configured heights. Theme does not load font files, manage GPU resources or change the backend/frame loop.

SetTheme rejects nonfinite/negative dimensions, zero font/checker step and inconsistent component relationships atomically. Radius, gaps, borders and focus width may be zero; motion.response=0 disables easing. See the [workspace standard](../../../docs/Style-Standards.en.md) for lifetime and complete audit rules.

The style page (--page=0) exposes base scales, override/restore and actual component previews. This is parameterization of VioletUI; a product with a different drawing structure remains an independent implementation.
