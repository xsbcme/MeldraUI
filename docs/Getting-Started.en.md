# Getting started

[中文](Getting-Started.md) | **English** · [Documentation index](README.en.md)

This guide builds the complete workspace locally. To embed a product, continue with [VioletUI integration](../products/VioletUI/docs/Integration.en.md) or [SlateUI integration](../products/SlateUI/docs/Integration.en.md).

## Requirements

| Dependency | Purpose |
|---|---|
| C++20 compiler | Verified with Visual Studio 2022 / MSVC x64 |
| CMake 3.24+ | Configure, build, and CTest; the root preset uses the VS 2022 generator |
| Windows SDK | Windows demos and optional graphics integrations; installed with the VS C++ desktop workload |
| Python 3, optional | Source export and tool tests; Python checks are not registered when Python is unavailable |
| Graphics driver | Required by the selected backend; DX11/DX12 also support WARP, Vulkan requires a working Vulkan driver |

Dependency source and the demo font are bundled. Normal builds do not need network access, a package manager, or a separate Vulkan SDK. UI-only builds may serve as a porting starting point, but verified Linux/macOS hosts are not included.

## Naming and build directories

| Layer | Current name |
|---|---|
| Workspace directory and root CMake project | `MeldraUI` |
| Shared header prefix and C++ namespace | `meldra/...`, `meldra` |
| Shared CMake targets | `MeldraUI.Layout`, `MeldraUI.UiCore`, `MeldraUI.UiRuntime` |
| Build options | `MELDRA_UI_*`, such as `MELDRA_UI_BUILD_DEMOS` |
| Product APIs | Keep `violet_ui/...` / `violet_ui` and `slate_ui/...` / `slate_ui` |

For example, the shared runtime entry is `#include <meldra/runtime/Runtime.h>` and `meldra::Runtime`. After moving a workspace, configure CMake from the new location; do not reuse a CMakeCache or generated project tied to the previous absolute path. Product names and the third-party Dear ImGui engine name are separate from the workspace brand.

## Build all demos

From the repository root in PowerShell:

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
```

For Release:

```powershell
cmake --build --preset release --parallel
ctest --preset release
```

`Build.cmd` and `Build.cmd Release` provide shortcuts. The solution is `build/vs2022/MeldraUI.sln`, with `VioletUI.Demo.Dx11` as startup target. Executables are under `build/vs2022/bin/Debug/` or `Release/`; the build copies the font into the adjacent `assets/` directory.

## Run and select a page

```powershell
.\RunDemo.cmd Dx11 Debug
.\RunDemo.cmd Dx9 Release
.\RunDemo.cmd Dx12 Release
.\RunDemo.cmd Vulkan Release
.\RunAllDemos.cmd Release
```

Script arguments are backend and configuration, defaulting to Dx11 and Debug. To pass additional arguments, run the executable directly:

```powershell
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=0
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=2
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=7
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --warp
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx12.exe --warp
```

`--page=N` uses the [15-page catalog](Component-Demos.en.md). WARP is available for DX11/DX12. `--smoke-test` traverses pages, scrolls content, resizes the host, and exits; it is not the normal interactive mode. `--frames=N` limits execution to a number of frames.

The independent SlateUI sample is `build/vs2022/bin/Debug/SlateUI.Demo.Dx11.exe`. It does not contain the full VioletUI catalog.

## Configuration options

| CMake option | Default / meaning |
|---|---|
| `MELDRA_UI_BUILD_DEMOS` | `ON`; disable for a UI-only workspace build |
| `BUILD_TESTING` | Root CTest defaults to `ON`; source packages disable internal tests |
| `MELDRA_UI_DEMO_VULKAN` | `ON`; controls the Vulkan demo |
| `MELDRA_UI_BUILD_SAMPLES` | `OFF`; enables public API samples without a graphics device |
| `MELDRA_UI_UI_ENGINE` | `ImGui`, currently the only implementation; other values fail explicitly |
| `MELDRA_UI_RENDERER_VULKAN` | `ON` in the optional renderer module; controls its Vulkan adapter |
| `MELDRA_UI_IMGUI_TARGET` | Advanced source-target reuse; requires the private ABI and is not arbitrary binary compatibility |

Disabling the Vulkan demo also disables the Vulkan integration used by the demo host. When adding `integration/renderers` independently, use its own `MELDRA_UI_RENDERER_VULKAN` option.

## UI-only build and public samples

```powershell
cmake -S . -B build/ui-only -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/ui-only --config Release
.\build\ui-only\bin\Release\VioletUI.Sample.exe
.\build\ui-only\bin\Release\SlateUI.Sample.exe
```

These samples generate and inspect drawing frames; they do not open graphics windows. The root workspace still includes both products. For a single product, use `cmake -S products/VioletUI -B build/violet-only` or an [exported source package](Publishing.en.md). Standalone-product output paths depend on the generator and configuration and do not inherit the root scripts' `bin` convention.

## Static MSVC runtime

Keep static-runtime builds separate to avoid mixing `/MD` and `/MT` artifacts:

```powershell
cmake -S . -B build/release-static -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>' -DBUILD_TESTING=ON
cmake --build build/release-static --config Release --parallel
ctest --test-dir build/release-static -C Release --output-on-failure
```

`/MT` describes C/C++ runtime linkage only. Graphics APIs, drivers, and runtime assets retain their own requirements. Distribute the adjacent `assets/` directory and applicable dependency notices with demos; sending only an executable omits the bundled Chinese font.

## Next steps

- Product use: [integration](../products/VioletUI/docs/Integration.en.md), [components](../products/VioletUI/docs/Components.en.md), [theme](../products/VioletUI/docs/Theme.en.md).
- Component development: [architecture](Architecture.en.md), [component standard](Component-Standards.en.md), [style standard](Style-Standards.en.md).
- Troubleshooting: [FAQ](FAQ.en.md), [validation](Validation.en.md).
- Delivery: [publication and source export](Publishing.en.md).
