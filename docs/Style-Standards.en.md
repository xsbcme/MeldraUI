# Component library style standard

[中文](Style-Standards.md) | **English**

The workspace standardizes styling responsibilities and semantics. Each independently deliverable product owns its actual Theme API, values and drawing. Shared Layout/UiCore never read a product theme. New styles do not inherit a common themed Widget hierarchy.

## Layers and precedence

Table's components.table supplies rowHeight, headerHeight, paddingX, paddingY and sectionGap overrides derived from control dimensions and spacing. Row/header heights are minima that preserve readable controls. Header, hover, selection, separators and navigation focus reuse element, card, hovered, selected, border and focus semantics.

| Layer | Contents | Owner |
|---|---|---|
| Base values | Palette, spacing, typography, radii, borders, state opacity, motion | Product public Theme |
| Semantics | Text, surface, primary action, selected value, feedback, hover/press/focus | Product optional overrides and private defaults |
| Component values | Control height/padding/radius, form spacing, navigation geometry | Product component configuration |
| Resolution | Validation, inheritance, neutral style mapping and drawing helpers | Product src/style |
| Instance | Explicit options for one component | Caller |

VioletUI exposes Theme.h and Context::GetTheme/SetTheme. Its private Theme.cpp/Style.cpp resolve values; the engine maps neutral styles to its native implementation. Other products follow the semantics while remaining free to use different tokens and default algorithms.

Use typed values. Copy a theme, edit the copy and replace it atomically. There are no mutable global themes, string property bags or per-control registries. Precedence is base defaults → semantic/component override → explicit instance option. Options do not write back into Theme.

VioletUI uses optional<float> to distinguish inheritance from an explicit zero. Clearing an override restores inheritance rather than copying yesterday's derived value. Existing sentinel options document `-1` as inheritance for Form.itemGap, selection-group gap, Popover.padding and applicable Dialog sections; zero explicitly removes spacing. Other invalid negative values are rejected.

Do not expose every implementation constant. Icon path proportions, color mathematics, white texture modulation, antialiasing tolerances and pinned native implementation constants are not automatically theme variables. Business values, such as the edited color or progress, are not theme values.

## Base values and state

Spacing levels are xxs/xs/sm/md/lg/xl; font roles body/small/title/brand; radii xs/sm/md/lg/xl. Names reflect role or scale. Brand colors and component geometry must not be scattered across pages.

Derive semantic defaults from the palette so changing primary can update action, selection, navigation and scrollbar defaults together. An explicit semantic override remains fixed until cleared. A zero border/radius/focus width really disables the corresponding effect; native defaults must not redraw a one-pixel outline.

Normal, hovered, pressed, visible focus, disabled and supported selected states have separate roles. Apply disabled opacity and host alpha once each, without caching premultiplied alpha in resolved colors. Primary action and a persistently selected value are distinct.

Keyboard navigation identity and visible focus are separate. A mouse click can leave a navigation target without showing an outline. Custom controls consume FocusVisible; app focus loss hides the outline without resetting selection or the navigation target. Active Input/InputNumber/Textarea editing is a separate feedback state, shown during mouse editing and removed when editing or application focus ends.

Native fields and custom Button/Switch/Slider drawing consume the same instance resolution. Measurement, hit area and rendering use the same parameters. Font/content minimums take priority over an undersized configured control height. FormItem measures tall fields with the allocated width or accepts explicit contentHeight; it does not guess a demo width or replay content.

## Units and lifecycle

Dimensions are 96-DPI logical units and fonts use logical sizes. System DPI comes from the host; Theme contains no manual DPI, resolution or whole-window zoom setting. Map native and custom geometry consistently, rebuild from original values and keep framebuffer scaling independent.

Theme belongs to a Context. SetTheme runs on the UI thread outside every StyleScope of that instance. Invalid replacement leaves the existing theme unchanged. Replacement invalidates style-dependent measurements, not business data, stable IDs or menu placement.

StyleScope restores complete host style and fonts with RAII, including nested scaling and exceptions. The outermost exit preserves the frame's system-DPI snapshot for Context::Scale. Theme does not own host fonts, windows or GPU resources.

Dimensions must be finite and within implementation limits; font sizes, actual hit dimensions and checkerboard step are positive. VioletUI limits dimensions to 100000 LU, disabledAlpha to 0..1 and permits motion.response=0 for immediate feedback. Validate relationships such as switch parts fitting their track.

## Current semantic consumers

| Role | Actual consumers |
|---|---|
| primary/primaryHovered/primaryPressed | Primary action button fill |
| selected/selectedHovered/selectedPressed/selectedBorder | Checkbox, Radio, Segmented, IconButton, Pagination and options; Button selected uses the border |
| onPrimary | Text and markers on emphasis surfaces; independent of interactive knob color |
| textSelection | Editable text selection background |
| status neutral/primary/success/warning/error surface/border | Tag, Alert and Message; Alert currently uses surface only |
| avatarSurface/avatarBorder | Avatar drawing |
| TextOptions.size | Inherit or product body/small/title/brand font role, consistently measured and restored |
| control and FieldStatus | Input, Textarea, InputNumber, Select and FormItem field feedback |
| icon/spinner/feedback | Icons, spinners, Empty/Alert and related feedback layout |
| loadingBackdrop | Loading's local overlay, derived from card color when omitted |
| scrollbarTrack/Thumb/Hovered/Active | Shared scrollbar rendering with product-provided colors |

Message falls back to messageSurface-derived feedback surfaces when no explicit status surface is supplied. Explicit status surfaces apply consistently to Tag/Alert/Message. Default mixing belongs in the style resolver, never duplicated in each component. Select/Dropdown native options also honor FocusVisible and zero focus width.

The current VioletUI audit found implementation consumers for all 139 resolved dimension/behavior values. This is a recorded audit result, not a promise that the token count will remain constant. Composition reuses base-control tokens instead of duplicating configuration for every composite name.

## Extending and accepting styles

For each new component, define roles, source tokens and state behavior before implementing measurement and drawing. Add a parameter only when an actual consumer exists. Audit the whole path: public value → validation/resolution → measurement/hit area → drawing/native mapping → example.

Verify palette propagation, explicit override/clear, instance precedence, native/custom consistency, nested scopes, instance isolation, single alpha application, DPI round trips and atomic rejection. Provide an interactive style page per product. Parameter changes within a product do not turn the workspace into a runtime multi-product skin system.

See the VioletUI theme guide (`products/VioletUI/docs/Theme.en.md`) for defaults and usage. The demo catalog (`docs/Component-Demos.en.md`, full workspace) groups components by responsibility; do not reintroduce historical miscellaneous pages or infer icons from numeric page indices.
