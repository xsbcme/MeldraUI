# Win32 transparent overlay demos: direct EXE and injected DLL

[中文](README.md) | **English**

These demos share [OverlayScene.cpp](OverlayScene.cpp): the same `MeldraUI.Hosting.Win32Overlay` static library is linked into a standalone EXE and into a DLL, while the D3D12 direct example links the API-identical `.D3D12` backend target. All versions draw the real VioletUI menu and default to `excludeFromCapture=true`: physical displays show the overlay while screenshots and recording that honor display affinity omit it.

## Artifacts

| Target | Artifact | Purpose |
|---|---|---|
| `VioletUI.Overlay.Target` | `VioletUI.Overlay.Target.exe` | Ordinary GUI target window for capture/recording comparison |
| `VioletUI.Overlay.DirectDemo` | `VioletUI.Overlay.DirectDemo.exe` | Standalone EXE creates the transparent overlay directly (D3D11 default backend) |
| `VioletUI.Overlay.DirectDemo.D3D12` | `VioletUI.Overlay.DirectDemo.D3D12.exe` | Same source/API with the D3D12 backend |
| `VioletUI.Overlay.InjectedDemo` | `VioletUI.Overlay.Injected.dll` | Injected into a target process; creates the overlay inside it and exports `MeldraOverlayStart` / `MeldraOverlayStop` |
| `VioletUI.Overlay.Injector` | `VioletUI.Overlay.Injector.exe` | x64 injector: loads the DLL into a target PID and invokes the start/stop exports |

## Build

From the repository root, configure a demo-enabled build directory:

```powershell
cmake -S . -B build\overlay-demo -G "Visual Studio 17 2022" -A x64 -DMELDRA_UI_BUILD_DEMOS=ON -DMELDRA_UI_BUILD_SAMPLES=OFF -DMELDRA_UI_DEMO_VULKAN=OFF
cmake --build build\overlay-demo --config Release --target VioletUI.Overlay.Target VioletUI.Overlay.DirectDemo VioletUI.Overlay.DirectDemo.D3D12 VioletUI.Overlay.InjectedDemo VioletUI.Overlay.Injector
```

Artifacts land in `build\overlay-demo\bin\Release\`. Only x64 targets are supported. The injector and target should share an integrity level; elevated or protected processes reject `OpenProcess`.

## Mode one: EXE creates the overlay directly

Start the target first, then the standalone overlay:

```powershell
$bin = "build\overlay-demo\bin\Release"
.\$bin\VioletUI.Overlay.Target.exe
.\$bin\VioletUI.Overlay.DirectDemo.exe
```

Defaults: topmost, interactive (`clickThrough=false`), `excludeFromCapture=true`, `draggable=true`. Click `Close overlay` or press Alt+F4; `Alt + left-drag` moves the whole overlay window. The D3D12 variant is `VioletUI.Overlay.DirectDemo.D3D12.exe` with the same arguments. To compare capture visibility, pass `--show-in-capture`:

```powershell
.\$bin\VioletUI.Overlay.DirectDemo.exe --show-in-capture
.\$bin\VioletUI.Overlay.DirectDemo.exe --click-through --seconds=30
```

`--seconds=30` closes after 30 seconds; `--click-through` does not activate and passes pointer input through, suitable only for display-only overlays.

When `VioletUI.Overlay.Target.exe` is running, the direct and injected demos bind to it automatically: the overlay covers the target client area and follows target movement, resizing, maximizing, minimizing and hiding. Both bound overlays use `topMost=false`, are owned by the target and sit directly above it rather than in the global topmost band; when other windows cover the target they cover the overlays too. The demo uses two same-process layers: a zero-touch `- HUD` Canvas overlay draws a rotating radar circle, cross lines, text and a moving skeleton with joints every frame; the interactive menu layer above it lets only the VioletUI menu rectangle capture clicks, so HUD and other transparent-area clicks reach the target. The target provides `Target Button A/B`, `Reset clicks` and a click counter to test this routing.

The menu also displays cached target coverage geometry and foreground membership. Full-monitor coverage explicitly reports an unknown presentation mode instead of treating geometry as exclusive-fullscreen detection. The labels read `TargetState()` without repeating system queries. Host option `detectTargetState` defaults to enabled; performance-sensitive clients can disable additional detection before construction; see the [integration guide](../../../integration/hosting/Win32Overlay/README.en.md).

The menu's `exclude-capture` switch changes screenshot/recording exclusion at runtime: it defaults to on, and `Win32OverlayCaptureGroup` applies each change to both HUD and menu; if either layer fails, applied layers roll back and the switch reflects the previous state. The HUD footer shows the effective capture-exclusion status.

`INSERT` shows/hides the menu by default, matching the component/Canvas demos; when hidden the HUD keeps drawing, the menu-layer window is hidden and every click passes through. The target-bound menu uses `activateOnClick=false`, so clicking it never steals the target's active state and the target title-bar drag, minimize and close buttons keep their normal appearance. Visibility is business-owned (`menuVisible`); `SceneOptions::toggleVirtualKey` can choose another virtual-key, and `VioletUI.Overlay.DirectDemo.exe --toggle-key=0x70` overrides it. HWND dragging is disabled in bound mode: dragging moves the menu inside the overlay. Without a target window the demo falls back to a floating window where `Alt + left-drag` moves the whole window.

## Mode two: DLL creates the overlay after entering the target process

Start the target process and give its PID to the injector. Without `--dll`, the injector uses `VioletUI.Overlay.Injected.dll` beside itself:

```powershell
$bin = "build\overlay-demo\bin\Release"
$target = Start-Process .\$bin\VioletUI.Overlay.Target.exe -PassThru
.\$bin\VioletUI.Overlay.Injector.exe $target.Id
```

The injector calls `LoadLibraryW` in the target, finds the DLL base by module name, and calls the `MeldraOverlayStart` export. The start export only spawns a worker thread; that worker creates the overlay window, message loop, D3D11 device and DirectComposition swap chain inside the target process without requiring cooperation from the target window procedure.

To stop and close the overlay:

```powershell
.\$bin\VioletUI.Overlay.Injector.exe $target.Id --stop
```

`MeldraOverlayStop` posts `WM_CLOSE` to the overlay window inside the target process. Clicking `Close overlay` also works.

## Verify anti-screenshot / anti-recording behavior

1. Start `VioletUI.Overlay.Target.exe` and keep it in the foreground.
2. Run `VioletUI.Overlay.DirectDemo.exe` or inject the DLL into the target PID; the overlay is visible on the physical display.
3. Capture with Snipping Tool, PowerShell `Graphics.CopyFromScreen` or a recorder honoring `WDA_EXCLUDEFROMCAPTURE`. The target's navy background, green header band and orange block must remain fully visible with no overlay.
4. Close the overlay, run `VioletUI.Overlay.DirectDemo.exe --show-in-capture`, and capture again. The VioletUI menu should appear, showing that the difference comes from display affinity rather than capture failure.

Verified output: the `WDA_EXCLUDEFROMCAPTURE` affinity read back as `0x11`; in `CopyFromScreen` captures, both the default direct demo and injected DLL omit the overlay while the target stays intact; `--show-in-capture` shows the menu. The captured desktop PNGs live in the local verification directory and are not committed.

## Anti-capture boundaries

- Uses `SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE)`, requiring Windows 10 2004 or later. It preserves target pixels instead of using the blacking `WDA_MONITOR`.
- Works for screenshot/recording paths honoring Windows display affinity. Hardware capture cards, cameras filming the screen, and software or kernel/remote capture ignoring this interface are outside its control.
- It hides only the overlay window; the target program itself remains capturable, recordable and debuggable. It hides no process or DLL: the target module list still shows `VioletUI.Overlay.Injected.dll`, so this is not anti-detection or anti-debug.
- `SetCaptureExclusion(true)` returns `false` on failure; construction with `excludeFromCapture=true` throws instead of silently degrading.
