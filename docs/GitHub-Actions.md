# GitHub 自动构建与 Releases

**中文** | [English](GitHub-Actions.en.md)

[Windows packages 工作流](../.github/workflows/windows-packages.yml) 为 MeldraUI 独立构建与发布。普通提交自动构建，版本标签自动发布；无需在网页手动编译，也无需配置个人访问令牌。

## 为什么 Releases 可能没有新版本

| 操作 | 生成什么 | 去哪里下载 |
|---|---|---|
| 推送 `main` 或提交 Pull Request | 编译、测试与开发包 | 对应 Actions 运行的 Artifacts |
| Actions → Windows packages → Run workflow | 同样的构建与开发包，不创建版本 | 对应运行的 Artifacts |
| 推送与工作区版本一致的 `v*` 标签 | 构建验收后自动发布版本和附件 | Releases |

Artifacts 保留 14 天。正式分发使用版本附件。新增工作流不会补发已有标签；未推送新标签时，Releases 没有新增版本属于预期行为。

## 标签对应工作区版本

根 `CMakeLists.txt` 当前为 MeldraUI `0.9.0`，产品清单分别为 VioletUI `0.16.0` 和 SlateUI `0.5.0`。对应的工作区标签为 `v0.9.0`，不能用产品版本替代；以下命令仅用于创建并推送尚不存在的标签，不重建已有标签。源码合并并验证后，在仓库根运行：

```powershell
git tag v0.9.0
git push origin v0.9.0
```

也接受 `v0.9.0-rc.1`。构建前检查标签与 CMake 版本，不一致则拒绝。无后缀标签发布正式 Release 并设置为 Latest，`0.x` 也遵循此规则；只有 `-rc.1` 等带后缀标签标记为 prerelease，不设为 Latest。Git tag 只标记提交，Release 则由流水线在验证通过后创建；失败或仍在构建时可能只有 tag。旧版 `v0.4.3` 按旧规则发布为预发布，历史 tag 保持原样。

上传先进入草稿，全部附件上传成功后公开；已发布的同名版本和已有同名附件不覆盖。失败后查看草稿及日志，处理本次失败附件，再重跑失败任务；已发布的修复使用新版本和新标签。

## 交付范围

运行器为 Windows 2022 / Visual Studio 2022 / x64。二进制包使用 C++20 公共接口，包含 Debug `/MDd` 与 Release `/MD` 静态库。

- VioletUI 静态 SDK：VioletUI、共享运行时、当前引擎、DX11 提交器及执行接入；不包含其他 renderer 的二进制或 SlateUI 二进制。
- `MeldraUI-0.9.0-demos-windows-x64.zip`：十个独立 Release EXE 与一个可注入叠加层 DLL（VioletUI DX9/DX11/DX12/Vulkan、Canvas DX11、SlateUI DX11、叠加层直启 D3D11/D3D12、注入器、目标窗口与 `VioletUI.Overlay.Injected.dll`），附字体、原始许可证、双语说明及组件/WARP/叠加层启动脚本。完整解压后双击 `Start.cmd`；无硬件设备可试 `Start-WARP.cmd`；叠加层用 `Start-Overlay-Direct.cmd`、`Start-Overlay-D3D12.cmd` 或 `Start-Overlay-Injected.cmd`（需要桌面 GPU 与 DWM，不支持 WARP）。使用单独 `/MT` 构建，不需开发工具或额外 VC++ 运行库。不把独立演示宿主加入 SDK 依赖。
- VioletUI 与 SlateUI 各自的源码 ZIP：包含所属产品、依赖与可选接入，不含另一产品实现或演示宿主。SlateUI 仍是部分独立组件的架构验证。
- `release-info.json`：源码提交、工作区/产品版本、标签、平台、工具链、配置及本地未提交标记。云端拒绝有改动的检出目录。
- `SHA256SUMS.txt`：全部 ZIP 和元数据的 SHA-256 摘要。演示 ZIP 内还有覆盖全部文件的独立摘要及各 EXE 的 DLL 导入清单。项目 MIT 与第三方原始声明分别保留。

产品版本相同不保证不同提交的二进制 ABI 相同。以对应 Release 的源码提交和整包为单位使用，匹配实际 MSVC 版本、架构与运行库。完整性摘要不能替代可信来源和消费方适配验收。[静态包说明](../tools/binary-package/README.md)解释导入目标与字体路径。

## 构建与测试边界

工作流检查用法文档、产品 Skill、图库和着色器同步，编译所有四个 renderer 和演示，执行 Debug/Release 的库契约、分页、弹层、执行器、打包工具及 DX11/DX12 WARP 测试。

GitHub 托管运行器不保证物理 GPU 或 Vulkan 驱动。因此默认不运行原六项依赖图形环境的 Smoke 测试、D3D11/D3D12 各自的 `Hosting.Win32Overlay` / `VioletE2E` 硬件叠加层测试和 `Renderer.VulkanSources`；相关源码仍编译。无需 D3D 设备的 `Hosting.Win32Overlay.TargetState` / `ResourcesAndRegions`、WARP 及着色器兼容性测试仍必须通过。云端结果不能写成全部 GPU 或人工视觉验收。完整本机配置可用 `-IncludeHardwareTests` 运行，具体覆盖见[验证记录](Validation.md)。

随后重建静态 SDK、压缩并解压，在仅查找解压安装包的独立消费者中验证帧生成、执行器和 DX11 字节码入口。两款产品源码 ZIP 逐文件核对清单与 MIT 许可，解压到源码树外，分别编译并运行 Debug/Release 的 Sample 与 Recipes。它们关闭图形接入构建，用于证明纯 UI 的独立消费，不声称验证全部源码包 renderer 的实际设备调用。

另行从同一提交构建 `/MT` 演示，打包前检查普通/延迟导入表，拒绝动态 VC 运行库、运行时 shader 编译器及非允许系统 DLL。只收录明确的十个 EXE、一个叠加层 DLL、启动脚本与资源，不复制测试、PDB 或开发机 DLL。校验 ZIP 全文件摘要后实际解压，在无关工作目录、仅含系统目录的 PATH 中运行 DX11/DX12、Canvas 和 SlateUI 共四个 WARP 冒烟测试，确认有限帧、窗口缩放及几何输出；传入 `-IncludeHardwareTests` 时另外运行解压后的叠加层直启与 DLL 注入/停止冒烟。DX9/Vulkan 编译及包内完整性不等于云端真实设备运行通过。

本地运行相同流程，输出目录必须在源码树外且不存在：

```powershell
./tools/ci/BuildRelease.ps1 -WorkDirectory C:/temp/meldraui-ci
# 如有完整图形环境，追加 -IncludeHardwareTests。
```

测试失败不会发布，日志尽量保留。是否真正云端通过，以对应提交的 Actions 状态为准；配置文件本身不代表已经成功构建或已经创建 Release。
