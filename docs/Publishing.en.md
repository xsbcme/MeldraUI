# Publishing and source packages

[中文](Publishing.md) | **English**

MeldraUI-owned code uses the [MIT license](../LICENSE). Source distributions, static SDKs and demo bundles retain it. Third-party code and fonts retain their original licenses; see [notices](../THIRD_PARTY_NOTICES.en.md).

## Distribution formats

| Format | Purpose |
|---|---|
| Full source repository | Products, shared layers, engine, integrations, demos, tests and build tools |
| Single-product source package | One product and exact dependencies, optionally integrations/demos, for independent offline builds |
| Windows static SDK | Installed VioletUI, shared runtime, DX11 and executor targets; Debug `/MDd`, Release `/MD` |
| Windows demo ZIP | Ten Release `/MT` EXEs and one injectable overlay DLL with font, licenses and launchers for direct evaluation |

Single-product exports exclude the other product implementation. SlateUI is currently an independent architecture sample with a component subset. Demo hosts are not SDK dependencies.

## Export sources

Run Python 3 from the repository root, using a new output path:

```powershell
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-source
python -B tools/ExportProduct.py VioletUI --with-integrations --output dist/VioletUI-integrations
python -B tools/ExportProduct.py VioletUI --with-demos --output dist/VioletUI-demos
python -B tools/ExportProduct.py SlateUI --output dist/SlateUI-source
```

`product.json` declares product, shared-module and integration scope; `dependencies.lock.json` pins dependencies. The exporter validates, stages and produces a directory/ZIP, then checks every SHA-256 digest. Failures clean partial outputs; existing outputs are never overwritten. `source-manifest.json` supports integrity checks.

See [consumer packages](Customer-Delivery.en.md) for the focused entry-point mode.

## Independent consumption

Extract the ZIP outside the source tree:

```powershell
cmake -S . -B build -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build --config Release
./build/bin/Release/VioletUI.Sample.exe
```

Use the matching executable for SlateUI. Sample and Recipes generate neutral drawing frames without a graphics window; run graphical demos separately. Use package-local dependencies without linking back to the original workspace. Validate static SDK imports and runtime matching with the [installed consumer](../tools/binary-package/README.en.md).

## Version releases

### 0.9.1 capture-exclusion call-path patch

Relative to `v0.9.0`, this patch moves Win32Overlay's screenshot/recording exclusion from user32's `SetWindowDisplayAffinity` / `GetWindowDisplayAffinity` to the native win32u system calls. On x64, the first use in a process reads the service numbers from the running build's `win32u.dll` stubs and builds the module's own syscall gate; no version number is hard-coded. A failed resolution blocks with a named reason and does not fall back to user32 or to the win32u exports. The path is x64-only, enforced at compile time. Public APIs, default option semantics and the capture boundary (still only capture paths honoring `WDA_EXCLUDEFROMCAPTURE`) are unchanged, so only the workspace patch version advances; VioletUI `0.16.0` and SlateUI `0.5.0` stay the same.

On this Windows 10 22H2 (19045) machine the six `Hosting.Win32Overlay*` tests pass 6/6 in each of Debug and Release, covering D3D11/D3D12 overlay set, readback, clear and multi-layer coordination. Other Windows versions and the blocked-stub branch were not exercised on real machines; the matching-tag workflow reruns regressions in its supported build environment.

The release tag is `v0.9.1`; the asset scope matches `v0.9.0`.

### 0.9.0 performance release

Compared with `v0.8.0`, the workspace advances to `0.9.0`, VioletUI to `0.16.0`, and SlateUI to `0.5.0`. This release consolidates table selection and clipping, pure layout measurement, Runtime drawing, input buffers, font-atlas snapshots and CPU conversion in all four renderers. Optional overlay target-state detection is enabled by default. Pinned third-party dependencies are unchanged.

Migration and usage contracts:

- Table builds a selection snapshot at invocation entry; its own interactions update immediately. Direct caller-selection edits in content callbacks appear on the next Table invocation, and final `selectionChanged` still reflects those edits.
- Custom columns share variable-height clipping only when every custom column provides pure `cellMeasure`. Each row/column is measured once without replaying drawing callbacks. Missing measurements retain full submission; underestimated heights are explicitly rejected.
- The additive `InputQueue::Take(destination)` clears and swaps reusable storage. The original owning `Take()` is unchanged; Runtime automatically uses the reusable path.
- Win32Overlay enables `detectTargetState` by default. Disabling it skips extra detection while preserving baseline tracking and visibility. Monitor coverage is a geometric observation and does not guarantee overlays over exclusive fullscreen.

Final local Debug / Release CTest runs each pass 59/59, and both standalone source packages pass offline consumer checks. Against the previous optimized baseline, the 10,000-row half-selected table changes from 404.233 ms to 19.073 ms; measured variable-height rows with pinned columns change from 26.376 ms to 2.192 ms. These are specific CPU stress cases, not FPS measurements. Masonry reduces measurements and allocations without a stable CPU speedup claim. See [validation](Validation.en.md) for complete data and cases without speedups. No new manual visual, multi-monitor or cross-GPU acceptance is claimed.

The release tag is `v0.9.0`. Assets include demos, the VioletUI static SDK, both source packages with integrations, version metadata and SHA-256 checksums. The matching-tag workflow publishes after build, independent-consumer and asset checks; the actual workflow and Releases page determine completion.

### 0.8.0 release scope

Compared with `v0.7.0`, this range includes the merged sidebar branding/menu-icon customization, manual and responsive collapse, Card natural-height parameters and pure measurement, generic Grid Rows/Masonry layout, and Win32 overlay pipeline/lifecycle fixes. Because it contains new public capabilities, the workspace version is `0.8.0`; product manifests remain VioletUI `0.15.0` and SlateUI `0.4.0`. Canvas custom drawing already exists; this update adds bilingual usage guidance and generated references.

Migration: use `const` rather than `constexpr` for Page/NavigationItem arrays containing icon callbacks. Card section measurement callbacks return only content height at the allocated content width; MeasureCard computes the natural border-box size without replaying drawing slots. Rows/Masonry belong to generic layout. Invalid interactive-region coordinates or OS submission failures now throw and should be handled at the application run boundary; failure preserves the previous region and permits retry.

The `v0.8.0` tag identifies the 0.8.0 source. The corresponding release workflow and Releases page determine whether publication is complete and assets are available. See the [validation record](Validation.en.md) for completed checks. A matching-tag workflow performs the full build, independent-consumer, demo and asset checks for publication.

### Release process

The root CMake project defines the workspace version; each `product.json` defines its product version. Release tags use the workspace version. The `GetBuildInfo` build revision counter does not replace the source commit or tag.

Versions follow [Semantic Versioning 2.0.0](https://semver.org/), assessed against public contracts and package contents rather than speedup magnitude or changed line counts:

- Compatible fixes and internal performance optimizations increment `PATCH`. Compatible public additions or public API deprecations increment `MINOR` and reset the patch number.
- From `1.0.0`, incompatible public-contract changes increment `MAJOR` and reset minor and patch numbers. SemVer defines `0.y.z` as initial development; this project also increments the minor number for incompatible contracts during that phase and documents migration requirements.
- Product versions cover delivered public shared mechanisms and optional integrations, not only their own widget headers. Shared public additions require evaluating every affected product; purely internal shared optimizations can still use patch releases.
- Published versions and tags are immutable. Prereleases use identifiers such as `-rc.1`; build metadata and revision counters do not replace version increments.

[GitHub Actions](GitHub-Actions.en.md) creates development artifacts for ordinary commits. Matching `v*` tags create Releases after builds, regressions, independent consumers and demo-package checks pass. Tags without suffixes, including `0.x`, publish regular releases marked Latest; suffixes such as `-rc` publish prereleases. Uploads begin as drafts and become public only when complete. Published tags, releases and same-name assets are never overwritten; fixes use a new version.

Release notes describe user-visible changes, migration, dependencies, build configurations and actual verification limits. Before release, check links and generated usage/skills, gallery and shaders, plus regressions relevant to the change. See [validation](Validation.en.md) and [repository contents](Repository-Contents.en.md).
