# Installed Windows static SDK

[中文](static-sdk.md) | **English**

The current Windows static SDK ships VioletUI only, as Windows x64 / MSVC artifacts using `/MDd` for Debug and `/MD` for Release. It contains:

- `VioletUI::VioletUI`
- `MeldraUI.Renderer.Dx11`
- `MeldraUI.Execution`
- optional `MeldraUI.Execution.SerialWorker`

The static SDK contains no SlateUI, Win32 platform binding, `MeldraUI::Hosting::Win32Overlay`, DX9, DX12 or Vulkan target. For a zero-touch overlay, use the `source-overlay` scheme from a source package exported with `--with-integrations`; never infer that the target exists in the SDK.

Set `VioletUI_DIR` to the installation's `lib/cmake/VioletUI` and use:

```cmake
find_package(VioletUI CONFIG REQUIRED)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

`assets/static-sdk/` demonstrates only the product target's windowless frame flow; a real host still supplies the device, swap chain, submission and Present. Match the package's MSVC toolset, architecture and runtime. For upgrades, replace the whole package and relink every configuration; do not mix old headers or libraries. Fonts and notices are delivered with `VioletUI_ASSETS_DIR` and the package licence files.
