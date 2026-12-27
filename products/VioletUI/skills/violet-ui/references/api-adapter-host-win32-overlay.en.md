# VioletUI 0.16.0 · Zero-touch DirectComposition overlay

[中文](api-adapter-host-win32-overlay.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Explicitly linked standalone overlay host owning its HWND and composition swap chain; the default target uses D3D11 and the optional .D3D12 target uses D3D12. Delivered with integration source packages only.
- TargetState is a non-invasive construction/Draw snapshot shared by providers and tracking; detectTargetState defaults true, while false keeps baseline tracking/visibility and any foreground query required by foregroundOnly. CoversMonitor describes client coverage, not exclusive fullscreen; unknown observations remain unknown.

## meldra/hosting/Win32Overlay.h

```cpp
#pragma once
#include <cstdint>
#include <functional>
#include <meldra/runtime/Runtime.h>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>
namespace meldra::hosting
{
struct Win32OverlayRect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool operator==(const Win32OverlayRect &) const = default;
};
struct Win32OverlaySurfaceState
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool visible = true;
};
enum class Win32OverlayTargetBinding
{
    None,
    ClientArea,
    WindowFrame,
};
// Client-area geometry relative to the selected monitor, never a DXGI presentation-mode claim.
enum class Win32OverlayTargetGeometry
{
    Unknown,
    PartialMonitor,
    CoversMonitor,
};
struct Win32OverlayTargetState
{
    bool valid = false;
    // WS_VISIBLE only: does not prove that other windows do not cover the target.
    bool visible = false;
    bool minimized = false;
    // Unavailable queries remain unknown. Foreground includes target-owned windows and this overlay.
    std::optional<bool> cloaked;
    std::optional<bool> foreground;
    // Physical screen pixels for the selected targetBinding; absent when geometry is unavailable.
    std::optional<Win32OverlayRect> bounds;
    std::optional<Win32OverlayRect> monitorBounds;
    Win32OverlayTargetGeometry geometry = Win32OverlayTargetGeometry::Unknown;
};
// Owns one independent top-level DirectComposition overlay and its selected D3D11/D3D12 presentation surface.
// The owning thread pumps and draws the overlay; RequestClose may be called from another thread.
struct Win32OverlayOptions
{
    std::wstring title = L"MeldraUI Overlay";
    int x = 0;
    int y = 0;
    // Physical client pixels. Zero for both selects the primary monitor work area and ignores x/y.
    int width = 0;
    int height = 0;
    // true keeps a global topmost band (standalone overlays). For a target-owned overlay set false:
    // it is created owned by targetWindow, stays directly above that target, and is covered with it.
    bool topMost = true;
    // WS_EX_LAYERED | WS_EX_TRANSPARENT passthrough. False allows the overlay to take focus and input.
    bool clickThrough = true;
    // Windows 10 2004+ display affinity: keep physical pixels visible while omitting the window
    // from capture APIs that honor WDA_EXCLUDEFROMCAPTURE. Unsupported systems reject construction.
    bool excludeFromCapture = false;
    // Native HWND value of an optional target. Zero keeps an independent floating overlay.
    // The built-in policy follows the target client area/frame, visibility and minimization/cloak.
    std::uintptr_t targetWindow = 0;
    Win32OverlayTargetBinding targetBinding = Win32OverlayTargetBinding::ClientArea;
    bool hideWithTarget = true;
    // Floating overlay only: Alt+left-drag moves the native window. Target-bound overlays stay attached.
    bool draggable = false;
    // Interactive overlays may activate by default (needed for keyboard/text input). Set false for a
    // mouse-driven HUD/menu attached to a target so the target stays active and keeps normal captions.
    bool activateOnClick = true;
    // Target binding only. Hide unless the target family or this overlay is foreground; unknown hides.
    // Independent of hideWithTarget. An explicit state-provider result still takes precedence.
    bool foregroundOnly = false;
    // Collect optional foreground/monitor details. False keeps baseline following and visibility;
    // foregroundOnly still requests the foreground observation required by that policy.
    bool detectTargetState = true;
};
struct Win32OverlayFrame
{
    display::DisplayMetrics display;
    double deltaSeconds = 1.0 / 60.0;
    std::uint64_t index = 0;
    Runtime &runtime;
};
using Win32OverlayStateProvider = std::function<std::optional<Win32OverlaySurfaceState>()>;
class Win32Overlay
{
  public:
    // Runtime must outlive the overlay. Creates the window, selected graphics device and composition swap
    // chain.
    explicit Win32Overlay(Runtime &runtime, Win32OverlayOptions options = {});
    ~Win32Overlay();
    Win32Overlay(const Win32Overlay &) = delete;
    Win32Overlay &operator=(const Win32Overlay &) = delete;
    // Dispatches only this overlay's pending messages. False once closing or after its window is destroyed.
    bool Pump();
    // Pumps, draws through the borrowed Runtime and presents one synced frame. Null draw still presents.
    // Returns false once closing. Hidden/minimized surfaces advance empty Runtime frames to cancel input,
    // skip draw/present and wait up to 10 ms for messages when the caller has not already paced them.
    // index counts presented frames only. Restore requires fresh input; hidden clicks/text are discarded.
    bool Draw(const std::function<void(const Win32OverlayFrame &)> &draw);
    void RequestClose() noexcept;
    // Native HWND value, or zero after destruction. Kept as an integer so this header adds no Windows macros.
    std::uintptr_t NativeWindowHandle() const noexcept;
    // Toggle WDA_EXCLUDEFROMCAPTURE / WDA_NONE on the UI thread. False if unavailable or the call is
    // rejected.
    bool SetCaptureExclusion(bool exclude) noexcept;
    // Read the actual display affinity on the UI thread: true for WDA_EXCLUDEFROMCAPTURE, false for
    // WDA_NONE, nullopt when the window is gone, unsupported or carries another affinity.
    std::optional<bool> CaptureExclusion() const noexcept;
    // UI-thread value snapshot, sampled during construction and once before each Draw policy callback,
    // including hidden Draw calls. No OS queries here. No target binding returns nullopt. Pump alone does
    // not refresh it; after close it is the last sample. With detectTargetState=false, monitorBounds is
    // absent and geometry is Unknown; foreground is absent unless foregroundOnly requests it.
    // Window queries are not an atomic OS transaction.
    std::optional<Win32OverlayTargetState> TargetState() const noexcept;
    // External UI-thread provider. A returned state overrides the built-in target/floating policy for that
    // frame; nullopt falls back to the built-in policy. Pass {} to restore the default policy only.
    void SetStateProvider(Win32OverlayStateProvider provider);
    // Begin native move for an interactive floating overlay; false when click-through or unavailable.
    bool BeginWindowDrag() noexcept;
    // Interactive overlay only: physical client-pixel rectangles that receive input and remain visible.
    // Empty (or only nonpositive rectangles) restores full interaction; click-through overlays ignore this
    // list. Coordinates must fit the signed 27-bit Win32 region range. Invalid input/OS failure throws; the
    // previous region is retained and the same request can be retried.
    void SetInteractiveRegions(std::span<const Win32OverlayRect> regions);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// Thin caller-owned coordinator for one privacy setting across multiple overlay layers.
// It keeps no global state and applies the setting with best-effort rollback on partial failure.
class Win32OverlayCaptureGroup
{
  public:
    Win32OverlayCaptureGroup() = default;
    explicit Win32OverlayCaptureGroup(std::span<Win32Overlay *const> overlays) noexcept;
    bool Apply(bool exclude) noexcept;
    // true: all layers excluded; false: all layers visible to capture; nullopt: empty, mixed or unknown.
    std::optional<bool> Effective() const noexcept;

  private:
    std::vector<Win32Overlay *> overlays_;
};
} // namespace meldra::hosting
```
