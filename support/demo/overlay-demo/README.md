# Win32 透明叠加层演示：直启 EXE 与注入 DLL

**中文** | [English](README.en.md)

这些演示共用 [OverlayScene.cpp](OverlayScene.cpp)：同一个 `MeldraUI.Hosting.Win32Overlay` 静态库分别链接进独立 EXE 与 DLL；D3D12 直启示例链接 API 相同的 `.D3D12` 后端目标。所有版本都绘制真实 VioletUI 菜单，默认启用 `excludeFromCapture=true`，即实体显示器可见、遵循显示亲和性的截图/录屏看不到叠加层。

## 产物

| 目标 | 产物 | 作用 |
|---|---|---|
| `VioletUI.Overlay.Target` | `VioletUI.Overlay.Target.exe` | 普通 GUI 目标窗口，用于对照截图与录制 |
| `VioletUI.Overlay.DirectDemo` | `VioletUI.Overlay.DirectDemo.exe` | 独立 EXE 直接创建透明叠加层（D3D11 默认后端） |
| `VioletUI.Overlay.DirectDemo.D3D12` | `VioletUI.Overlay.DirectDemo.D3D12.exe` | 同一源码与 API 的 D3D12 后端直启示例 |
| `VioletUI.Overlay.InjectedDemo` | `VioletUI.Overlay.Injected.dll` | 注入目标进程后创建透明叠加层；导出 `MeldraOverlayStart` / `MeldraOverlayStop` |
| `VioletUI.Overlay.Injector` | `VioletUI.Overlay.Injector.exe` | x64 注入器；把 DLL 载入目标进程并调用启动/停止导出 |

## 构建

在仓库根目录，使用开启演示的构建目录：

```powershell
cmake -S . -B build\overlay-demo -G "Visual Studio 17 2022" -A x64 -DMELDRA_UI_BUILD_DEMOS=ON -DMELDRA_UI_BUILD_SAMPLES=OFF -DMELDRA_UI_DEMO_VULKAN=OFF
cmake --build build\overlay-demo --config Release --target VioletUI.Overlay.Target VioletUI.Overlay.DirectDemo VioletUI.Overlay.DirectDemo.D3D12 VioletUI.Overlay.InjectedDemo VioletUI.Overlay.Injector
```

产物位于 `build\overlay-demo\bin\Release\`。只支持 x64 目标；注入器与目标应处于同一完整性级别，高权限或受保护进程会拒绝 `OpenProcess`。

## 方式一：EXE 直接创建叠加层

先启动目标，再启动直启叠加层：

```powershell
$bin = "build\overlay-demo\bin\Release"
.\$bin\VioletUI.Overlay.Target.exe
.\$bin\VioletUI.Overlay.DirectDemo.exe
```

默认：置顶、可交互（`clickThrough=false`）、`excludeFromCapture=true`、`draggable=true`，点击 `Close overlay` 或按 Alt+F4 退出，`Alt + 左键拖动` 移动整个叠加层窗口。D3D12 版本为 `VioletUI.Overlay.DirectDemo.D3D12.exe`，参数相同。对比截图效果时传 `--show-in-capture`：

```powershell
.\$bin\VioletUI.Overlay.DirectDemo.exe --show-in-capture
.\$bin\VioletUI.Overlay.DirectDemo.exe --click-through --seconds=30
```

`--seconds=30` 在 30 秒后自动关闭；`--click-through` 不抢焦点且鼠标穿透，只适合纯展示。

当 `VioletUI.Overlay.Target.exe` 正在运行时，直启/DLL 演示会自动绑定该目标窗口：叠加层覆盖目标客户区并跟随目标移动、缩放、最大化、最小化与隐藏。绑定时两个叠加层都使用 `topMost=false`，以目标为 Win32 owner 紧贴目标上方，不会全局置顶；目标被其他窗口遮挡时叠加层一起被遮挡。演示由两个同进程层次组成：底层 `- HUD` 是零接触 Canvas 叠加层，绘制旋转雷达圆、十字线、文字以及逐帧运动的骨骼/关节点；上层是交互式菜单层，只有 VioletUI 菜单矩形接收点击，HUD 与菜单外的透明区域点击直接透传到目标窗口。目标窗口自带 `Target Button A/B`、`Reset clicks` 与点击计数，用于实测透传。

菜单还显示缓存的目标覆盖几何与前台归属；覆盖完整显示器时明确提示显示模式未知，不将几何判断当作独占全屏探测。状态直接读取 `TargetState()`，不会为状态文字重复查询系统。宿主 `detectTargetState` 默认开启，性能敏感的客户可在构造选项中关闭额外探测，详见[接入说明](../../../integration/hosting/Win32Overlay/README.md)。

菜单中的 `exclude-capture` 开关可在运行时切换反截图/反录屏：默认开启，修改后由 `Win32OverlayCaptureGroup` 同时应用到 HUD 与菜单两层；任一层失败会回滚并恢复开关显示，HUD 底部同步显示实际 Capture exclusion 状态。

菜单默认 `INSERT` 显示/隐藏，与组件/Canvas 演示一致；隐藏时 HUD 继续绘制，菜单层窗口隐藏，点击全部透传。目标绑定的菜单使用 `activateOnClick=false`，点击菜单不会抢走目标激活状态，目标标题栏拖拽、最小化与关闭按钮保持正常外观。可见性由业务持有（`menuVisible`），`SceneOptions::toggleVirtualKey` 可改成其他 virtual-key，`VioletUI.Overlay.DirectDemo.exe --toggle-key=0x70` 可覆盖。目标绑定模式不能拖整个 HWND，拖动的是菜单在叠加层内的位置；没有目标窗口时回退成独立浮动窗口，`Alt + 左键拖动` 移动整个窗口。

## 方式二：DLL 进入目标进程后创建叠加层

先启动目标进程，把它的 PID 交给注入器；不传 `--dll` 时使用注入器同目录的 `VioletUI.Overlay.Injected.dll`：

```powershell
$bin = "build\overlay-demo\bin\Release"
$target = Start-Process .\$bin\VioletUI.Overlay.Target.exe -PassThru
.\$bin\VioletUI.Overlay.Injector.exe $target.Id
```

注入器在目标进程中调用 `LoadLibraryW`，按模块名找到 DLL 基址，再经导出表调用 `MeldraOverlayStart`。启动函数只创建后台线程，真正的工作线程在该进程内建立叠加层自己的窗口、消息循环、D3D11 设备与 DirectComposition 交换链，不依赖目标窗口过程配合。

停止并关闭叠加层：

```powershell
.\$bin\VioletUI.Overlay.Injector.exe $target.Id --stop
```

`MeldraOverlayStop` 通过 `PostMessage(WM_CLOSE)` 关闭目标进程内的叠加层窗口。也可以直接在叠加层里点击 `Close overlay`。

## 验证反截图/反录屏效果

1. 启动 `VioletUI.Overlay.Target.exe` 并保持在前台。
2. 运行 `VioletUI.Overlay.DirectDemo.exe` 或把 DLL 注入目标 PID；叠加层在实体屏幕上可见。
3. 用 Windows 截图工具、PowerShell `Graphics.CopyFromScreen` 或遵循 `WDA_EXCLUDEFROMCAPTURE` 的录屏工具捕获屏幕：目标窗口的深蓝底、绿色标题带与橙色方块必须完整可见，叠加层不出现。
4. 关闭叠加层，运行 `VioletUI.Overlay.DirectDemo.exe --show-in-capture` 再捕获：VioletUI 菜单应出现，证明两种捕获差异来自窗口显示亲和性，而不是捕获失败。

已验证输出：`WDA_EXCLUDEFROMCAPTURE` 显示亲和性为 `0x11`；`CopyFromScreen` 截图中，默认直启和 DLL 注入都不显示叠加层，目标正常显示；`--show-in-capture` 显示菜单。直接捕获的桌面 PNG 保存在本地验证目录，不入库。

## 反截图/反录屏边界

- 使用 `SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE)`，要求 Windows 10 2004+，不吞掉目标像素，不用会把区域涂黑的 `WDA_MONITOR`。
- 对遵守 Windows 显示亲和性的截图/录屏有效；硬件采集卡、摄像机拍屏、忽略该接口的软件或内核/远程采集不在控制范围内。
- 只隐藏叠加层窗口；目标程序本身仍可被截图、录制或调试。隐藏的不是进程或 DLL：目标模块列表仍能看到 `VioletUI.Overlay.Injected.dll`，因此这不是反检测或反调试方案。
- `SetCaptureExclusion(true)` 失败会返回 `false`；`excludeFromCapture=true` 构造失败会抛异常，不静默降级。
