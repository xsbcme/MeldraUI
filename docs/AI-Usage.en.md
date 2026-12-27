# AI usage guide and compilable recipes

[中文](AI-Usage.md) | **English**

Each product maintains a separate skill for source consumers: components, public parameters, composition recipes and lifetimes. It is distinct from development-agent project instructions and contains no library implementation.

| Product | Usage | API | Skill |
|---|---|---|---|
| VioletUI 0.15.0 | [Usage and recipes](../products/VioletUI/docs/Usage.en.md) | [Complete index](../products/VioletUI/docs/api/index.en.md) | [violet-ui](../products/VioletUI/skills/violet-ui/SKILL.md) |
| SlateUI 0.4.0 | [Usage and recipes](../products/SlateUI/docs/Usage.en.md) | [Complete index](../products/SlateUI/docs/api/index.en.md) | [slate-ui](../products/SlateUI/skills/slate-ui/SKILL.md) |

VioletUI is the full component library, including Table data presentation and 16 component demo pages (indices 0–15). Table opens with `--page=15`; see the [demo catalog](Component-Demos.en.md). SlateUI only supplies Button, Input, Select, Card and Menu. Similar naming does not imply feature parity. Future products can reuse the documentation structure while implementing their own components.

## Installation and invocation

Copy the entire product skill folder into your AI tool's supported skills location, preserving references/assets/agents. Copying SKILL.md alone loses required parameters/templates. The default Codex user location is $CODEX_HOME/skills, or .codex/skills under the user home directory when unset.

Explicitly invoke the skill and provide the actual source location, for example:

```text
Use $violet-ui to compose a settings page for this application.
Read the actual public API in my VioletUI source package and reuse the form,
Card and color-popover recipes. Keep business state in the application;
the save button should only report a save request.
```

Read only the API groups needed for the task. References include exact public declarations, overloads, Options defaults and source comments. Recipes explain units, results and borrowing. When snapshot and source versions differ, inspect actual source headers instead of guessing a newer API.

## Hosting schemes and adapter references

Each product skill entry now starts with `references/schemes.en.md` / `.md`. The scheme matrix is generated from `skills-src/catalog.json`, the product's `skillSchemes` and its `integrationModules`. It lists only schemes, targets, references and templates actually declared for that product:

- `source-ui`: the default source package links only the product target and uses the existing `assets/Frame.cpp` and `Recipes.cpp`.
- `source-own-host`: a `--with-integrations` source package where the business owns HWND, device, swap chain and Present, linking `MeldraUI.Platform.Win32` and one renderer as needed.
- `source-overlay`: a `--with-integrations` source package that explicitly links `MeldraUI::Hosting::Win32Overlay` for a standalone D3D11/D3D12 + DirectComposition transparent overlay (default target D3D11, `.D3D12` target same API). A bound `targetWindow` enables built-in following; `topMost=false` creates a target-owned window. External `SetStateProvider` overrides geometry/visibility with priority, `SetInteractiveRegions` limits clickable menu rectangles, and non-interactive HUD and interactive layers each use their own Runtime. Template `assets/source-overlay/`; the default Insert menu toggle is business-owned. The current static SDK does not contain this target.
- `source-execution`: emitted only when the manifest declares `integration/execution`, such as VioletUI's `MeldraUI.Execution` and optional SerialWorker.
- `static-sdk-dx11`: currently only VioletUI's installed Windows static SDK, containing the product, DX11, Execution and optional SerialWorker, without the Win32 platform binding, overlay host or DX9/DX12/Vulkan; template `assets/static-sdk/`.

The old flat `api-host` is split into the `references/api-adapters.en.md/.md` index and one `api-adapter-*.md` snapshot per module. `references/host-integration` covers business-owned hosts, migration, wheel diagnosis and shutdown draining; `host-overlay`, `host-execution` and `static-sdk` are generated only when the matching scheme is declared. `source-manifest.json` records `inputs` (basic source), `optionalInputs` (optional adapter headers and guides), `skillSources` (scheme catalog, guide and template sources), `schemes` and `adapters`.

For new projects, preview entry points and package upgrades, choose the scheme from the skill entry first: verify the linked snapshot, load only the current scheme's references and adapter snapshots, identify a source for each input type, confirm wheel parameters/units and assign page scroll ownership. Shared host pitfalls stay in the shared guides; product-specific container settings stay in their own API groups without naming consumer projects. When dragging works but wheel scrolling fails, follow the reference's evidence-based boundaries rather than treating demo success as acceptance of the current host.

## Available recipes

| Product | Template | Content |
|---|---|---|
| VioletUI | recipes/Menu.h | Persistent state, theme, menu, six pages, cards and Table |
| VioletUI | recipes/Settings.h | Form/FormItem, input, switch, slider, number, select |
| VioletUI | recipes/Overlays.h | ColorField, confirmation, messages |
| VioletUI | recipes/Pagination.h | Page state, range calculation, refresh request |
| VioletUI | recipes/Tabs.h | Fixed single-row tab header with independently scrolling content |
| VioletUI | recipes/Table.h | Stable row keys, caller filtering/paging/selection, Tag/Button cells and fixed footer |
| VioletUI | recipes/CardLayouts.h | Card sizing/pure measurement, generic Rows/Masonry, mixed Cards and plain text |
| SlateUI | recipes/Menu.h, recipes/Settings.h | Light menu and existing basic controls |
| Both | `source-ui` Frame.cpp, Recipes.cpp, CMakeLists.txt | Minimal windowless frame flow and a buildable recipe project |
| Both | `source-overlay/main.cpp`, `CMakeLists.txt` | Real product menu composed inside `Win32Overlay::Draw`; this is a windowed overlay template, not a headless sample |
| VioletUI | `static-sdk/main.cpp`, `CMakeLists.txt` | Windowless frame flow using an installed SDK through `find_package(VioletUI CONFIG REQUIRED)` |

`source-ui` templates generate render data without opening a system window; the `source-overlay` template opens a real interactive overlay and presents; the static SDK template uses imported targets. Real hosts forward input, obtain system display metrics, submit RenderFrame and Present as described in integration guides. Keep state across frames; handle network/file work outside drawing callbacks.

For Table, read the `data` API group and [Table guide](../products/VioletUI/docs/Table.en.md), then reuse the fifth-page recipe.
`height=0` fills a bounded non-scrolling parent. Inside bounded Tabs set `TabsOptions.bodyScroll=false` so Table owns body scrolling.
Stable-key selection preserves off-page records; the application filters and slices rows. Supply explicit slot height or pure measurement; slots run at most once per frame without business work.

For natural-height Card, read [Card sizing and grid layout](../products/VioletUI/docs/Cards.en.md) and reuse the sixth-page recipe. Card width/height reuse shared Dimension; measureHeader/measureBody/measureFooter return only content height while Card owns internal spacing and dividers. Grid/Masonry is shared pure layout for arbitrary content; callers own stable IDs and compose scrolling/clipping.

Validate the VioletUI template project from the workspace root:

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release --target Usage
.\build\skill-violet\Release\Usage.exe
```

For SlateUI, change the skill path and build directory. The overlay template uses `assets/source-overlay` and requires the matching `--with-integrations` source package or workspace. The static SDK template is generated only for VioletUI; configure it with `-DVioletUI_DIR=<installed-sdk>/lib/cmake/VioletUI`. Installed skills do not depend on the original workspace location. Customers do not need to generate documents before building.

Validate the overlay and static SDK templates from the workspace:

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets/source-overlay -B build/skill-violet-overlay -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet-overlay --config Release --target Usage
.\build\skill-violet-overlay\Release\Usage.exe

cmake -S products/VioletUI/skills/violet-ui/assets/static-sdk -B build/skill-violet-sdk -DVioletUI_DIR="<installed-sdk>/lib/cmake/VioletUI"
cmake --build build/skill-violet-sdk --config Release --target Usage
.\build\skill-violet-sdk\Release\Usage.exe
```

The overlay template is a real interactive window; click `Close overlay` or press Alt+F4 to exit.

## Maintenance

Public headers and product samples/recipes are the sources for product API and parameter templates; `docs/usage.json` stores groups, scenarios and parameter semantics. `skills-src/catalog.json` defines shared guides, adapter header selection and schemes; `skills-src/templates/<Product>/` and `skills-src/guides/` hold scheme-specific templates and the static SDK guide. The generator updates human API documents, skill references, the scheme matrix, one adapter snapshot per module and template copies without parsing C++ with regex. Assign every public header exactly once and every `integrationModules` module to at least one declared scheme; a missing required module, unclassified adapter or missing template fails generation.

```powershell
python -B tools/UpdateUsageSkills.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/tests/UsageSkillsTests.py
cmake --build --preset release --target VioletUI.Recipes SlateUI.Recipes
ctest --preset release -R 'Recipes|Tools.UsageSkills'
```

--check does not write files. Unsynchronized headers, declarations, schemes, templates or versions fail the check. source-manifest.json records input SHA-256 digests, declared schemes and adapter mappings; maintainers review SKILL.md routing and agent metadata. Refresh local installed copies after repository updates.

## Repository and delivery boundaries

Product skills, usage guides and templates ship with their product source package. Installation requires neither workspace development instructions nor another product. Preserve the directory structure and provenance digests. See [publishing](Publishing.en.md) for export and independent-consumer checks.
