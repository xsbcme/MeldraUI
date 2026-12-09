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

Targets Windows 10/11 x64. Demos use a separate Release `/MT` build with the static runtime. The SDK has its own `/MD` and `/MDd` builds for development. Graphics APIs, windowing, and drivers are still supplied by the operating system. The Vulkan SDK is unnecessary at runtime; a Vulkan driver is required. No system DLLs are redistributed, and runtime shader compiler DLLs are unnecessary.

Move or resize the menu and explore components, layouts, forms, pagination, and overlays. Automated smoke tests cycle pages and resize windows; they do not establish every driver's compatibility, physical mixed-DPI behavior, or manual visual acceptance.

For finite-frame runs in PowerShell:

```powershell
.\VioletUI.Demo.Dx11.exe --warp --smoke-test --frames=384
.\VioletUI.Demo.Dx12.exe --warp --smoke-test --frames=384
```

`release-info.json` records workspace/product versions, source commit, runtime, and each executable's DLL imports. `SHA256SUMS.txt` covers every other file. Integrity checks do not replace a trusted download source.

Project-owned code uses [MIT](../../LICENSE); see [third-party notices](THIRD_PARTY_NOTICES.en.md) for dependencies and the font. This bundle contains no development headers or static SDK. Download the SDK or sources from the same Release for development.
