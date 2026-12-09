# 验证范围与复现

**中文** | [English](Validation.en.md)

本页说明工作区 0.4.2 的验证基线与复现方法。测试结果与源码版本、构建选项和运行环境相关；后续版本以对应提交的 Actions 结果为准。

## 已验证范围

2026-12-09，Windows x64 / Visual Studio 2022：

| 范围 | 结果 |
|---|---|
| Debug / Release 库与工具回归 | 各 42/42 |
| 另行运行的图形环境测试 | 各 7/7，合计各 49/49 |
| 安装 SDK 的独立消费者 | Debug / Release 各 2/2 |
| 两产品接入源码 ZIP | 解压后独立构建、运行两个配置的 Sample 与 Recipes |
| 演示包工具 | 11/11，包含中文路径及 CP1252 输出回归 |
| 解压后的 WARP 演示 | VioletUI DX11 / DX12 各 384 帧；Canvas / SlateUI 各 48 帧 |

Windows 自动构建同样通过 42 项回归、SDK 消费者、源码包消费者及四个解压后 WARP 演示。六个演示 EXE 均检查普通与延迟 DLL 导入，演示字体、许可证及文件摘要随包校验。DX9 / Vulkan 的设备运行来自本地环境，不属于云端 WARP 结果。

## 复现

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

用 `ctest --test-dir build/vs2022 -C Debug -N` 查看当前配置的测试条目。CTest 条目、可执行文件用例与断言数量分别统计。缺少图形环境时使用[自动构建流程](GitHub-Actions.md)的默认选择；完整设备矩阵需额外提供支持的驱动。

包验证使用库外的新目录，逐文件核对清单，构建时只使用解压的源码或已安装 SDK。运行演示的命令与资源要求见[快速开始](Getting-Started.md)，包生成流程见[发布指南](Publishing.md)。

## 覆盖边界

- 自动化覆盖布局、分页、弹层、输入、生命周期、执行器、平台撤销、着色器契约和交付完整性。
- DX11 / DX12 WARP 验证软件设备路径；它不能证明所有硬件、驱动或系统版本兼容。
- 尚未完成全部控件、四后端与真实混合 DPI 多屏组合的人工视觉验收。
- Linux / macOS 平台宿主、第二套 UI 引擎与任意外部 ImGui 二进制的符号共存未验收。
- 消费方负责 GPU 同步、设备恢复和实际宿主关闭顺序；通用演示不能代替应用联测。
