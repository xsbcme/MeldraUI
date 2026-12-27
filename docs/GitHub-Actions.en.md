# GitHub builds and Releases

[中文](GitHub-Actions.md) | **English**

The [Windows packages workflow](../.github/workflows/windows-packages.yml) builds and publishes MeldraUI independently. Ordinary commits trigger builds; version tags trigger publication. No manual compilation in the browser or personal access token is required.

## Why Releases may have no new version

| Event | Output | Download location |
|---|---|---|
| Push to `main` or a Pull Request | Builds, tests and packages | Artifacts in the corresponding Actions run |
| Actions → Windows packages → Run workflow | The same packages, without creating a version | Artifacts in that run |
| Push a `v*` tag matching the workspace version | A Release and assets after validation | Releases |

Artifacts are retained for 14 days. Use versioned assets for distribution. Adding a workflow does not republish existing tags. No new version appears in Releases until a new tag is pushed.

## Tags follow the workspace version

The root `CMakeLists.txt` currently declares MeldraUI `0.9.0`; product manifests declare VioletUI `0.16.0` and SlateUI `0.5.0`. The workspace tag is `v0.9.0`, rather than a product version. The commands below create and push a tag only if it does not already exist; do not recreate existing tags. After merging and validating sources, run from the repository root:

```powershell
git tag v0.9.0
git push origin v0.9.0
```

Tags such as `v0.9.0-rc.1` are also accepted. A tag/CMake version mismatch fails before building. Tags without suffixes publish a regular Release marked Latest, including `0.x` versions. Only suffixes such as `-rc.1` mark a prerelease, which is not Latest. A Git tag identifies a commit; the pipeline creates its Release after validation, so failed or running builds may have only a tag. The older `v0.4.3` was published as a prerelease under the previous policy; historical tags remain unchanged.

Uploads go to a draft, published after every asset uploads successfully. Existing published versions and existing asset names are never overwritten. After failure, inspect the draft and logs, handle assets from the failed attempt, then rerun the failed job. Published corrections require a new version and tag.



## Package scope

The runner uses Windows 2022 / Visual Studio 2022 / x64. Binary packages expose C++20 APIs and contain Debug `/MDd` and Release `/MD` static libraries.

- VioletUI static SDK: VioletUI, shared runtime, current engine, DX11 renderer and execution adapters. It does not include binaries for other renderers or SlateUI.
- `MeldraUI-0.9.0-demos-windows-x64.zip`: ten standalone Release EXEs and one injectable overlay DLL (VioletUI DX9/DX11/DX12/Vulkan, Canvas DX11, SlateUI DX11, D3D11/D3D12 overlay direct demos, injector, target and `VioletUI.Overlay.Injected.dll`), the font, original licenses, bilingual instructions and component/WARP/overlay launchers. Extract completely and double-click `Start.cmd`, or `Start-WARP.cmd` for software rendering; overlay demos use `Start-Overlay-Direct.cmd`, `Start-Overlay-D3D12.cmd` or `Start-Overlay-Injected.cmd` and require a desktop GPU and DWM, with no WARP mode. A separate `/MT` build avoids development-tool and VC++ runtime installation requirements. Windows graphics APIs and a Vulkan driver are still system prerequisites. Demo hosts do not become SDK dependencies.
- Separate VioletUI and SlateUI source ZIPs: the selected product, dependencies and optional integrations, without the other product implementation or demo hosts. SlateUI remains a limited architecture-validation product.
- `release-info.json`: source commit, workspace/product versions, tag, platform, toolchain, configurations and local uncommitted-change status. Cloud builds reject modified checkouts.
- `SHA256SUMS.txt`: SHA-256 digests for every ZIP and the metadata. The demo ZIP also has complete internal file checksums and DLL import inventories for its executables. The project MIT license and original third-party notices are retained separately.

Matching product versions do not guarantee binary ABI compatibility across commits. Use the source commit and complete package from the relevant Release; match the actual MSVC version, architecture and runtime. Integrity digests do not establish trusted provenance or consumer compatibility. The [static SDK guide](../tools/binary-package/README.en.md) describes imported targets and font paths.

## Build and validation scope

The workflow checks usage documents, product skills, galleries and shader synchronization, compiles all four renderers and demos, and runs Debug/Release library contracts, pagination, overlays, execution, packaging tools and DX11/DX12 WARP tests.

GitHub-hosted runners do not guarantee physical GPUs or Vulkan drivers. By default, the original six graphics-environment Smoke tests, each backend's `Hosting.Win32Overlay` / `VioletE2E` hardware tests and `Renderer.VulkanSources` are excluded from execution. Their sources still compile. `Hosting.Win32Overlay.TargetState` / `ResourcesAndRegions`, which need no D3D device, remain mandatory alongside WARP and shader-compatibility tests. Cloud results do not establish universal GPU or manual visual acceptance. Use `-IncludeHardwareTests` locally with a complete graphics environment; see [validation](Validation.en.md).

The pipeline then rebuilds, archives and extracts the static SDK. Independent consumers resolve only the extracted installation and test frame generation, execution and the DX11 bytecode entry point. Both product source ZIPs undergo complete manifest/license verification, are extracted outside the source tree, and compile/run Sample and Recipes in Debug and Release. Those consumers disable graphics integrations to verify independent pure-UI use; they do not establish real-device acceptance for every source-package renderer.

A separate `/MT` demo build from the same commit checks normal and delay DLL imports before packaging. Dynamic VC runtimes, runtime shader compilers and non-allowlisted DLLs are rejected. Only the ten explicit executables, one overlay DLL, launchers and resources are included; tests, PDBs and developer-machine DLLs are excluded. After ZIP verification and extraction, DX11/DX12, Canvas and SlateUI run four finite-frame WARP smoke tests from an unrelated directory with only system directories in PATH. Tests require frame completion, resizing and geometry output. With `-IncludeHardwareTests`, the extracted overlay direct EXE and DLL injection/stop smoke also run. Compiling and packaging DX9/Vulkan does not establish their real-device execution on hosted runners.

Run the same pipeline locally with a new output directory outside the source tree:

```powershell
./tools/ci/BuildRelease.ps1 -WorkDirectory C:/temp/meldraui-ci
# Add -IncludeHardwareTests with a complete graphics environment.
```

Failures block publication and logs are retained where possible. Actual cloud success follows the Actions status for each commit. Workflow configuration alone does not prove a successful build or an existing Release.
