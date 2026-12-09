# Host interface refactor and migration

[中文](Host-Integration-Migration.md) | **English**

This describes implemented interfaces as of December 8, 2026. It explains migrating from demo-host integration to library interfaces and may accompany product sources and usage skills. Actual package targets and public headers determine availability; equal product versions do not establish binary compatibility between development snapshots from different dates.

## What changed

Products own components, themes and UI state mechanisms; Runtime owns UI sessions, input and render frames. Hosts supply scheduling, platform services and graphics environments through interfaces. Demos create windows and devices as consumer examples. The library names no particular consumer application or other infrastructure library.

| Previous integration habit | Current interface | Owner |
|---|---|---|
| Treat demo Host as the library entry point | Link the product target and explicitly create Runtime/Context | Application owns business state and frame loop |
| Call native ImGui frame/resource APIs | Use FrameScope, RenderFrame and FontHandle/ImageHandle | Engine implementation stays in engines/ImGui |
| Depend on demo threads or destroy Runtime from arbitrary threads | Optional Executor + UiSession, or direct Runtime access on one UI thread | Caller chooses and maintains the execution thread |
| End platform callbacks only with Runtime | BindPlatformServices returns a separate PlatformBinding | Binding can be revoked; host still owns platform resources |
| Require runtime shader compilation | Default offline programs; public options accept compatible host programs | Library checks interfaces; host validates actual devices |
| Implicit graphics function/resource sources | Vulkan function/pool/program and DX device/program options | Host owns windows, swapchains, synchronization and Present |

## Directories, targets and packages

| Directory | Target or interface | Purpose |
|---|---|---|
| products/<Product> | VioletUI::VioletUI / SlateUI::SlateUI | Independent components and themes |
| shared/Layout, UiCore, UiRuntime | MeldraUI.Layout / MeldraUI.UiCore / MeldraUI.UiRuntime | Nonvisual layout, input, resources, Runtime |
| engines/ImGui | Private engine implementation | Ordinary applications include no native engine headers |
| integration/execution | MeldraUI.Execution | Executor, HostQueue, UiSession |
| integration/execution | MeldraUI.Execution.SerialWorker | Separately linked library worker |
| integration/platforms/Win32 | MeldraUI.Platform.Win32 | Optional window messages and platform services |
| integration/renderers | MeldraUI.Renderer.Dx9 / MeldraUI.Renderer.Dx11 / MeldraUI.Renderer.Dx12 / MeldraUI.Renderer.Vulkan | Optional RenderFrame adapters |
| support/demo | Demo host | Windows, devices, swapchains and complete demo loops |

Default product source packages contain pure UI. `--with-integrations` selects integration sources; `--with-demos` selects demos too. Product manifests determine the actual modules: do not assume every package includes execution or every renderer.

The current static SDK is Windows x64 / MSVC VioletUI, imported with `find_package(VioletUI CONFIG REQUIRED)`. It includes the product, DX11, Execution and optional SerialWorker, without Win32, DX9, DX12 or Vulkan adapter targets. Build other adapters from source. Match the package compiler, architecture and /MDd or /MD configuration; static libraries do not imply a static MSVC runtime. The product target does not force the worker dependency. Compilable skill assets target source packages and are not installation examples for the static SDK.

## Threads and shutdown

Runtime still requires serial access on its owning UI thread. Direct use in the host frame loop remains supported. For asynchronous submission, link Execution and create UiSession on the executor thread. Implement Executor for an existing host thread, or create and continuously Pump/Drain HostQueue there. Link and create SerialWorker only when a library worker is desired. Runtime does not automatically create a worker.

A custom Executor's TryPost must never run inline. Accepted tasks run exactly once, serially and in posting order; rejection or throwing means not accepted. Implement IsCurrentThread and noexcept ReportFailure. Call DrainCleanups() at idle boundaries after accepted work finishes and with no active transaction/frame; call DrainCleanups(true) before thread exit to release every dependent session. Cleanup and error callbacks must not reenter draining.

Submit/Close futures represent completed transactions or release. Do not wait for queued work from the executor thread. Closing rejects new transactions; Close on a closed session succeeds. Retain a session to retry rejected close. If abandoned, its executor retains cleanup records and releases Runtime at a subsequent idle drain, so the executor must remain alive and running.

HostQueue::Close rejects new tasks; subsequent Pump/Drain runs accepted work and closes sessions at idle. Drain and destroy queues on their owning thread. Destroying a queue with pending tasks or cleanup records on another thread terminates the process. SerialWorker::Shutdown drains and joins off-worker; calls on-worker cannot wait for that same worker to exit. Library execution does not make host graphics devices safe for arbitrary threads.

## Platform services and resources

Use Runtime::BindPlatformServices for clipboard, cursor, IME and related services, retaining the returned PlatformBinding. Reset/destruction revokes callbacks from any thread, including within a frame, and waits for active callbacks. An older binding cannot clear its replacement. Access to the binding object itself remains serialized. This guarantee covers callback revocation; platform and graphics objects retain their own thread obligations.

On the host UI thread, finish the active frame, revoke platform bindings, end Context/mechanism objects referencing Runtime, then finish Runtime or UiSession shutdown. The host waits for related GPU work before destroying renderers. Devices, windows, callback captures and other borrowed resources remain valid through their use. AddFont copies font data outside frames; an empty FontHandle selects that Runtime's default font.

## Renderers and bytecode

Dx11Options::shaders and Dx12Options::shaders accept host vertex/pixel bytecode pairs and copy bytes during construction. Empty options select embedded offline programs. There is no runtime D3DCompile, D3DReflect or automatic compilation fallback.

| Adapter | Default and external contract 1 programs | Minimum device capability |
|---|---|---|
| DX11 | FXC DXBC, vs_4_0 / ps_4_0 | feature level 10_0 |
| DX12 | FXC DXBC, vs_5_0 / ps_5_0 | feature level 11_0 |

Never mix programs between these adapters. External programs retain ISGN/OSGN/RDEF and the accompanying public HLSL signatures, b0 column-major 64-byte matrix, t0 texture and s0 sampler. DXIL, higher profiles and additional interfaces are outside the current contract. Insufficient device capabilities or incompatible programs report failure; changing operating systems does not establish compatibility. Embedded programs have explicit capability baselines, which do not replace target-system, driver and host acceptance.

VulkanOptions::loadFunction accepts host resolution; empty options use the system loader. Addresses and devices remain valid for the adapter's lifetime. descriptorPool borrows a host pool supporting individual set release, or the adapter creates and releases its own; pipelineCache is always borrowed. Vertex/fragment SPIR-V are supplied together, copied and checked against contract 1. apiVersion must reflect the instance/device version actually enabled by the host. Public Vulkan.h, the corresponding source adaptation and packaged renderer guide define the full interface and limits.

Public RenderFrame also allows hosts to implement their own adapters. Bounded program checks assess interface compatibility, not complete bytecode validity or security for untrusted programs. Preserve creation diagnostics. Stop rendering after failed Recreate and resume only after successful retry; replace the adapter when changing devices.

## Migration acceptance

Check available public targets, Runtime thread ownership, input/display metrics, normal frame output, rejected-close retry or drain, platform revocation and GPU resource release. Custom executors especially need shutdown/thread-exit tests. External shaders need interface-rejection, device-failure and recovery tests. Passing component/headless recipes does not validate a host graphics loop.

Local Windows Debug/Release regressions and graphics compatibility tests exist. The repository validation guide maintains exact counts and reproduction commands. This page claims no acceptance across all systems/drivers, Linux/macOS or arbitrary consumers. Revalidate target environments after upgrades and refresh usage skills together with the source snapshot.
