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

### 0.8.0 release scope

Compared with `v0.7.0`, this range includes the merged sidebar branding/menu-icon customization, manual and responsive collapse, Card natural-height parameters and pure measurement, generic Grid Rows/Masonry layout, and Win32 overlay pipeline/lifecycle fixes. Because it contains new public capabilities, the workspace version is `0.8.0`; product manifests remain VioletUI `0.15.0` and SlateUI `0.4.0`. Canvas custom drawing already exists; this update adds bilingual usage guidance and generated references.

Migration: use `const` rather than `constexpr` for Page/NavigationItem arrays containing icon callbacks. Card section measurement callbacks return only content height at the allocated content width; MeasureCard computes the natural border-box size without replaying drawing slots. Rows/Masonry belong to generic layout. Invalid interactive-region coordinates or OS submission failures now throw and should be handled at the application run boundary; failure preserves the previous region and permits retry.

The `v0.8.0` tag identifies the 0.8.0 source. The corresponding release workflow and Releases page determine whether publication is complete and assets are available. See the [validation record](Validation.en.md) for completed checks. A matching-tag workflow performs the full build, independent-consumer, demo and asset checks for publication.

### Release process

The root CMake project defines the workspace version; each `product.json` defines its product version. Release tags use the workspace version. The `GetBuildInfo` build revision counter does not replace the source commit or tag.

[GitHub Actions](GitHub-Actions.en.md) creates development artifacts for ordinary commits. Matching `v*` tags create Releases after builds, regressions, independent consumers and demo-package checks pass. Tags without suffixes, including `0.x`, publish regular releases marked Latest; suffixes such as `-rc` publish prereleases. Uploads begin as drafts and become public only when complete. Published tags, releases and same-name assets are never overwritten; fixes use a new version.

Release notes describe user-visible changes, migration, dependencies, build configurations and actual verification limits. Before release, check links and generated usage/skills, gallery and shaders, plus regressions relevant to the change. See [validation](Validation.en.md) and [repository contents](Repository-Contents.en.md).
