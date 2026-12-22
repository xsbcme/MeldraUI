# 已安装 Windows 静态 SDK

**中文** | [English](static-sdk.en.md)

当前 Windows 静态 SDK 只发布 VioletUI，产物为 Windows x64 / MSVC，Debug 使用 `/MDd`、Release 使用 `/MD`。它包含：

- `VioletUI::VioletUI`
- `MeldraUI.Renderer.Dx11`
- `MeldraUI.Execution`
- 可选 `MeldraUI.Execution.SerialWorker`

静态 SDK 不包含 SlateUI、Win32 平台绑定、`MeldraUI::Hosting::Win32Overlay`、DX9、DX12 或 Vulkan 目标。业务需要零接触叠加层时使用源码包 `--with-integrations` 的 `source-overlay` 方案，不能从静态 SDK 推断该目标存在。

设置 `VioletUI_DIR` 指向安装目录的 `lib/cmake/VioletUI`，使用：

```cmake
find_package(VioletUI CONFIG REQUIRED)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

`assets/static-sdk/` 只演示产品目标的无窗口帧流程；真实宿主仍需实现设备、交换链、提交与 Present。匹配包的 MSVC 工具集、架构与运行库，更新时替换整个包并重新链接全部配置，不要混用旧头文件或旧库。字体和声明随包内 `VioletUI_ASSETS_DIR` 与许可证文件交付。
