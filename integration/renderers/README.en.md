# Graphics submission adapters

[中文](README.md) | **English**

Adapters consume RenderFrame and borrow host devices and command objects. The host owns windows, swapchains, targets, submission, GPU waits and Present. Runtime and products do not depend on these optional modules. Serialize each adapter and finish related GPU work before reset or destruction.

## CPU frame conversion and capacity reuse

DX9 / DX11 / DX12 / Vulkan share the private NativeFrame conversion. Each submitter retains draw lists and the peak capacity of vertex, index and command buffers. Equal or smaller workloads rewrite contents and submit only the current active lists. Textures still upload by immutable revision; index ranges, vertex offsets and count limits remain validated. Failed frames are not returned as valid results, and a later submission can recover.

Explicit ResetResources releases cached lists and textures; the host must still complete related GPU work first. Native CPU buffer reuse under stable load does not imply allocation-free RenderFrame creation, product drawing or GPU submission. Renderer.NativeFrame covers conversion, capacity reuse and failure recovery without a GPU.

## DX11 and DX12 bytecode

Empty options select embedded precompiled programs. Hosts supply both stages through Dx11Options::shaders or Dx12Options::shaders. BuiltinShaders() exposes immutable programs; constructors copy external bytes so hosts may release input storage. Contract 1 fixes these baselines:

| Adapter | Minimum device capability | Accepted programs |
|---|---|---|
| DX11 | feature level 10_0 | FXC DXBC, vs_4_0 / ps_4_0 |
| DX12 | feature level 11_0 | FXC DXBC, vs_5_0 / ps_5_0 |

Do not mix bytecode between adapters. DXIL, higher profiles, optional shader features and stripped reflection are rejected. Keep ISGN, OSGN and RDEF when recompiling. Implementations and optimization may differ, but preserve the included HLSL signatures, b0 column-major float4x4 (64 bytes), t0 Texture2D float4 and s0 sampler. New bindings, semantic indices or matrix layouts require a reviewed contract extension, not simply changing its version number.

There is no runtime D3DCompile, D3DReflect or automatic compilation fallback. A private bounded reader checks containers, stage/profile, signatures, reflected resources and layouts. Incompatible capabilities or interfaces throw std::invalid_argument. This checks compatibility; it is neither a complete instruction validator nor a security boundary for untrusted programs. Device creation still validates programs. Failures throw with stage and HRESULT and clean partial state. A failed Recreate() blocks rendering until a successful retry; replacing a device requires a new adapter.

DX12 requires a direct queue and a shader-visible SRV heap from the same device. Host descriptor callbacks own allocation/release and remain valid through destruction. Targets, barriers, heap binding, submission and fences belong to the host.

## Vulkan functions, resources and programs

An empty VulkanOptions::loadFunction loads system vulkan-1.dll for the supplied instance/device. Hosts can resolve names through their loader or dispatch table. The callback is used only during construction; missing entries fail immediately. Each adapter owns its table and scopes restore the previous table. Addresses, modules, devices and borrowed objects remain valid through destruction.

A supplied descriptorPool is borrowed, must support freeing individual sets and is never destroyed by the adapter; otherwise the adapter creates/releases its own pool. pipelineCache is always borrowed. The host supplies a compatible render pass, active command buffer and synchronization. The adapter owns no platform viewports or swapchains.

Empty vertexShader and fragmentShader select defaults; otherwise provide both. Constructors copy SPIR-V. shaderContractVersion=1 requires one main entry point, Logical GLSL450 and only basic Shader/Matrix capabilities, with no extensions or extra capabilities. Interfaces fix input locations 0/1/2, color/UV output, set 0 binding 0 combined image sampler and 16-byte vertex push constants. The included adaptation defines the precise structure. Equivalent interface encodings outside this narrow contract are also rejected.

apiVersion must be the core Vulkan 1.x baseline actually enabled by the host and supported by both instance and device, not the SDK or maximum physical-device version. Preflight checks physical-device version, push constants, vertex attributes, samplers and sample counts. Physical support cannot prove logical-device enablement. Selected Vulkan 1.0/1.1/1.2/1.3+ permits at most SPIR-V 1.0/1.3/1.5/1.6 respectively; contract 1 uses no optional device features.

A bounded reader checks external program stage, version, basic capabilities and interface before GPU allocation; failures throw std::invalid_argument. It does not replace spirv-val, validation layers or complete driver validation. checkResult runs on the calling thread; negative VkResult throws in normal operations and cleanup suppresses exceptions. Failed initialization releases partial resources. SetMinimumImageCount requires at least 2; finish related GPU work before changes.

## Upstream adaptations and regeneration

third_party/imgui retains pinned original bytes. Dx11/src/backend, Dx12/src/backend and Vulkan/src/backend are derived adaptations retaining MIT notices.

- tools/shaders/AdaptBackends.py generates DX11/DX12 adaptations, removing runtime compilation and reporting creation failures.
- tools/shaders/AdaptVulkan.py generates instance dispatch tables and allows minimum image count changes without platform viewports.
- Their --check verifies upstream hashes and generated content. Review and retest adaptations when upgrading upstream.
- `python tools/shaders/Generate.py --fxc <explicit SDK fxc.exe path>` generates DXBC offline. `--check` needs no compiler and verifies HLSL, generated bytes, contract, profiles and minimum feature levels. Source changes require regeneration and digest review.

Source exports with --with-integrations include these modules and scripts. The VioletUI binary package includes DX11 and execution integration; build DX9, DX12 and Vulkan from source targets. Normal consumers with BUILD_TESTING disabled do not need FXC. Maintainer compatibility tests compile genuine interface fixtures with FXC during the build.

## Local compatibility scope (2026-12-08)

Environment: Windows 10 Pro 19045, MSVC 19.44, SDK 10.0.26100; installed RTX 3060 Ti with driver 32.0.16.1062. DX11 WARP forces 9_3, 10_0, 10_1 and 11_0: 9_3 is rejected, others accept externally optimized programs and recover using defaults. DX12 WARP tests baseline, interface rejection and recovery from actual pipeline failure. Vulkan tests default/external programs and controlled failures on a local device.

Coverage includes cross-adapter profiles, wrong stages, bindings/matrix layouts, malformed containers and recovery. Rerun Renderer.ShaderCompatibility, Renderer.ShaderPaths, Renderer.ShaderArtifacts and Renderer.VulkanSources.

These are capability/interface tests on one system, not acceptance across Windows versions, every GPU/driver or a particular host application. Embedded and host programs use explicit baselines. Special environments may supply conforming programs through public options or implement a RenderFrame adapter. Validate actual consumer target environments before release.
