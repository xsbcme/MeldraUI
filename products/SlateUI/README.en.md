# SlateUI 0.5.0

[中文](README.md) | **English**

SlateUI is an independent light, relatively square architecture sample with five component families: Button, Input, Select, Card and Menu. It is not a complete second library, does not depend on another product and does not automatically inherit its controls by sharing a Runtime.

0.5.0 uses the owning Runtime drawing path and shared layout, input and submission buffer reuse. Its architecture-sample scope remains the same five component families.

## Start here

- [Integration](docs/Integration.en.md): frames, system input, resources and host ownership.
- [Complete API index](docs/api/index.en.md): actual overloads, types and defaults generated from public headers.
- [Recipes](docs/Usage.en.md): menu, theme, card, input and selection.
- [Independent usage Skill](skills/slate-ui/SKILL.md): actual capabilities and templates for AI consumers.

## Available API

| Component | Usage and state | Boundary |
|---|---|---|
| Button | Button(ui,id,text,ButtonOptions); width defaults to 100, selected to false; returns activation | No other product's width/primary convenience overload |
| Input | Input(ui,id,span<char>,width); returns actual edit change | Writable zero-terminated buffer; no InputResult, placeholder or clearable Options |
| Select | Select(ui,id,items,optional<int>&,width=0); supports disabled options | No SelectOptions; option value/id should be unique |
| Card | Card(ui,id,title,sizeLU,body) | Fixed title and scrolling body without CardSlots/CardOptions |
| Menu | Page has id/title; MenuState owns page and Placement | DrawMenu has no MenuOptions, overlay callback or footerText |
| Context/StyleScope/Theme | Instance configuration and style lifetime | This product Palette/simple dimensions, without another product's Theme structure |

See [basic](docs/api/basic.en.md), [containers](docs/api/containers.en.md) and [foundation](docs/api/foundation.en.md) for exact declarations. Form, Text widget, ColorPicker, Popover, Dialog, Message and Pagination are absent. Requested extensions need this product's own implementation rather than an implicit cross-product import.

## Build and run

From the workspace or source-package root:

```powershell
cmake -S . -B build/usage -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/usage --config Release --target SlateUI.Sample SlateUI.Recipes
./build/usage/bin/Release/SlateUI.Sample.exe
./build/usage/bin/Release/SlateUI.Recipes.exe
```

Requires CMake 3.24+ and C++20; Windows x64 / Visual Studio 2022 is verified. Both samples are headless public clients that generate render frames; executable directories differ with other generators.

The visible demo is only `SlateUI.Demo.Dx11`, containing two pages. After a workspace build, run `build/vs2022/bin/Release/SlateUI.Demo.Dx11.exe`. Exporting four optional official renderers with --with-integrations does not create four SlateUI demo hosts.

## Embed in an application

```cmake
add_subdirectory(path/to/SlateUI-source slate-source)
target_link_libraries(MyApplication PRIVATE SlateUI::SlateUI)
```

Add the package root, or link the target in an already configured workspace. Copying product includes alone omits required dependencies. Public includes and namespace use `slate_ui`; ordinary clients do not inherit native UI or graphics-backend types.

## Minimal public API client

This matches [samples/Frame.cpp](samples/Frame.cpp). Fixed display metrics are headless fixtures; real hosts report current system window values automatically.

```cpp
#include <array>
#include <iostream>
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    slate_ui::Context ui(runtime);
    slate_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<slate_ui::Page, 1> pages{{{"main", "Controls"}}};
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        slate_ui::DrawMenu(ui, "main", pages, state, info.display,
                           [&](auto &, int) { slate_ui::Button(ui, "save", "Save"); });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
```

Each real frame forwards all input, then BeginFrame → DrawMenu → End → apply hostEffects → submit render data → Present. Runtime outlives Context. Persist Context/MenuState/business data across frames. DrawMenu manages StyleScope; independent controls need a style scope and valid container.

## Settings-menu recipe

[Menu.h](samples/recipes/Menu.h) composes Menu and Card. [Settings.h](samples/recipes/Settings.h) uses public Drawing.Text labels with Input, Select and Button. [Recipes.cpp](samples/Recipes.cpp) compiles both.

`saveRequested` is a caller-owned request, consumed/reset outside drawing. Components do not save files, fetch data or validate application rules. Stable IDs are separate from labels; borrowed spans/string_views/slots remain within their synchronous calls.

## Configure this product's theme

```cpp
// Replace outside all active StyleScopes of this instance.
auto theme = ui.GetTheme();
theme.palette.accent = meldra::Rgba8(20, 125, 145, 255);
theme.radius = 3;
ui.SetTheme(theme);
```

Theme exposes palette, fontSize, gap, padding, radius, controlHeight, borderWidth, menuWidth/menuHeight/railWidth and optional hovered/pressed/selected colors. Values belong to this product. Sizes use LU with automatic system DPI conversion once; do not pass AvailablePx directly as Card sizeLU.

## AI usage resources

Copy the complete [skills/slate-ui](skills/slate-ui/SKILL.md) directory into the AI tool's supported skill directory, preserving references/assets/agents. Invoke `$slate-ui`. The skill explicitly identifies missing controls to prevent invented APIs/cross-product imports. It is usage material without the library implementation or publication permission.

```powershell
cmake -S products/SlateUI/skills/slate-ui/assets -B build/skill-slate -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-slate --config Release
```

Run from the workspace/package root; for an installed skill, point `-S` at its actual assets directory. Use a matching source package. The snapshot is recorded in `references/source-manifest.json`; actual public headers take priority when versions differ.

## Directories, resources and delivery

`include/slate_ui/` is public API, `src/` implements this product, `samples/` holds public clients/recipes, `examples/` contains the DX11 demo and `docs/`/`skills/` contain usage resources. The product does not carry another product's Chinese font; register an appropriately licensed font through Runtime.AddFont when needed.

`product.json` declares version/closure. Default source packages include this product's Skill/shared mechanisms without another product. --with-integrations adds official adapters and --with-demos adds this product's DX11 host. Packages build offline with per-file SHA-256 records.

Maintainers run `python -B tools/UpdateUsageSkills.py SlateUI` or --check from the full workspace; customer builds need no such tooling. Only the ImGui UI engine exists and Windows x64 is verified. Project-owned code uses the root MIT LICENSE. [third-party notices](../../THIRD_PARTY_NOTICES.en.md) apply to included content.
