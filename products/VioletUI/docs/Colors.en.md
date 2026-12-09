# Color controls

[中文](Colors.md) | **English**

`ColorSwatch` displays color; `ColorPicker` edits inline; `ColorField` composes a closed field and Popover. The application owns `ColorRgba`. All channels must be finite and within 0..1. Controls do not save settings, execute business commands, convert color spaces or passively quantize floats.

```cpp
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/FormItem.h>

// Persist Context and color across frames; call within DrawMenu/StyleScope.
violet_ui::ColorRgba accent{0.58f, 0.43f, 1.f, 0.8f};
// Each frame:
if (violet_ui::ColorField(ui, "accent", accent, 220,
                          {.label = "Accent", .language = violet_ui::ColorLanguage::English}))
    settingsDirty = true; // Save outside drawing.
```

## ColorFieldOptions

| Parameter | Default | Meaning |
|---|---|---|
| disabled | false | Blocks opening/editing; cannot override an ancestor-disabled Form |
| readOnly | false | Allows inspection without editing; previews retain actual colors |
| alpha | true | Allows opacity editing; false preserves caller alpha and actual-opacity preview |
| showHex | true | Shows closed-field HEX when space permits; does not affect popup editing |
| status | FieldStatus::Default | Inherits form status; explicit Success/Warning/Error supported |
| label | Empty string_view | Popup heading; empty selects localized default; synchronous borrow only |
| language | ColorLanguage::Chinese | Chinese or English for built-in headings, hints and errors |
| popupWidth | 350 | LU, includes padding; constrained to the Popover work area |
| popupMaxHeight | 640 | LU, includes padding; excess content uses Popover scrolling |

The bool result reports only actual color changes during this call. Width is finite nonnegative LU. Zero fills available width when drawing and measures a preferred 220 LU. Smaller allocations grow to the minimum operable width. Narrow fields retain the swatch, opacity and arrow without reducing font size. `MeasureColorField` measures only the closed field; it never runs popup content or expands form height.

The swatch's left half shows opaque RGB and the right half composites actual opacity over a checkerboard. Zero alpha still retains identifiable RGB. Closed fields show uppercase #RRGGBB and a separate opacity percentage. Popup previews are explicitly labeled “Opaque RGB” and “Actual opacity”.

## ColorPickerOptions and editing

Existing `disabled=false` and `alpha=true` remain compatible. New parameters are `readOnly=false` and `language=ColorLanguage::Chinese`. Width zero measures the theme's preferred width and fills available width when drawing, with a minimum readable width. Channel inputs wrap at the allocated width. ColorPicker never creates a popup.

- HEX accepts #RRGGBB and #RRGGBBAA in RGBA order. Six digits preserve exact alpha. With alpha=false, eight digits are rejected with a six-digit format hint.
- R/G/B/A accept integers 0–255. Enter or blur validates and commits. Incomplete, out-of-range or invalid input retains a draft and error without changing color.
- Escape first restores an active draft; another Escape closes Popover. Accepted edits apply immediately and are not rolled back on close.
- External changes synchronize inactive inputs without overwriting active drafts each frame. Disabled or omitted editors cannot submit stale drafts later.
- The opacity slider and channel values synchronize. Disabling alpha editing hides its editors while preserving actual-alpha previews.
- Drafts and HSV memory belong to Context and stable IDs, never shared business values. Popup omission, clipping, focus loss and destruction use existing native lifecycle handling.

## ColorSwatchOptions

`mode=ColorSwatchMode::Split`; alternatives are `Opaque` and `Alpha`. `disabled=false`. `ColorSwatch(ui,color,width,height,options)` has no ID, input or event result. Both dimensions for `MeasureColorSwatch` are finite positive LU; zero is not a sentinel. Measurement and drawing reserve the same size. Inherited disabled alpha is applied exactly once.

## FormItem and theme

```cpp
violet_ui::FormItem(form, "accent", "Accent", violet_ui::FormItemSlots{
    .content = [&](float width) {
        settingsDirty |= violet_ui::ColorField(ui, "value", accent, width,
            {.label = "Accent", .language = violet_ui::ColorLanguage::English});
    },
    .measure = [&](float width) { return violet_ui::MeasureColorField(ui, width); }
});
```

The controls reuse field surfaces, borders, focus, icons, Popover and `components.colorPicker` minimumWidth/preferredWidth/channelMinimum/barWidth/gap/labelGap/previewHeight/checkerSize. There is no second theme system or global color manager. See [forms API](api/forms.en.md) for declarations/defaults and [Overlays.h](../samples/recipes/Overlays.h) for a compiled recipe.
