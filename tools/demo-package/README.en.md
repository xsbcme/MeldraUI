# MeldraUI Windows demos

[中文](README.md) | **English**

Extract the complete ZIP and double-click `Start.cmd` to open the VioletUI DX11 component demo. No compilation, Visual Studio, CMake, or separate VC++ runtime installation is needed. Keep the `assets` directory next to the executables.

If the default graphics device is unavailable, double-click `Start-WARP.cmd` for Windows software rendering. WARP is slower but useful for trying the UI and diagnosing driver problems.

| Executable | Contents and requirements |
|---|---|
| `VioletUI.Demo.Dx11.exe` | Full component demo; recommended default; supports `--warp` |
| `VioletUI.Demo.Dx9.exe` | Same component content through DX9; requires compatible graphics hardware |
| `VioletUI.Demo.Dx12.exe` | Same component content through DX12; supports `--warp` |
| `VioletUI.Demo.Vulkan.exe` | Same component content through Vulkan; requires the system Vulkan loader and a compatible driver |
| `VioletUI.Canvas.Dx11.exe` | Canvas and image rendering demo; supports `--warp` |
| `SlateUI.Demo.Dx11.exe` | Architecture demonstration of a few independent components, not a complete second component library; supports `--warp` |
| `VioletUI.Overlay.Target.exe` | Ordinary target window used as the background for the transparent overlay |
| `VioletUI.Overlay.DirectDemo.exe` | Standalone EXE creates a transparent overlay with the default D3D11 backend; capture-excluded by default |
| `VioletUI.Overlay.DirectDemo.D3D12.exe` | Same API/layout using the D3D12 backend |
| `VioletUI.Overlay.Injected.dll` | Injected into the target process and creates the transparent overlay inside it |
| `VioletUI.Overlay.Injector.exe` | Injects the DLL into a PID and invokes its start/stop exports |

Targets Windows 10/11 x64. Demos use a separate Release `/MT` build with the static runtime. The SDK has its own `/MD` and `/MDd` builds for development. Graphics APIs, windowing, and drivers are still supplied by the operating system. The Vulkan SDK is unnecessary at runtime; a Vulkan driver is required. No system DLLs are redistributed, and runtime shader compiler DLLs are unnecessary.

Move or resize the menu and explore components, layouts, forms, pagination, and overlays. Automated smoke tests cycle pages and resize windows; they do not establish every driver's compatibility, physical mixed-DPI behavior, or manual visual acceptance.

## Transparent overlay demos

`Start-Overlay-Direct.cmd` starts the target and creates the VioletUI transparent overlay from a standalone EXE; `Start-Overlay-D3D12.cmd` does the same through the D3D12 backend. `Start-Overlay-Injected.cmd` starts the target, obtains its PID and injects `VioletUI.Overlay.Injected.dll` so the same overlay is created inside the target process. All require a Windows desktop GPU and DWM; WARP is not supported.

The overlay is topmost, interactive and movable with `Alt + left-drag` by default, and enables `WDA_EXCLUDEFROMCAPTURE`: it is visible on the physical display and closes on `Close overlay`, while Snipping Tool and recorders honoring display affinity capture the target without the overlay. Run `VioletUI.Overlay.DirectDemo.exe --show-in-capture` to turn exclusion off for a visible comparison with the same layout. Hardware capture cards, cameras filming the screen or ignoring display affinity are not controlled; injection is only for this demo and hides no process or module.

Manual injection and stop:

```powershell
$target = Start-Process .\VioletUI.Overlay.Target.exe -PassThru
.\VioletUI.Overlay.Injector.exe $target.Id
.\VioletUI.Overlay.Injector.exe $target.Id --stop
```

For finite-frame runs in PowerShell:

```powershell
.\VioletUI.Demo.Dx11.exe --warp --smoke-test --frames=384
.\VioletUI.Demo.Dx12.exe --warp --smoke-test --frames=384
```

`release-info.json` records workspace/product versions, source commit, runtime, each executable's DLL imports and the overlay DLL. `SHA256SUMS.txt` covers every other file. Integrity checks do not replace a trusted download source.

Project-owned code uses [MIT](../../LICENSE); see [third-party notices](THIRD_PARTY_NOTICES.en.md) for dependencies and the font. This bundle contains no development headers or static SDK. Download the SDK or sources from the same Release for development.
