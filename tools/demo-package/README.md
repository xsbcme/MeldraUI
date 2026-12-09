# MeldraUI Windows 演示包

**中文** | [English](README.en.md)

完整解压 ZIP 后双击 `Start.cmd`，打开 VioletUI DX11 组件演示。无需编译、Visual Studio、CMake 或额外安装 VC++ 运行库。请保留程序旁的 `assets` 目录。

如果默认图形设备不可用，双击 `Start-WARP.cmd` 使用 Windows 软件渲染。WARP 性能较低，适合先查看界面和排查驱动问题。

| 程序 | 内容与环境要求 |
|---|---|
| `VioletUI.Demo.Dx11.exe` | 完整组件演示，默认推荐；支持 `--warp` |
| `VioletUI.Demo.Dx9.exe` | 相同组件内容的 DX9 接入；需要兼容图形设备 |
| `VioletUI.Demo.Dx12.exe` | 相同组件内容的 DX12 接入；支持 `--warp` |
| `VioletUI.Demo.Vulkan.exe` | 相同组件内容的 Vulkan 接入；需要系统 Vulkan loader 及兼容驱动 |
| `VioletUI.Canvas.Dx11.exe` | Canvas 与图片绘制演示；支持 `--warp` |
| `SlateUI.Demo.Dx11.exe` | 少量独立组件的架构演示，不是完整第二组件库；支持 `--warp` |

目标系统为 Windows 10/11 x64。演示独立使用 Release `/MT` 静态运行库；静态 SDK 使用自己的 `/MD`、`/MDd` 构建，两类包用途不同。图形 API、窗口系统和驱动仍由操作系统提供；Vulkan SDK 不是运行前提，Vulkan 驱动是。包内不分发系统 DLL，不需要运行时 shader 编译器。

菜单可拖动和调整大小，页面演示控件、布局、表单、分页和浮层。自动冒烟检查会轮换页面和改变窗口尺寸，不代表全部驱动、真实多屏 DPI 或人工视觉验收。

在 PowerShell 中进行有限帧运行：

```powershell
.\VioletUI.Demo.Dx11.exe --warp --smoke-test --frames=384
.\VioletUI.Demo.Dx12.exe --warp --smoke-test --frames=384
```

`release-info.json` 记录工作区/产品版本、源码提交、运行库与各程序导入表。`SHA256SUMS.txt` 覆盖包内全部其他文件。它们用于确认完整性，不能替代可信下载来源。

项目自有代码见 [MIT LICENSE](../../LICENSE)，第三方代码和字体见[第三方声明](THIRD_PARTY_NOTICES.md)。本包不包含开发头文件或静态 SDK；开发者应下载同一 Release 的 SDK 或源码包。
