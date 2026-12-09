# Validation and reproduction

[中文](Validation.md) | **English**

This page describes the workspace 0.4.2 baseline and how to reproduce it. Results depend on source version, build options and environment. For later versions, consult the Actions run for the matching commit.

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
- DX11 / DX12 WARP checks software devices, not every hardware, driver or operating-system version.
- Complete manual visual acceptance across every control, backend and physical mixed-DPI display combination remains outstanding.
- Linux / macOS hosts, a second UI engine and symbol coexistence with arbitrary external ImGui binaries are unverified.
- Consumers own GPU synchronization, device recovery and actual host shutdown order. Generic demos do not replace application acceptance.
