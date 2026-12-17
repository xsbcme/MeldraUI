# Validation and reproduction

[中文](Validation.md) | **English**

This page records workspace validation baselines and reproduction steps. Results depend on source version, build options and environment. Consult the matching commit's Actions run for automated build results.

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
- DX11 / DX12 WARP checks software devices, not every hardware, driver or operating-system version.
- Complete manual visual acceptance across every control, backend and physical mixed-DPI display combination remains outstanding.
- Linux / macOS hosts, a second UI engine and symbol coexistence with arbitrary external ImGui binaries are unverified.
- Consumers own GPU synchronization, device recovery and actual host shutdown order. Generic demos do not replace application acceptance.
