# VioletUI 0.16.0

[中文](README.md) | **English**

VioletUI is MeldraUI's complete independent dark menu product, with violet emphasis, instance themes, primitive controls, compositions, menus and overlays. Normal consumers use public C++20 APIs without including `imgui.h` or managing native UI frames. The host owns windows, devices, submission, GPU synchronization and Present.

0.15.0 adds custom logos, brand rows and navigation icons, plus collapsible sidebars with an application-specified expanded width. Narrow windows temporarily collapse the sidebar and hide the unavailable toggle while preserving the caller's manual preference. The default brand-to-navigation gap is 24 LU. See [menu branding and collapse](#menu-branding-and-collapse).

0.16.0 optimizes table selection and measured custom-row clipping, unifies regular drawing, and reuses text, layout, input and submission buffers. Migration: selection changes made directly in Table content callbacks appear on the next invocation. Variable-height clipping requires pure cellMeasure callbacks for every custom column; missing measurements retain full submission. See the [Table guide](docs/Table.en.md).

## Start here

- Embed in an application: [integration](docs/Integration.en.md).
- Look up signatures, Options and defaults: [complete API index](docs/api/index.en.md).
- Copy working compositions: [usage and recipes](docs/Usage.en.md), with compiled source under `samples/recipes/`.
- Configure appearance: [theme](docs/Theme.en.md); advanced interactions: [messages/dialogs](docs/Overlays.en.md) and [pagination](docs/Pagination.en.md).
- Record keyboard, mouse and modifier combinations: [Key binding](docs/Keybind.en.md).
- Present typed records with selection and pagination: [Table](docs/Table.en.md).
- Natural card height, equal row heights and masonry: [Card layouts](docs/Cards.en.md).
- AI-assisted consumption: [VioletUI Skill](skills/violet-ui/SKILL.md).

## Component catalog

| Category | Implemented components | Parameters and defaults |
|---|---|---|
| Basics | Text, Icon, Button/IconButton/CloseButton, Avatar, Divider, Tag, Badge | [Basic API](docs/api/basic.en.md) |
| Forms | Input, Textarea, InputNumber, Keybind, Switch, Slider, Checkbox/Radio, Segmented, ColorSwatch/ColorPicker/ColorField, selection groups, Form/FormItem, Select | [Forms API](docs/api/forms.en.md) |
| Navigation | NavigationMenu/Group, Dropdown, Tabs/TabPane, Pagination | [Navigation API](docs/api/navigation.en.md) |
| Data | Table, typed columns, stable-key selection and fixed slots | [Table guide](docs/Table.en.md) |
| Containers | Menu, Card (Auto/Fixed/Fill)/MeasureCard, generic Grid/Masonry layout, Scrollbar, Collapse/CollapseItem, layout adapter | [Containers API](docs/api/containers.en.md) |
| Feedback | Progress, Spinner, Loading, Empty, Alert, Message, Tooltip | [Feedback API](docs/api/feedback.en.md) |
| Overlays | Popover, Dialog, DialogActions, ConfirmDialog | [Overlays API](docs/api/overlays.en.md) |
| Configuration | Context, StyleScope, Theme, GetBuildInfo | [Foundation API](docs/api/foundation.en.md) |
| Shared mechanisms | Runtime, input/resources, box model, flex, AutoResizer, nonvisual containers and scrolling | [Runtime](docs/api/runtime.en.md) · [Mechanisms](docs/api/mechanisms.en.md) |

The parameter references are generated from public headers, including complete overloads, field types, defaults and original comments. Proposed features are not listed as implemented. The [component guide](docs/Components.en.md) explains composition; components do not all share one Options or result type.

## Build samples and demos

Run from the workspace root or an independent source-package root:

```powershell
cmake -S . -B build/usage -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/usage --config Release --target VioletUI.Sample VioletUI.Recipes
./build/usage/bin/Release/VioletUI.Sample.exe
./build/usage/bin/Release/VioletUI.Recipes.exe
```

Requires CMake 3.24+ and C++20. Windows x64 / Visual Studio 2022 is the verified environment. Both programs are headless public clients: they generate nonempty render frames and exit, rather than displaying interactive windows. Executable subdirectories vary with other generators.

For visible workspace demos use `Build.cmd Release` and `RunDemo.cmd Dx11 Release`. VioletUI has DX9/DX11/DX12/Vulkan hosts sharing 16 pages. Default source packages omit demo hosts; export with `--with-demos` to include them. DX11/DX12 support `--warp`. Executable option `--page=10` selects pagination and `--page=15` selects Table; see [demo catalog](../../docs/Component-Demos.en.md).


## CMake integration

```cmake
# Add the source-package root, rather than copying include files alone.
add_subdirectory(path/to/VioletUI-source violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

Include prefix and namespace are `violet_ui`. The ordinary product target does not propagate graphics-backend dependencies. Existing hosts may use optional official adapters or consume RenderFrame themselves. Disable unwanted internal demos/tests when embedding the entire workspace. A copied product directory without its dependency closure is not a complete application dependency.

## Minimal public API client

The following matches [samples/Frame.cpp](samples/Frame.cpp) and is a complete headless program. Fixed display values are sample fixtures; a real host obtains DPI, client size and time from its current system window.

```cpp
#include <array>
#include <iostream>
#include <violet_ui/Layout.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"main", "Controls", "Customer-owned data"}}};
    bool enabled = false;
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(ui, "main", pages, state, info.display, [&](auto &, int) {
            violet_ui::Switch(ui, "enabled", enabled);
            namespace l = meldra::layout;
            l::Node action;
            action.preferred = violet_ui::MeasureButton(ui, "Save").preferred;
            action.spec.width = l::Dimension::Fixed(120);
            auto box = l::Box(action, {.box = {.margin = l::Insets::Uniform(ui.GetTheme().spacing.xxs),
                                               .padding = l::Insets::Uniform(ui.GetTheme().spacing.sm)}});
            const float width = ui.Scale().Lu(runtime.Draw().AvailablePx().x);
            l::Arrange(box, {0, 0, width, l::Measure(box, width).height});
            violet_ui::DrawLayout(ui, box, [&](size_t, const l::Rect &rect, meldra::Vec2) {
                violet_ui::Button(ui, "save", "Save", rect.width);
            });
        });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
```

Real frame flow: forward all platform input → BeginFrame → DrawMenu → End → apply hostEffects → submit RenderFrame → Present. DrawMenu establishes product StyleScope; do not add the same wrapper again. Standalone controls need an active frame, StyleScope and valid container. See [integration](docs/Integration.en.md) for window/device ownership.

## Common compositions

| Scenario | Template | Key contract |
|---|---|---|
| Menu shell, pages and Card | [Menu.h](samples/recipes/Menu.h) | Persist MenuState; pass Card sizes in LU |
| Settings form | [Settings.h](samples/recipes/Settings.h) | Form supplies defaults; FormItem composes labels/fields; measure never draws |
| Color popover, confirmation and messages | [Overlays.h](samples/recipes/Overlays.h) | Color changes apply immediately; submit confirmation in menu overlays |
| Pagination and refresh intent | [Pagination.h](samples/recipes/Pagination.h) | Callers own page/total; perform application work outside drawing |
| Table, filtering and selection | [Table.h](samples/recipes/Table.h) | Bounded non-scrolling parent; stable row keys; caller slices pages and consumes cell requests |

[samples/Recipes.cpp](samples/Recipes.cpp) compiles and composes the templates. `saveRequested`, `applyRequested` and `refreshRequested` demonstrate caller-owned requests: consume/reset them in the application rather than saving files or fetching data inside widgets.

## Parameters and state

- `ui` is this product Context; Runtime is constructed first and destroyed last. Persist Context, MenuState and business values across frames on the UI thread.
- Stable IDs are separate from labels and unique in their scope. Borrowed spans, string_views and synchronous slot contexts cannot escape their call.
- width/sizeLU use 96-DPI logical units. Read individual declarations for zero, inheritance sentinels and readable minima.
- Input buffers are writable and zero-terminated. Input with Options reports changed/submitted/cleared; Button reports activation; Slider/Select report value changes.
- Form required/status/help/message only present caller-owned state, without validation rules, model registration or automatic saving.
- Popover width includes padding; use ContentWidth inside. ColorPicker has no popup or completion button. ColorField adds a visible color field and popup; see [color control parameters](docs/Colors.en.md). Dialog opens centered within the menu and remains open on focus loss; modal input belongs to the Runtime.
- Card/Dialog headers and footers stay fixed while bodies scroll. Shared scrollbars default to 4 LU, show on hover, and reserve stable internal 8 LU rails outside content.
- Table `height=0` fills a bounded parent; only rows scroll vertically and the header follows horizontal scrolling. Automatic columns share remaining width by weight within min/max bounds, with horizontal overflow when narrow. Caller-owned single/multiple selection uses stable keys; current-page select-all preserves off-page keys. Explicit slot height or pure measurement avoids natural one-frame convergence; slots run once without business work. See [Table](docs/Table.en.md).

## Menu branding and collapse

The default remains an icon rail. Set `MenuOptions::sidebarCollapsible=true` for a labeled sidebar. The application sets `sidebarExpandedWidth` (200 LU by default); collapsed width comes from `Theme.components.menu.railWidth` (88 LU by default, respecting the icon minimum). Resizing triggers collapse without proportionally squeezing the sidebar.

Navigation scrolls independently. The collapse button stays below navigation and above version information, including when version information is omitted. Localize it with `sidebarCollapseLabel/sidebarExpandLabel`. With `sidebarAutoCollapse=true`, widths below `sidebarBreakpoint` (760 LU by default), or insufficient room to retain the body allocation implied by `minimum.width` in icon-rail mode, temporarily collapse the sidebar and hide the toggle, returning its space to navigation. Widening restores the manual preference.

Persist `MenuState::sidebarCollapsed` across frames as the manual preference; the application may save this bool in its own settings for later sessions. Responsive collapse never overwrites it, Placement or page selection. Releasing the toggle updates the preference; layout changes next frame without replaying slots.

The compact built-in brand row uses `brandText` for the name and `brandIconSlot` for custom logo drawing. The logo aligns with navigation icons and centers when collapsed. The header-to-navigation section gap uses the theme's `spacing.xl`, 24 LU by default, in both expanded and collapsed modes.

`brandSlot(Context&, widthLU, heightLU, collapsed)` overrides the built-in row and runs once in a padded, clipped fixed header. Its dimensions exclude padding; choose a full brand or compact logo from the effective mode. `Page::iconSlot` uses the same `NavigationIconSlot` as standalone NavigationMenu: draw vectors or Runtime-registered images through Canvas only, within the scaled and clipped screen-pixel rectangle. The supplied tint includes state color and inherited alpha. Never submit flow controls or input items. Since `Page` contains a callback, use `const` arrays instead of `constexpr`. See the compilable [Menu recipe](samples/recipes/Menu.h).

## Customize appearance

```cpp
// Outside every active StyleScope for this instance, replace an edited copy.
auto theme = ui.GetTheme();
theme.palette.primary = meldra::Rgba8(135, 145, 250, 255);
theme.spacing.md = 12;
ui.SetTheme(theme);
```

Theme belongs to the product Context: primitives → semantic/component overrides → per-call Options. Explicit overrides remain fixed; clearing an optional restores inheritance. System DPI applies once without an extra application resolution/scale setting. See [theme](docs/Theme.en.md).

## AI usage resources

The independent [skills/violet-ui](skills/violet-ui/SKILL.md) routes tasks to API groups. references contains parameter contracts; assets contains compiled templates and a minimal CMake project. Copy the entire directory into a skill location supported by the AI tool, preserving structure; invoke with `$violet-ui`. The skill is usage material rather than the product implementation and grants no publication or external-action permission.

Point the template project at a matching source package or workspace:

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release
```

Paths above start at the package/workspace root. For an independently installed skill, change `-S` to its actual assets directory. `references/source-manifest.json` records the snapshot; AI should inspect actual public headers when versions differ.

## Source delivery and maintenance

`include/violet_ui/` is public API; `src/` separates implementation responsibilities; `samples/` holds public clients/recipes; `examples/` contains visible internal demos; `docs/` and `skills/` provide usage resources; `assets/` carries the Chinese font and original OFL notice.

`product.json` declares version and export closure. `tools/ExportProduct.py VioletUI` exports UI, dependencies, documentation and this product's Skill by default. `--with-integrations` adds official adapters and `--with-demos` adds hosts, without the other product. Packages build offline without workspace fallback and include SHA-256 manifests.

Maintainers run `python -B tools/UpdateUsageSkills.py VioletUI` and `--check` from the full workspace. This is not required for customer builds. GetBuildInfo revision counts changes within a build directory rather than replacing the release version.

Only the ImGui UI engine currently exists; pixel-identical visuals across all drivers and mixed-DPI machines are unverified. Project-owned code uses the root MIT LICENSE. [Third-party notices](../../THIRD_PARTY_NOTICES.en.md) apply to included content.
