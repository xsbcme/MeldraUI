# AI usage guide and compilable recipes

[中文](AI-Usage.md) | **English**

Each product maintains a separate skill for source consumers: components, public parameters, composition recipes and lifetimes. It is distinct from development-agent project instructions and contains no library implementation.

| Product | Usage | API | Skill |
|---|---|---|---|
| VioletUI 0.12.0 | [Usage and recipes](../products/VioletUI/docs/Usage.en.md) | [Complete index](../products/VioletUI/docs/api/index.en.md) | [violet-ui](../products/VioletUI/skills/violet-ui/SKILL.md) |
| SlateUI 0.3.0 | [Usage and recipes](../products/SlateUI/docs/Usage.en.md) | [Complete index](../products/SlateUI/docs/api/index.en.md) | [slate-ui](../products/SlateUI/skills/slate-ui/SKILL.md) |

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

## Host interface refactor references

Read [host interface refactor and migration](Host-Integration-Migration.en.md) before integration. Both product skills now route to `references/host-integration.md/.en.md` and `references/api-host.md/.en.md` for executors, platform revocation, renderer/shader injection, shutdown draining and source/static package choices. API snapshots cover only optional modules declared by the product manifest; references do not imply those modules ship in a default source package.

The same generator synchronizes these references. `source-manifest.json` uses `inputs` for sources shipped in basic source packages and `optionalInputs` for optional adapter header digests; pure-UI packages can omit their implementations. Skill assets remain source-package templates. Static SDK consumers use imported CMake targets rather than copying the assets' add_subdirectory setup.

For new projects, preview entry points and package upgrades, follow the skill entry's integration checks: verify the linked snapshot, identify a source for each input type, confirm wheel parameters/units and assign page scroll ownership. Shared pitfalls live in the host reference carried by both product skills; product-specific container settings stay in their own entries without naming consumer projects. When dragging works but wheel scrolling fails, follow the reference's evidence-based boundaries rather than treating demo success as acceptance of the current host.

## Available recipes

| Product | Template | Content |
|---|---|---|
| VioletUI | recipes/Menu.h | Persistent state, theme, menu, five pages, cards and Table |
| VioletUI | recipes/Settings.h | Form/FormItem, input, switch, slider, number, select |
| VioletUI | recipes/Overlays.h | ColorField, confirmation, messages |
| VioletUI | recipes/Pagination.h | Page state, range calculation, refresh request |
| VioletUI | recipes/Tabs.h | Fixed single-row tab header with independently scrolling content |
| VioletUI | recipes/Table.h | Stable row keys, caller filtering/paging/selection, Tag/Button cells and fixed footer |
| SlateUI | recipes/Menu.h, recipes/Settings.h | Light menu and existing basic controls |
| Both | Frame.cpp, Recipes.cpp, CMakeLists.txt | Minimal frame flow and a buildable recipe project |

Templates generate render data without opening a system window. Real hosts forward input, obtain system display metrics, submit RenderFrame and Present as described in integration guides. Keep state across frames; handle network/file work outside drawing callbacks.

For Table, read the `data` API group and [Table guide](../products/VioletUI/docs/Table.en.md), then reuse the fifth-page recipe.
`height=0` fills a bounded non-scrolling parent. Inside bounded Tabs set `TabsOptions.bodyScroll=false` so Table owns body scrolling.
Stable-key selection preserves off-page records; the application filters and slices rows. Supply explicit slot height or pure measurement; slots run at most once per frame without business work.

Validate the VioletUI template project from the workspace root:

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release --target Usage
.\build\skill-violet\Release\Usage.exe
```

For SlateUI, change the skill path and build directory. Installed skills do not depend on the original workspace location: point -S to installed assets and MELDRA_UI_SOURCE_DIR to the matching source package. Customers do not need to generate documents before building.

## Maintenance

Public headers and product samples/recipes are parameter/template sources. docs/usage.json stores groups, scenarios and parameter semantics. The generator updates human API documents, skill references and template copies without parsing C++ with regex. Assign every public header exactly once; foreign-product headers are rejected.

```powershell
python -B tools/UpdateUsageSkills.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/tests/UsageSkillsTests.py
cmake --build --preset release --target VioletUI.Recipes SlateUI.Recipes
ctest --preset release -R 'Recipes|Tools.UsageSkills'
```

--check does not write files. Unsynchronized headers, declarations, templates or versions fail the check. source-manifest.json records input SHA-256 digests; maintainers review SKILL.md routing and agent metadata. Refresh local installed copies after repository updates.

## Repository and delivery boundaries

Product skills, usage guides and templates ship with their product source package. Installation requires neither workspace development instructions nor another product. Preserve the directory structure and provenance digests. See [publishing](Publishing.en.md) for export and independent-consumer checks.
