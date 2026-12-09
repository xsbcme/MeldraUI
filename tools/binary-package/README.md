# VioletUI 静态库开发包

**中文** | [English](README.en.md)

此入口构建 Windows x64、MSVC 的 VioletUI 与 DX11 开发包，包含 Debug 和 Release 静态库、公开头文件、字体和第三方许可证。使用动态 MSVC 运行库（/MD、/MDd）。

```powershell
.\tools\binary-package\Build.ps1 -Output 'D:\packages\violetui-0.12.0'
```

输出目录必须不存在。可选参数 `-BuildDirectory` 指定独立构建目录。两种配置均构建并安装成功后，临时目录才会转为输出目录。失败时临时目录保留用于排查。

使用方可在 CMake 中设置 `VioletUI_DIR` 为包内 `lib/cmake/VioletUI`，通过 `find_package(VioletUI CONFIG REQUIRED)` 导入 `VioletUI::VioletUI` 和 `MeldraUI.Renderer.Dx11`，字体路径由 `VioletUI_ASSETS_DIR` 提供。开发包与对应的 MSVC 版本、架构和运行库配置匹配后使用。

包内也提供 `MeldraUI.Execution` 和可选的 `MeldraUI.Execution.SerialWorker`。
宿主队列与库工作线程按需链接；产品目标不强制依赖线程实现。执行器清理协议见
[执行接入](../../integration/execution/README.md)。

交付包内的 `docs/execution` 和 `docs/renderers` 保留双语契约说明；当前二进制包仅包含 DX11 图形接入，其余图形目标使用源码包。

`docs/Host-Integration-Migration.md/.en.md` 提供双语重构迁移说明；仓库对应入口见[宿主接口重构与迁移](../../docs/Host-Integration-Migration.md)。

更新时生成一个新目录，使用方整体替换开发包并运行自身测试。产品版本来自 VioletUI 的 product.json，当前源码改动也会进入该次生成的包。

项目 MIT 许可证安装至包根 `LICENSE`；第三方及字体的原始许可分别保留，不由项目许可替代。
