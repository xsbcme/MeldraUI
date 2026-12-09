# SlateUI · Usage and recipes

[中文](recipes.md) | **English**

SlateUI 0.3.0 is a small independent light architecture sample with Button/Input/Select/Card/Menu, not a complete second component library.

## Frame and state

- Keep Runtime, Context, MenuState and business values alive across frames. Components return intent or modify caller values; handle business commands outside drawing.
- For real windows: forward input, BeginFrame → DrawMenu → End → submit RenderFrame → Present. DrawMenu owns its StyleScope; standalone controls need a StyleScope and actual container.
- Use the current system window DPI and client size. Pass component dimensions in LU, without additional application scaling. Fixed display metrics in example mains are headless fixtures only.
- Separate stable IDs from labels. spans/string_views and slots are synchronously borrowed; never retain temporary addresses. Input buffers are writable, fixed-capacity and zero-terminated.
- Edit a GetTheme copy and call SetTheme outside every active StyleScope for that instance. Configure only this product; do not add cross-product widgets or global themes.

## Parameters and results

| Parameter | Contract |
|---|---|
| `ui` | Reference to this product Context and its Runtime; contexts from different products are not interchangeable. |
| `id / instanceId` | Stable zero-terminated identity, unique within its scope; avoid changing labels and reorderable indices. |
| `width / sizeLU` | 96-DPI logical units. Read each declaration for zero, negative inheritance sentinels and minimum dimensions. |
| `buffer / value / state` | Caller-owned mutable data; Input needs zero termination and optional<int> represents an empty Select. |
| `options / spans / slots` | Options configure this call; spans, text views and slots are borrowed only synchronously. |
| `result` | Read each function for activation, change, submission or dismissal semantics; there is no global event or binding registry. |

## Composable recipes

### Independent menu and light theme

Compose only SlateUI Menu/Card and replace a Theme copy outside StyleScope without reading another product.

[Menu.h](../assets/recipes/Menu.h)

### Input, selection and save intent

Use Runtime Drawing.Text for labels and compose Input/Select/Button without assuming Form or a binding framework exists.

[Settings.h](../assets/recipes/Settings.h)

Copy the assets directory while preserving its structure. `Recipes.cpp` includes `recipes/Menu.h`. `Frame.cpp` is the minimal headless example. These programs generate render data without opening a window or presenting pixels.

API declarations: [API](api-index.en.md)
