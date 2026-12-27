# 图形提交接入

**中文** | [English](README.en.md)

提交器消费 `RenderFrame`，借用宿主设备与命令对象。窗口、交换链、目标、提交、GPU 等待和 Present 归宿主。Runtime 和产品不依赖这些可选模块。同一提交器须串行使用，重置或销毁前完成相关 GPU 工作。

## CPU 帧转换与容量复用

DX9 / DX11 / DX12 / Vulkan 共用私有 NativeFrame 转换。每个提交器保留绘制列表和顶点、索引、命令缓冲的历史峰值容量；相同或较小负载只重写内容，仅提交本帧的活动列表。纹理仍按不可变版本上传，索引范围、顶点偏移与计数上限仍受校验。失败帧不作为有效结果返回，下一次提交可恢复。

显式 ResetResources 会释放缓存列表与纹理；调用前仍须由宿主等待相关 GPU 工作完成。稳定负载下复用原生 CPU 缓冲，不代表整个 RenderFrame、产品绘制或 GPU 提交没有分配。Renderer.NativeFrame 是无 GPU 的转换、容量复用与异常恢复回归。

## DX11 与 DX12 字节码

空 shader 配置选择内置预编译程序；宿主通过 `Dx11Options::shaders` 或 `Dx12Options::shaders` 同时提供顶点和像素程序。`BuiltinShaders()` 返回内置只读程序；构造时复制外部程序，宿主随后可释放输入内存。契约 1 固定以下能力基线：

| 提交器 | 最低设备能力 | 接受的程序 |
|---|---|---|
| DX11 | feature level 10_0 | FXC DXBC，vs_4_0 / ps_4_0 |
| DX12 | feature level 11_0 | FXC DXBC，vs_5_0 / ps_5_0 |

不混用不同后端的字节码，不接受 DXIL、更高 profile、可选 shader 能力或剥离反射的程序。重新编译时保留 ISGN、OSGN 和 RDEF；可改变实现和优化，但保持随附 HLSL 的输入输出签名、b0 列主序 float4x4（64 字节）、t0 Texture2D float4 和 s0 sampler。新增资源、语义索引或矩阵布局需另行扩展契约，不能只修改版本数字。

运行时不调用 D3DCompile 或 D3DReflect，也不在失败时自动编译。私有有界读取器检查容器、阶段/profile、签名、反射资源和布局；能力或接口不匹配抛出 `std::invalid_argument`。这是兼容检查，不是完整指令验证器或不可信程序安全边界。设备创建继续验证程序；失败抛出带阶段和 HRESULT 的异常，回收部分初始化资源。`Recreate()` 失败后禁止渲染，可在解决问题后重试；替换设备需要创建新提交器。

DX12 队列必须为 direct，SRV heap 属于同一设备且 shader-visible。宿主描述符回调负责分配和释放，生命周期覆盖提交器；宿主负责目标、barrier、heap 绑定、提交和 fence。

## Vulkan 函数、资源与程序

`VulkanOptions::loadFunction` 为空时加载系统 vulkan-1.dll，按给定 instance/device 解析入口。宿主可提供按名称返回地址的回调，对接已有 loader 或 dispatch table。回调仅在构造时使用，缺少必要函数立即失败。每个提交器持有独立函数表，作用域恢复之前的表。宿主须保证入口、模块、设备和借用对象有效直到销毁。

指定 descriptorPool 时借用宿主池，须支持单独释放 descriptor set，提交器不销毁该池；未指定则自建并释放。pipelineCache 始终借用。宿主提供兼容 render pass、活动命令缓冲和同步，提交器不管理平台 viewport 或交换链。

vertexShader 和 fragmentShader 同时为空选择默认 SPIR-V，否则成对提供，构造时复制。shaderContractVersion=1：单一 main 入口，Logical GLSL450，仅基础 Shader/Matrix capability，不接受扩展或额外能力。固定接口使用输入 locations 0/1/2、颜色和 UV 输出、set 0 binding 0 combined image sampler、16 字节顶点 push constants，精确结构以随附适配为准。等价但不在此窄契约内的接口表达也会被拒绝。

apiVersion 必须为宿主实际启用且同时受 instance/device 支持的 Vulkan 1.x 核心版本，不能直接填写 SDK 或物理设备最高版本。预检比较物理设备版本、push constant、顶点属性、采样器和采样数限制；不能从物理设备支持推断逻辑设备已启用。所选 Vulkan 1.0/1.1/1.2/1.3+ 分别接受最高 SPIR-V 1.0/1.3/1.5/1.6；契约 1 不使用额外设备特性。

有界读取器在分配图形资源前检查外部程序的阶段、版本、基础能力和上述接口，失败抛出 `std::invalid_argument`；它不替代 spirv-val、验证层或驱动完整验证。checkResult 在调用线程执行；正常操作的负 VkResult 转为异常，析构抑制异常。初始化失败也释放部分内部资源。SetMinimumImageCount 至少为 2，改变数量前完成相关 GPU 工作。

## 上游适配和生成

third_party/imgui 保留固定版本原始字节。Dx11/src/backend、Dx12/src/backend 和 Vulkan/src/backend 是保留 MIT 声明的衍生适配。

- tools/shaders/AdaptBackends.py 生成 DX11/DX12 适配，替换运行时编译并报告创建失败。
- tools/shaders/AdaptVulkan.py 生成实例函数表，支持未使用平台 viewport 时调整最小图像数。
- 这两个脚本的 --check 检查上游摘要与生成内容；升级上游需重新审查适配和执行回归。
- `python tools/shaders/Generate.py --fxc <明确的 SDK fxc.exe 路径>` 离线生成 DXBC；`--check` 无需编译器，核对 HLSL、生成字节、契约、profile 和最低能力清单。源码变动必须重新生成并审查摘要。

--with-integrations 源码包包含这些模块和脚本。专用 VioletUI 二进制包包含 DX11 和执行接入；DX9、DX12、Vulkan 从源码目标构建。正常消费关闭 BUILD_TESTING 时无需 FXC；维护者兼容性测试在构建阶段用 FXC 生成真实接口夹具。

## 本机兼容验证范围（2026-12-08）

环境为 Windows 10 Pro 19045、MSVC 19.44、SDK 10.0.26100，机器安装 RTX 3060 Ti，驱动版本 32.0.16.1062。DX11 WARP 强制 9_3、10_0、10_1、11_0，确认 9_3 拒绝，其余通过外部优化程序与内置程序恢复。DX12 WARP 验证基线、错误接口和真实 pipeline 失败恢复；Vulkan 在本机设备验证默认/外部程序及受控失败。

测试覆盖跨后端 profile、错误阶段、资源/矩阵布局、损坏容器和失败恢复。复测项为 Renderer.ShaderCompatibility、Renderer.ShaderPaths、Renderer.ShaderArtifacts、Renderer.VulkanSources。

这是同一系统上的能力级别和接口验证，不代表不同 Windows 版本、全部显卡/驱动或特定宿主已验收。内置程序与宿主程序采用明确基线；特殊环境可通过公开接口提供符合契约的程序，或自行实现 RenderFrame 提交器。上线前仍需在消费方目标环境验证。
