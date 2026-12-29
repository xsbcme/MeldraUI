# Validation and reproduction

[中文](Validation.md) | **English**

This page records workspace validation baselines and reproduction steps. Results depend on source version, build options and environment. Consult the matching commit's Actions run for automated build results.

## 0.9.1 patch validation (December 29, 2026)

This patch changes only the call path used for Win32Overlay display affinity (see [publishing](Publishing.en.md)). On this Windows 10 22H2 (19045) machine the six `Hosting.Win32Overlay*` tests pass 6/6 in each of Debug and Release. The full 59-test baseline remains the 0.9.0 record below and was not rerun for this patch. Windows 11, older Windows 10 builds and the blocked-stub failure branch were not exercised on real machines.

## 0.9.0 release baseline (December 27, 2026)

The final performance record below describes this implementation: workspace 0.9.0, VioletUI 0.16.0 and SlateUI 0.5.0. Later sections retain historical versions, test counts and publication status at the time of each stage; they do not describe current publication status. Final source validation includes 59/59 CTests in each Debug / Release configuration, independent offline source consumers and exact geometry comparisons; required checks are repeated after version changes. See [publishing](Publishing.en.md) for scope and migration. The tag workflow separately validates versioned SDK, source and demo assets; consult its Actions result for execution status.

## Remaining performance paths completed (2026-12-27)

This section records the final state. The following same-day entry preserves the previous measured baseline; its outstanding items and selection-query contract are superseded here.

- Table uses an entry selection snapshot: expected O(N+S) construction and constant-time row membership. Table-owned interactions refresh it immediately; direct selection writes in user content callbacks are preserved and presented next invocation. selectionChanged compares final vectors. Row validation is separate from rendering.
- Pure cellMeasure on every custom column measures each row/column once and produces one variable-height plan from maximum content height plus padding and the minimum rowHeight. Body/pins share visible/native navigation clipping. Unmeasured custom content retains full submission and may grow; underestimates are rejected without guessed heights or replayed drawing.
- Grid placement, natural measurement and arrangement share one operation-local context and transferred root identities. Masonry measures 64/512 items 64/512 times. Runtime automatically exchanges reusable InputQueue buffers and synchronously borrows events; owning Take() stays independent. Atlas updates fill and transfer a new owning RGBA version without overwriting earlier frames.
- Final full Debug/Release builds and 59/59 CTest each pass. Coverage includes variable heights at 96/120/144/192 DPI, pins, bottom scrolling, width/filter changes, real Down/PageDown navigation, invalid measures, nested native table-pool reallocation, RGBA/Alpha updates and pixel lifetimes beyond frames/Runtime. 2,000 grid inputs in each Rows/Masonry mode and 2,000 general layouts exactly match the prior geometry.
- Both integration-enabled standalone ZIPs verify all hashes/original MIT bytes outside the workspace, then build/run extracted Skill assets offline through public targets. Generated usage/skills: 147 checked, zero stale. Documentation links pass. No new manual visual, multi-monitor or cross-GPU acceptance.
- Comparison is against the previous round's six frozen optimized libraries, MSVC x64 Release, same client, three alternating pairs, no concurrent build/test. Tables warm 12 frames and measure 31, then take the median of process medians; 640×360 LU, 96 DPI, three 150-LU columns, Table-only timing. Atlas probes force an update each frame and time the whole frame; allocation counting is separate.

| Case | Before | After |
|---|---:|---:|
| 10,000 rows, half selected | 404.233 ms | 19.073 ms |
| 10,000 measured variable rows with both pins | 26.376 ms | 2.192 ms |
| Consume 128 input events | 3.448 µs | 1.013 µs |
| Frame with a 512×128 RGBA atlas update | 102.430 µs | 24.350 µs |
| Frame with a 512×128 Alpha atlas update | 124.850 µs | 95.980 µs |
| 512 masonry items, constant-height measures | 784.070 µs | 818.800 µs |
| 10,000 built-in text rows | 1.367 ms | 1.439 ms |

Measured custom cell drawing drops 30,000→15; warm 128-event consumption allocations 13→0. Whole-frame requested bytes for a 512×128 atlas update drop 526,170→263,987, removing one full-image temporary copy. Constant-height masonry primarily reduces repeated measurement/allocation, without a stable CPU timing claim for small changes. Full distributions, unchanged/slower cases and program/library/source hashes are retained as ignored local evidence. Full key validation and pure measurement still run; these results do not establish FPS gains.

## Table, text and ordinary drawing performance fixes (December 27, 2026)

Windows x64 / Intel Core i5-10600KF / Visual Studio 2022. The baseline is the frozen audit executable, already including the optimizations in the next section.

- Both products, table row decoration and local scrollbar layers use the owning Runtime's per-frame Painter. Advanced NativeCanvas interop remains separate; unused private paint::Current was removed. Polyline reuses its conversion buffer; ItemRef uses an issued-ID range. Expiration, cross-instance identity, unissued IDs and overflow are still rejected, and old Canvas targets are never rebound.
- The eight selection controls use a sorted local index for large lists and retain an allocation-free small-list path. Table row-key indexing also serves checked selection hints and header counts. Every hint verifies the actual current string; bulk selection merges/filters once, and synchronous Cell helpers invoke callbacks directly to avoid per-row type-erasure allocations. Off-page keys, disabled rows, original order and final selectionChanged comparison remain intact.
- With exclusively built-in single-line text cells, body and pinned columns use native row clipping through private Grid. Custom cells can still grow rows and retain complete layout. Keys/eligibility are checked for every row. Text/Caption share UTF-8 ellipsis preparation, borrow unmodified text and reuse candidate storage. Table alignment no longer truncates body text twice. Grid shares natural-height measurement with final arrangement; Masonry placement measurement remains separate. NavigationMenu no longer arranges twice, and nonwrapping layouts reserve temporary capacity.
- Final Debug/Release full builds and 58/58 CTests in each configuration passed, including public clients/Recipes, engine boundaries, real input and existing four-backend startup regressions. New coverage includes 16/17/10,000 options, direct selection edits/clear/reallocation in callbacks, pinned text columns scrolling to the last row at 96/120/144/192 DPI with fractional row heights, Grid measurement reuse and Canvas/ItemRef lifetime. A subsequent real Down-arrow navigation test crossing the clipped text viewport was added and its target rerun separately. Measured sizes, all four box rectangles and overflow across 2,000 layout trees exactly match the old corpus.
- Both product source ZIPs including formal integrations were exported outside the workspace: all 508 VioletUI / 297 SlateUI file hashes and original MIT LICENSE bytes matched. Each extracted package's Skill assets built and ran Usage Recipes offline using only its public product target. The new private helper headers were included, with no workspace-source fallback. This adds no manual visual acceptance.
- Identical public CPU workloads statically link the before/after implementations; the frozen executable hash matches the audit. Three process pairs alternate before/after, after/before, before/after, without concurrent builds/tests during timing. Warm process medians are aggregated by their median; allocation counting uses a separate invocation. Tables use 640×360 LU at 96 DPI, with three 150 LU columns and 1×1 custom placeholders. Timings cover Table only, excluding the outer frame, StyleScope, GPU and Present.

| CPU workload | Before | After |
|---|---:|---:|
| 10,000 custom rows, all selected | 852.291 ms | 16.826 ms |
| 10,000 custom rows, no selection | 15.247 ms | 13.655 ms |
| 10,000 custom rows, left/right pins | 26.983 ms | 23.730 ms |
| 10,000 built-in text rows | 20.470 ms | 1.289 ms |
| Validate 10,000 selection items | 405.658 ms | 2.365 ms |
| Measure 4,096-character ellipsis | 17.186 µs | 14.137 µs |

- Stable counts: ordinary Canvas access drops from 2 allocations to 0 after same-frame warm-up; 32-point Polyline drops from 1 to 0. No-selection/pinned 10,000-row tables drop from 30,059/70,067 allocations to 10,053/10,067. Natural text measurement drops from 1 allocation to 0; 512/4096-character ellipsis drops from 11/14 to 1/1. Column Arrange with 512 constant leaves drops from 18 allocations / 51,468 requested bytes to 2 / 12,351; roughly 1% timing variation is not presented as a stable CPU speedup. Ten thousand LastItem calls allocate zero times. Grid Rows/Masonry with 64 leaves reduce measurement calls from 128/192 to 64/128.
- Built-in text callbacks drop from 30,000 to 24; custom cells still execute 30,000 callbacks with 24 visible placeholders. Public selection.keys permits arbitrary direct mutation, so misses or invalidated hints still search the actual vector to observe callback edits immediately. There is no claim that every partial-selection/custom-content case eliminates worst-case O(N×S). InputQueue capacity transfer and font-atlas update copies are unchanged. Local evidence includes frozen executables, measured libraries, source hashes, three raw runs, exact geometry output and bilingual reports. These CPU stress measurements do not establish FPS gains, cross-GPU/multi-monitor behavior or manual visual acceptance.

## Internal layout and frame conversion performance optimization (December 27, 2026)

Windows x64 / Intel Core i5-10600KF / Visual Studio 2022:

- Layout reuses pure measurements by node and effective content width within one Measure/Arrange operation, shared through recursive arrangement. Storage is initialized on demand, never enters public Node state and does not persist across frames. Distinct widths, wrapping, flex, min/max and box semantics retain their existing path.
- Session::End collects, sorts and deduplicates texture slots from actual batches, preserving slot order and immutable revisions without scanning all registration history against all batches. The four submitters share per-instance NativeFrame CPU lists and vertex/index/command capacity, submit only active lists and release lists on explicit reset. GPU waits and texture lifetime requirements remain unchanged.
- Full Debug and Release builds pass; both final configurations pass all 58/58 CTests. These include the new Renderer.NativeFrame test, Layout/Canvas reuse and failure recovery, both products, public clients/Recipes, engine/integration boundaries, DX9/DX11/DX12/Vulkan startup, DX11/DX12 WARP, Canvas and overlay regressions. Before/after comparison of 2,000 deterministic trees produces exactly matching measured sizes, all four box rectangles for every node and overflow flags.
- Both standalone source ZIPs with official integrations are exported again: all 506 VioletUI and 296 SlateUI file digests and the MIT license match. Extracted files outside the workspace are checked individually, then public-target clients for both products and D3D11/D3D12 are built and run with bundled fixed dependencies; all four pass without workspace source fallback. Clients assert one measurement through 16 nested layouts and submit 1,000 alternating image batches per visible overlay frame, covering hidden/restore behavior, both bindings and detection settings.
- Release microbenchmarks use the same harness and settings with statically linked implementations. Three process pairs run in alternating order (before/after, after/before, before/after), without concurrent builds/tests. Values below are medians of the three process medians. Each layout process uses five warmups then nine batches, ten operations per batch at depth 16; conversion uses 25 warmups then 9×1000 operations; End discards 20 frames then takes the median of 90 frames per case.

| CPU case | Before | After |
|---|---:|---:|
| Single leaf Measure | 0.136 µs | 0.134 µs |
| Measure of 16 nested fixed-width Boxes | 26,745.080 µs | 8.460 µs |
| Arrange of the same tree | 52,199.140 µs | 20.540 µs |
| Measure of 512 constant-size leaves | 152.377 µs | 147.280 µs |
| End with 10,000 registered images and 1,000 batches using only two | 5,870.300 µs | 32.600 µs |
| NativeFrame conversion of 64 triangle meshes | 20.823 µs | 1.843 µs |

- At depth 16, Measure/Arrange leaf calls fall from 65,536/131,070 to one each. With stable 1/8/64 meshes, native buffer allocations per conversion fall from 3/24/192 to zero. This counter does not include all C++, RenderFrame or GPU allocations. Flat cases vary by roughly -0.7% to +3.3%; these small differences do not establish a general speedup.
- Harness source, compiler information, executable digests, raw results from three rounds and bilingual reports remain in the Git-ignored local evidence directory. These compare CPU paths and stress redundant work, not typical menus, Present or game FPS. No new cross-GPU, multi-monitor or manual visual acceptance was performed.

## Win32 overlay target snapshots and optional detection (December 27, 2026)

Windows x64 / Visual Studio 2022, separate build directory:

- Both backends share host-private TargetState queries. Construction and each Draw sample once before the provider; getters/Pump do not requery. An initially hidden target no longer flashes the overlay. Explicit provider state wins; nullopt falls back using the same sample.
- An external consumer exposed repeated internal WM_PAINT messages spinning Pump for an initially hidden window. BeginPaint/EndPaint now consume internal paint requests. A regression requests RDW_INTERNALPAINT before the first hidden Draw and verifies that Draw returns while preserving hidden state.
- `detectTargetState` defaults true. False skips additional foreground/monitor queries; WindowFrame binding also skips extra client measurement. Baseline following, visible style, minimization and cloak checks remain. Explicit foregroundOnly still requests foreground membership as needed. Observation itself performs no heap allocations and adds no background thread, ETW, injection, target mutation or global cross-instance cache.
- All six `^Hosting[.]Win32Overlay` CTests pass in both Debug and Release: TargetState, ResourcesAndRegions, D3D11/D3D12 core and VioletUI E2E. Coverage includes both detection configurations, sample consistency, hide/restore, foreground membership/unknown, provider precedence, an actual monitor-sized client, mathematical spanning containment, RTL coordinates, invalid handles and unchanged target styles/owner. Both direct demos rebuild in Release.
- Local Release microbenchmark: a visible 640×360 no-activate target, 500 warmup queries per path, three query paths in rotating order, 9×2000 samples each, median of batch means. Previous client query: 0.468 microseconds; additional detection enabled: 1.700; disabled: 0.480. Batch ranges: 0.448–0.534, 1.678–1.942 and 0.463–0.669 microseconds respectively. This measures only CPU target queries, not whole Draw/Present, game FPS or other devices. Benchmark artifacts remain in an ignored local directory.
- CI selection is checked against the actual CTest list: only four overlay tests requiring graphics hardware are excluded by default; TargetState and ResourcesAndRegions remain included. This is a local selection check, not a new cloud workflow run.
- UsageSkillsTests 10/10, ExportProductTests 30/30 and ArchitectureTests 3/3 pass. All 147 generated files are current; 1238 local links in 220 Markdown files have no failures. Both integration source ZIPs match all 506 / 296 file digests and the MIT LICENSE.
- Both final source ZIPs are extracted outside the workspace. Using their bundled pinned dependencies and only public product/Overlay targets, D3D11 and D3D12 consumers build and run for each product: four passes. They verify both detection configurations, ClientArea/WindowFrame bindings, initially hidden Draw, provider reads, restore, actual full-monitor coverage, last-sample retention after close and no target mutation, without workspace source fallback.

Client coverage describes geometry rather than proving exclusive fullscreen or independent flip. Actual exclusive-fullscreen games, mixed-DPI monitor crossing and cross-GPU manual visual acceptance remain untested. These changes have not shipped with 0.8.0.

## Canvas usage guidance and 0.8.0 release preparation (December 27, 2026)

- The workspace version is prepared as 0.8.0; product versions remain VioletUI 0.15.0 / SlateUI 0.4.0. Bilingual release scope, migration guidance, Canvas usage and generated API/Skill references are synchronized. Canvas is an existing public capability; no drawing API is added.
- The Chinese and English UiCore guides contain the same code snippet. An external consumer linking only the public MeldraUI.UiRuntime target builds and runs in Release at 144 DPI, producing 92 vertices.
- Both standalone source packages are exported again with `--with-integrations` and extracted outside the workspace: all 504 VioletUI and 294 SlateUI file digests match. The 37 / 28 local links in six related guides per product resolve and stay inside their package.
- UsageSkillsTests.py 10/10, ExportProductTests.py 30/30, BuildVersionTests.py 4/4, ArchitectureTests.py 3/3 and DemoPackageTests.py 11/11 pass. All 147 generated files are current; 1236 local links in 220 Markdown files have no failures; 20 PNGs and four gallery documents are current; the shader generation contract check passes.
- The ten related CTests per Debug / Release configuration are recorded below. Only documentation and the workspace version changed afterward; hardware tests and manual visual acceptance were not repeated. The 0.8.0 tag and Release have not been created; the formal release workflow still awaits a release tag.

## Win32 overlay pipeline consolidation and lifecycle fixes (December 27, 2026)

Windows x64 / Visual Studio 2022:

- Both graphics backends share the module-private CompositionSurface for swap-chain description, DirectComposition binding, Resize and Present. Devices, queues, render targets and GPU synchronization remain backend-specific. Drawing still uses Runtime → RenderFrame → the official Dx11/Dx12 renderers, with no new public component or second Canvas/resource upload path. Size caches commit only after the swap chain and render targets are ready.
- Hidden and minimized surfaces advance empty Runtime frames without content callbacks, GPU submission or public presentation-index increments. The platform focus-loss path releases mouse capture; engine focus loss cancels held input and queued fast clicks, text and wheel events. Message waiting only fills the portion of 10 ms not already elapsed since this instance's previous Draw returned, preventing hidden-loop spinning.
- Debug and Release each pass 10 related CTests: both Containers tests, Engine.InputLifecycle, VioletUI.Keybind / Overlays, Hosting.Win32Overlay.ResourcesAndRegions, and the D3D11/D3D12 core host and VioletUI E2E tests. Real Win32 messages cover hiding while a mouse button is held, capture cancellation, fresh press/release after restoration, hidden closing, frame indices and bounded waiting. Native engine checks also cover trickled-input cancellation and fresh keyboard/text events after same-batch focus loss/restoration. VioletUI E2E validates real-window drawing and closing; it does not automatically click every button.
- GPU-free resource/region checks pass: real Win32 region union and clearing, coordinate rejection, retaining the previous region and retrying after an invalid HWND causes OS submission failure, and event-handle release when an exception follows acquisition. The DX12 Fence event now uses the same RAII ownership; no actual DX12 renderer-construction failure was injected.
- ArchitectureTests.py 3/3, UsageSkillsTests.py 10/10 and ExportProductTests.py 30/30 pass. Bilingual architecture/module guidance, public API comments and both products' generated usage references are synchronized.
- The VioletUI 0.15.0 standalone source ZIP with `--with-integrations` is exported and extracted outside the workspace; all 504 file digests match. D3D11/D3D12 consumer programs and the source-overlay usage template build in Release using only public product/host targets from the package. Each consumer completes three presented menu frames, three hidden calls, restoration and closing with exit code 0. Builds use bundled pinned sources without downloads or workspace fallback. The usage template is compile-checked, not counted as interactive acceptance.
- `UpdateUsageSkills.py --check`: 147 generated files current; `VerifyDocs.py`: 220 Markdown files and 1220 local links without failures; `git diff --check` passes.
- Scope: local automated input, lifecycle, real-window drawing and delivery checks. Cross-monitor mixed-DPI/manual visual acceptance, device-loss recovery and actual GPU/GDI resource-exhaustion injection were not performed.

## Card size parameters and shared Grid (December 27, 2026)

Windows x64 / Visual Studio 2022:

- Implemented optional pure measures on existing CardSlots and shared Dimension width/height on CardOptions (Auto/Fixed/Fill, min/max). MeasureCard returns the natural border box at an allocated width. Shared Grid composes Row/Column and box geometry for Rows/Masonry with original-item mappings, mixing arbitrary components and text. Card measurement/drawing share Box/Column and Divider trees; pure container measures follow actual pixel allocations and viewport rules.
- Debug passed 20 related CTests: Layout.Geometry / BoxModel / Grid, Containers.GeometryAndInput / ScrollAreaAndAutoResizer, VioletUI.Table / Tabs / LibraryCompletion / ComponentGeometry / MenuShell / Theme / ContainerComponents / Controls / ExtendedControls / Popover / PublicClient / Recipes / DemoLayout, and SlateUI.Isolation / Recipes. Release passed seven: the three Layout tests and VioletUI.ContainerComponents / PublicClient / Recipes / DemoLayout.
- Covered Auto/Fixed/Fill, min/max, explicit allocation overrides, first-frame footer allocation, one content submission, zero width/tiny rails, theme changes, fractional wrapping boundaries and 96/120/144/192/96 DPI. Existing unmeasured slots retain fixed-section, scrolling, clipping and exception regressions. Pure geometry covers breakpoints, hidden/empty items, shortest-column mapping, box geometry and invalid configuration.
- The default standalone VioletUI source package was exported. Source and usage templates copied into separate directories outside the workspace built in Release using only the package's public VioletUI::VioletUI target. Six Usage pages ran, including Auto Card, generic Rows/Masonry, mixed content and hidden items, producing 56520 recipe vertices. All 312 local links in the external usage materials exist and stay inside their directory. The build used bundled fixed sources without workspace fallback.
- ArchitectureTests.py 3/3, UsageSkillsTests.py 10/10 and ExportProductTests.py 30/30 passed. Generated documentation, templates and API/Skill source snapshots are synchronized.
- Documentation and skills: updated Card sizing/pure measurement, shared Grid, the six-page recipe index and UiRuntime pure sizing guidance. UpdateUsageSkills.py --check found all 147 generated files current; VerifyDocs.py checked 220 Markdown files and 1220 local links without failures. Skill entrypoint validation passed. Both local VioletUI skill installations were backed up and synchronized: each has 69 matching file digests and 312 valid links contained within its skill directory.
- Scope: pure geometry, headless real-engine regressions and public-client builds; no claim of manual real-window, mixed-monitor DPI or four-backend visual acceptance.

## VioletUI 0.15.0 version and usage Skill synchronization (December 27, 2026)

- The product manifest advances the base version from 0.14.0 to 0.15.0. Current bilingual product entrypoints, integration guides, API references and Skill source digests are synchronized. Guidance covers the default 24-LU brand section gap, fixed expanded width, persistence of manual preference and automatic-collapse toggle visibility.
- PublicClient and Recipes are rebuilt and pass in both Debug and Release. The generated version is 0.15.0; the public version API and compilable consumer recipes pass. `BuildVersionTests.py`: 4/4; `UsageSkillsTests.py`: 10/10; the Skill entrypoint format check passes.
- `UpdateUsageSkills.py --check`: 146 generated files current; `VerifyDocs.py`: 218 Markdown files and 1205 local links without failures; `git diff --check` passes.
- Both active local VioletUI Skill installations are backed up and synchronized. Each installation's 68 file digests match the repository source, and all 307 local links resolve. Source-package verification is not repeated for this version synchronization; the 0.14.0 package results below remain a historical baseline.

## VioletUI sidebar branding and collapse adjustment (December 27, 2026)

Windows x64 / Visual Studio 2022, using a separate build directory with integrations, demos, customer samples and testing enabled:

- Full Debug / Release builds pass, with 31 relevant CTests passing in each configuration. The selection is `^(VioletUI[.]|Layout[.]|Architecture.EngineBoundary|Hosting.Win32Overlay.*VioletE2E)`: product components, public clients, Recipes, DemoLayout, layout and engine boundaries, D3D11/D3D12 overlay E2E, DX9/DX11/DX12/Vulkan startup, DX11/DX12 WARP and Canvas startup.
- MenuShell uses real mouse events to cover custom-icon selection, stable expanded width, manual preference and responsive round trips, hidden automatic-collapse actions returning their allocation to navigation, a fixed toggle without a footer, and 96/144/192/96 DPI. The default toggle allocation is 38 LU with 6 LU above and below. Checks also cover padding in both manual modes, the brand/navigation gap, logo alignment, explicit themed navigationTop, alpha applied exactly once and slots submitted once per frame.
- Live local DX11 checks cover expanded, manually collapsed, narrow-window automatic collapse and restoration, with runtime captures retained for this review. Other backends only received the startup regressions above. Cross-monitor, mixed-DPI and all-backend manual visual acceptance remain unperformed.
- All 376 file digests in the default VioletUI 0.14.0 single-product source ZIP match. Extracted outside the workspace, Sample / Recipes build and run in Release. The product usage Skill is copied to a separate directory; all 302 local links resolve, and its template builds and runs Usage against that package with product samples disabled. These checks use bundled pinned dependencies without downloads or workspace source fallback. The detached template exposed an MSVC local-code-page compilation issue, fixed by explicitly enabling UTF-8 in the generated template.
- `UpdateUsageSkills.py --check`: 146 generated files current; `UsageSkillsTests.py`: 10/10; `ArchitectureTests.py`: 3/3; `VerifyDocs.py`: 218 Markdown files and 1200 local links without failures; `git diff --check` passes.
- The existing `--customer` trimmed export remains blocked by its content allowlist: `skills/violet-ui/SKILL.md` references `references/schemes.en.md`, which is omitted. That mode is not counted as passing. This change does not broaden delivery-tool content selection; package results above concern the default standalone source package.

Spacing follow-up: the default brand-to-navigation gap increases from 10 LU to the theme's `spacing.xl` (24 LU by default); navigation item spacing is unchanged. MenuShell and DemoLayout are rebuilt and pass in both Debug and Release. MenuShell checks the scaled brand gap and explicit navigationTop overrides. The DX11 demo is also rebuilt, and expanded/collapsed captures verify the new spacing. The full checks and source-package verification above are the baseline before this spacing adjustment; the source package has not been regenerated.

## Win32 overlay and skill-scheme refactor (December 22, 2026)

Windows x64 / Visual Studio 2022, separate build directory `build/overlay-verify` (`MELDRA_UI_BUILD_DEMOS=OFF`, `MELDRA_UI_BUILD_SAMPLES=OFF`, `MELDRA_UI_DEMO_VULKAN=OFF`, `BUILD_TESTING=ON`):

- D3D11 and D3D12 overlay backends each build core and VioletUI E2E tests: `MeldraUI.Hosting.Win32Overlay.Tests`, `...VioletE2E`, `MeldraUI.Hosting.Win32Overlay.D3D12.Tests` and `...D3D12.VioletE2E`, all passing in Debug / Release. Core coverage includes invalid-dimension rejection, zero-touch/non-passthrough window styles, frame indices, four/two presented frames, `RequestClose`, `Pump` after close, actual `SetCaptureExclusion(true/false)` and `excludeFromCapture` display affinity, built-in target client-area following with movement/resizing, hiding/restoring with the target, external state provider override, `nullopt` fallback, hidden provider state and clearing back to default (including re-hiding a provider-hidden window on the next frame after an external/shell re-show), plus `SetInteractiveRegions` input inside the menu, passthrough outside it and clearing back to a fully interactive window; `CaptureExclusion()` readback and `Win32OverlayCaptureGroup` atomically applying true/false across two layers with consistent `Effective()`. For a target-bound `topMost=false` overlay the test asserts `GW_OWNER == target` and no `WS_EX_TOPMOST`. A mouse-driven target-bound overlay with `activateOnClick=false` also asserts `WS_EX_NOACTIVATE` and that `WM_MOUSEACTIVATE` returns `MA_NOACTIVATE`; the host only styles/owns its own overlay windows and never rewrites target styles, owner, enabled state or messages. Live checking after clicking the menu found `GetForegroundWindow` still equal to the target and its minimize/close captions remained in the normal active appearance.
- The VioletUI E2E runs `violet_ui::Context`, `MenuState` and `DrawMenu` (Text, Switch, Button, status text and a close button) inside a real overlay HWND and DirectComposition swap chain, six frames on both D3D11 and D3D12. With the Debug overlay held on screen, a desktop capture confirms the real product menu appears in the transparent overlay. Core smoke separately checks through a Canvas rectangle that the transparent region keeps desktop pixels while the drawn rectangle blends translucently. These are desktop-capture smoke checks, not manual visual acceptance across GPUs or display combinations.
- The demo build `build/overlay-demo-verify` builds `Target`, D3D11/D3D12 `DirectDemo`, `InjectedDemo` (DLL) and `Injector` in Release. `BuildDemoPackage.ps1 -IncludeHardwareTests` builds `/MT`, packages and extracts 10 Release EXEs plus one overlay DLL: four WARP demos, extracted D3D11 direct overlay, D3D12 direct overlay and DLL injection/stop all pass. The demos find `VioletUI.Overlay.Target.exe` and use built-in target client-area following; the target supplies Win32 `Target Button A/B`, `Reset clicks` and a click counter, and clicking through the transparent HUD/outside the menu makes `GetWindowText` report `A=1, total=1`. HUD and interactive menu use separate `meldra::Runtime` instances so their platform input bindings cannot alternately clear focus/pointer state. The `clickThrough=true` HUD layer draws Canvas radar circles, cross lines, text and a moving skeleton each frame; only the menu layer keeps a window region. `WindowFromPoint` confirms target hits over buttons/HUD and overlay hits inside the menu. A live menu drag moved the window region from `(241,115)-(1221,771)` to `(271,161)-(1251,817)`, restoring click and drag input. A live runtime click on the menu `exclude-capture` switch changed both layers' display affinity together from `0/0` to `0x11/0x11`; the following `Graphics.CopyFromScreen` capture contained only the target window and omitted all HUD lines and menu pixels. Core tests cover `CaptureExclusion()` readback and atomic two-layer apply/rollback through `Win32OverlayCaptureGroup`. The `GetAsyncKeyState(VK_INSERT)` edge toggles `menuVisible`: first press hides the menu window while the HUD stays visible, second restores it; `toggleVirtualKey`/`--toggle-key` customize the key. The target-bound demo sets `topMost=false`: measured `GW_OWNER` for both menu and HUD equals the target and neither extended style contains `WS_EX_TOPMOST`; when other normal windows covered the target area, menu/HUD were hidden in the covered region and visible only on the exposed target strip, never painted over the covering window. Dragging the target title bar with 20 sampled steps kept both overlays visible and aligned at client offset `(0,0)`; geometry moves use `SWP_NOZORDER` and the target stays a normal window to avoid z-order fighting and flicker. `Graphics.CopyFromScreen` verifies default direct/injected captures keep the target and omit the overlay, while `--show-in-capture` shows the VioletUI menu, HUD and target buttons; the injected overlay is visible with affinity `0x11`. The gallery adds both real captures and validates 20 PNGs. This uses GDI screen capture and does not cover hardware capture cards or recorders ignoring affinity.
- After the skill refactor, `UpdateUsageSkills.py --check` finds 146 generated files current and `UsageSkillsTests.py` passes 10/10. `VerifyDocs.py` checks 218 first-party Markdown files and 1198 local links with no failures. `ArchitectureTests.py` passes 3/3, `ExportProductTests.py` 30/30, `DemoPackageTests.py` 11/11, and `UpdateReadmeGallery.py --check` finds 4 gallery documents and 20 PNGs current. The VioletUI 0.14.0 and SlateUI 0.4.0 `source-overlay` skill templates build against exported packages; the VioletUI `static-sdk` template builds against an installed SDK from `tools/binary-package/Build.ps1` and runs with `472 vertices`.
- The VioletUI 0.14.0 source package exported with `--with-integrations` contains the refactored skills, overlay module and public targets but no internal tests. An external verification project linked only the packaged public `VioletUI::VioletUI` and `MeldraUI::Hosting::Win32Overlay` targets, built its Release business sample and ran six frames with exit code 0. Hosted CI excludes `Hosting.Win32Overlay*` hardware tests unless `BuildRelease.ps1 -IncludeHardwareTests` is passed; both configurations were run locally.

## Scroll container regression (December 17, 2026)

Windows x64 / Visual Studio 2022, using the separate `build/scroll-area-review` build directory:

- Debug / Release library, tooling and demo-layout regressions: 39/39 each. Separately serialized graphics tests: 8/8 each, totaling 47/47 per configuration. Graphics coverage includes DX9, DX11, DX12, Vulkan, DX11/DX12 WARP, Canvas and SlateUI.
- Real pointer, click, drag and wheel regressions cover first-frame safe viewport sizes, right-edge clicks on nested controls, content/rail wheel input, nested edge handoff, two-axis corners, visibility/overflow changes, DPI/resizing and tiny allocations. Existing low-level ScrollArea overlay regressions remain passing.
- A consumer linking only the public product target checks full-width Slider badges and Input fields outside rails at 96/144/192 DPI. The Runtime input queue drives wheel scrolling over content and rails without business container handlers.
- Table pinned columns, fixed slots, menu navigation, Tabs and demo layouts pass. Generated API/Skill consistency, bilingual document links and gallery generation checks pass.
- The VioletUI customer source ZIP passes 346 file-digest checks and the MIT license check. Extracted into a separate directory, Sample and Recipes build and run in Debug / Release without depending on the workspace.

These are automated input, geometry and rendering checks, not manual visual acceptance of external clients or multiple monitors.

## Verified scope

December 9, 2026, Windows x64 / Visual Studio 2022:

| Scope | Result |
|---|---|
| Debug / Release library and tooling regressions | 42/42 each |
| Additional graphics-environment tests | 7/7 each; 49/49 total per configuration |
| Independent installed-SDK consumers | 2/2 in Debug and Release |
| Integration source ZIPs for both products | Independently built and ran Sample and Recipes in both configurations |
| Demo packaging tool | 11/11, including Chinese paths and CP1252 output |
| Extracted WARP demos | 384 frames each for VioletUI DX11 / DX12; 48 each for Canvas / SlateUI |

Windows automation also passed the 42 regressions, SDK consumers, source-package consumers and four extracted WARP demos. All six demo executables undergo ordinary/delayed DLL import checks, with font, license and file-digest verification. DX9 / Vulkan device execution was tested locally and is outside the cloud WARP results.

## Reproduce

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
cmake --build --preset release --parallel
ctest --preset release
python -B tools/ci/VerifyDocs.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/UpdateReadmeGallery.py --check
python -B tools/shaders/Generate.py --check
```

List the configured tests with `ctest --test-dir build/vs2022 -C Debug -N`. CTest entries, executable cases and assertions are separate counts. Without graphics hardware, use the default selection in the [automated build](GitHub-Actions.en.md); the full device matrix requires supported drivers.

Validate packages outside the source tree, check every manifest entry and build using only extracted sources or the installed SDK. See [getting started](Getting-Started.en.md) for demo commands/resources and [publishing](Publishing.en.md) for package generation.

## Coverage limits

- Automation covers layout, pagination, overlays, input, lifetimes, executors, platform revocation, shader contracts and package integrity.
- Win32 overlay hardware tests require a Windows desktop GPU/composition session; hosted CI excludes them by default and they are not part of the WARP matrix.
- DX11 / DX12 WARP checks software devices, not every hardware, driver or operating-system version.
- Complete manual visual acceptance across every control, backend and physical mixed-DPI display combination remains outstanding.
- Linux / macOS hosts, a second UI engine and symbol coexistence with arbitrary external ImGui binaries are unverified.
- Consumers own GPU synchronization, device recovery and actual host shutdown order. Generic demos do not replace application acceptance.
