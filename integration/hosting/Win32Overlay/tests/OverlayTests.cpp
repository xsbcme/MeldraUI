#include <Windows.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <meldra/hosting/Win32Overlay.h>
#include <stdexcept>
#include <type_traits>
namespace
{
constexpr DWORD CaptureExclusionAffinity =
#ifdef WDA_EXCLUDEFROMCAPTURE
    WDA_EXCLUDEFROMCAPTURE;
#else
    0x00000011;
#endif
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
void HiddenLifecycleTests()
{
    meldra::Runtime runtime;
    meldra::hosting::Win32OverlayOptions options;
    options.width = 320;
    options.height = 180;
    options.topMost = false;
    options.clickThrough = false;
    options.activateOnClick = false;
    meldra::hosting::Win32Overlay overlay(runtime, options);
    const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
    unsigned callbacks = 0;
    auto draw = [&](const meldra::hosting::Win32OverlayFrame &frame) {
        Require(frame.index == callbacks++, "Hidden Runtime frames changed the public presentation index");
    };
    Require(overlay.Draw(draw), "Lifecycle fixture closed unexpectedly");
    SendMessageW(window, WM_SETFOCUS, 0, 0);
    SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 30));
    bool held = false;
    Require(overlay.Draw([&](const auto &frame) {
        draw(frame);
        held = runtime.InputState().mouse[0];
    }) && held,
            "Fixture did not establish held input");
    Require(GetCapture() == window, "Fixture did not establish native mouse capture");
    SendMessageW(window, WM_CHAR, L'x', 0);
    overlay.SetStateProvider([]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
        return meldra::hosting::Win32OverlaySurfaceState{0, 0, 320, 180, false};
    });
    for (int i = 0; i < 3; ++i)
    {
        Require(overlay.Draw(draw), "Hidden overlay closed unexpectedly");
        Require(!runtime.IsDrawing(), "Hidden Draw did not finish its Runtime frame");
        Require(runtime.Input().Take().empty(), "Hidden Draw retained unconsumed host input");
        auto inspection = runtime.BeginFrame(runtime.CurrentFrame());
        Require(!runtime.InputState().focused && !runtime.InputState().AnyDown(),
                "Hidden Draw did not cancel input");
        inspection.End();
    }
    Require(callbacks == 2 && GetCapture() != window, "Hidden Draw ran content or retained native capture");
    overlay.SetStateProvider({});
    Require(overlay.Draw([&](const auto &frame) {
        draw(frame);
        Require(!runtime.InputState().AnyDown(), "Restore replayed hidden input");
    }),
            "Restore closed the overlay");
    SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 30));
    Require(overlay.Draw([&](const auto &frame) {
        draw(frame);
        Require(runtime.InputState().mouse[0], "Restore discarded fresh mouse input");
    }),
            "Restored mouse-down closed the overlay");
    SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(30, 30));
    Require(overlay.Draw([&](const auto &frame) {
        draw(frame);
        Require(!runtime.InputState().mouse[0], "Restored mouse release retained held input");
    }),
            "Restored mouse-up closed the overlay");
    // Both layers hidden must be paced. No exact frame-rate assertion; tolerate normal timer jitter.
    overlay.SetStateProvider([]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
        return meldra::hosting::Win32OverlaySurfaceState{0, 0, 320, 180, false};
    });
    overlay.Draw({});
    const auto started = std::chrono::steady_clock::now();
    for (int i = 0; i < 12; ++i)
        Require(overlay.Draw({}), "Hidden pacing fixture closed unexpectedly");
    Require(std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(30),
            "Hidden-only loop did not wait for messages");
    overlay.RequestClose();
    Require(!overlay.Draw(draw), "Hidden overlay did not process RequestClose");
}
void TargetSnapshotTests(bool detectTargetState)
{
    using namespace meldra::hosting;
    const HWND target =
        CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"MeldraUI snapshot target", WS_POPUP,
                        80, 90, 300, 180, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    Require(target != nullptr, "Cannot create snapshot target");
    // Keep ownership outside the overlay and release only after its owned window is destroyed.
    const auto destroy = [](HWND window) { DestroyWindow(window); };
    const std::unique_ptr<std::remove_pointer_t<HWND>, decltype(destroy)> targetOwner(target, destroy);
    meldra::Runtime runtime;
    Win32OverlayOptions options;
    options.width = 100;
    options.height = 80;
    options.topMost = false;
    options.targetWindow = reinterpret_cast<std::uintptr_t>(target);
    options.activateOnClick = false;
    options.detectTargetState = detectTargetState;
    Win32Overlay overlay(runtime, options);
    const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
    Require(overlay.TargetState() && !overlay.TargetState()->visible && !IsWindowVisible(window),
            "Initially hidden target flashed a visible overlay");
    Require(RedrawWindow(window, nullptr, nullptr, RDW_INTERNALPAINT) != FALSE,
            "Cannot request internal paint on the initially hidden overlay");
    Require(overlay.Draw({}) && !IsWindowVisible(window),
            "Initially hidden Draw did not consume internal paint and preserve visibility");
    ShowWindow(target, SW_SHOWNOACTIVATE);
    unsigned providerCalls = 0;
    unsigned callbacks = 0;
    std::optional<Win32OverlayTargetState> observed;
    overlay.SetStateProvider([&]() -> std::optional<Win32OverlaySurfaceState> {
        ++providerCalls;
        observed = overlay.TargetState();
        Require(observed && observed->bounds, "Provider did not receive target geometry");
        if (!detectTargetState)
            Require(!observed->foreground && !observed->monitorBounds &&
                        observed->geometry == Win32OverlayTargetGeometry::Unknown,
                    "Disabled detection retained optional details");
        if (providerCalls == 1)
        {
            Require(SetWindowPos(target, nullptr, 150, 160, 320, 190, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE,
                    "Cannot move snapshot target");
            Require(overlay.TargetState()->bounds == observed->bounds, "Getter performed another query");
        }
        return std::nullopt;
    });
    auto draw = [&](const Win32OverlayFrame &) {
        ++callbacks;
        Require(overlay.TargetState()->bounds == observed->bounds,
                "Draw and provider used different snapshots");
    };
    Require(overlay.Draw(draw), "Snapshot overlay closed");
    Require(providerCalls == 1 && callbacks == 1 && observed->bounds == Win32OverlayRect{80, 90, 300, 180},
            "Provider was repeated or sampled after the target move");
    RECT applied{};
    GetWindowRect(window, &applied);
    Require(applied.left == 80 && applied.top == 90 && applied.right == 380 && applied.bottom == 270,
            "Default fallback did not reuse the provider snapshot");
    Require(overlay.Pump() && overlay.TargetState()->bounds == observed->bounds, "Pump resampled the target");
    Require(overlay.Draw(draw) && observed->bounds == Win32OverlayRect{150, 160, 320, 190},
            "Next Draw did not refresh the target");
    ShowWindow(target, SW_HIDE);
    Require(overlay.Draw(draw) && providerCalls == 3 && callbacks == 2 &&
                overlay.TargetState()->visible == false && !IsWindowVisible(window),
            "Hidden Draw did not update the target state exactly once");
    overlay.SetStateProvider([]() -> std::optional<Win32OverlaySurfaceState> {
        return Win32OverlaySurfaceState{40, 50, 180, 120, true};
    });
    Require(overlay.Draw({}) && IsWindowVisible(window) && !overlay.TargetState()->visible,
            "Provider override lost precedence over target visibility");
    overlay.SetStateProvider({});
    Require(overlay.Draw({}) && !IsWindowVisible(window), "Clearing provider did not restore target policy");
    ShowWindow(target, SW_SHOWNOACTIVATE);
    MONITORINFO monitor{sizeof(monitor)};
    Require(GetMonitorInfoW(MonitorFromWindow(target, MONITOR_DEFAULTTONEAREST), &monitor) != FALSE,
            "Cannot read target monitor");
    const RECT full = monitor.rcMonitor;
    SetWindowPos(target, nullptr, full.left, full.top, full.right - full.left, full.bottom - full.top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    Require(overlay.Draw({}) &&
                overlay.TargetState()->geometry == (detectTargetState
                                                        ? Win32OverlayTargetGeometry::CoversMonitor
                                                        : Win32OverlayTargetGeometry::Unknown) &&
                IsWindowVisible(window),
            "Full-monitor geometry was treated as unsupported exclusive fullscreen");
    const auto style = GetWindowLongPtrW(target, GWL_STYLE);
    const auto extra = GetWindowLongPtrW(target, GWL_EXSTYLE);
    const auto owner = GetWindow(target, GW_OWNER);
    Win32OverlayOptions foregroundOptions = options;
    foregroundOptions.foregroundOnly = true;
    Win32Overlay foregroundOverlay(runtime, foregroundOptions);
    const HWND foregroundWindow = reinterpret_cast<HWND>(foregroundOverlay.NativeWindowHandle());
    Require(foregroundOverlay.Draw({}) && (IsWindowVisible(foregroundWindow) != FALSE) ==
                                              (foregroundOverlay.TargetState()->foreground == true),
            "Foreground-only policy did not use the target snapshot");
    foregroundOverlay.SetStateProvider([]() -> std::optional<Win32OverlaySurfaceState> {
        return Win32OverlaySurfaceState{40, 50, 180, 120, true};
    });
    Require(foregroundOverlay.Draw({}) && IsWindowVisible(foregroundWindow),
            "Explicit state did not override foreground policy");
    Require(GetWindowLongPtrW(target, GWL_STYLE) == style &&
                GetWindowLongPtrW(target, GWL_EXSTYLE) == extra && GetWindow(target, GW_OWNER) == owner,
            "Host changed target styles or ownership");
}
} // namespace
int main(int argc, char **argv)
{
    try
    {
        HiddenLifecycleTests();
        TargetSnapshotTests(true);
        TargetSnapshotTests(false);
        const unsigned holdMs = argc > 1 ? static_cast<unsigned>(std::strtoul(argv[1], nullptr, 10)) : 0;
        meldra::Runtime runtime;
        bool rejected = false;
        try
        {
            meldra::hosting::Win32OverlayOptions invalid;
            invalid.width = 320;
            meldra::hosting::Win32Overlay overlay(runtime, invalid);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Invalid overlay dimensions were accepted");
        meldra::hosting::Win32OverlayOptions options;
        options.title = L"MeldraUI Overlay smoke";
        options.x = 80;
        options.y = 80;
        options.width = 420;
        options.height = 240;
        options.topMost = false;
        const auto started = std::chrono::steady_clock::now();
        unsigned frames = 0;
        {
            meldra::hosting::Win32Overlay overlay(runtime, options);
            const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
            Require(!overlay.TargetState(), "Floating overlay sampled an unbound target");
            Require(window != nullptr && IsWindow(window), "Overlay did not create an HWND");
            const LONG_PTR exStyle = GetWindowLongPtrW(window, GWL_EXSTYLE);
            constexpr LONG_PTR required =
                WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
            Require((exStyle & required) == required,
                    "Click-through overlay is missing composition window styles");
            Require(overlay.SetCaptureExclusion(true), "SetCaptureExclusion(true) failed");
            DWORD affinity = 0;
            Require(GetWindowDisplayAffinity(window, &affinity) != FALSE &&
                        affinity == CaptureExclusionAffinity,
                    "Capture exclusion affinity was not applied");
            Require(overlay.CaptureExclusion() == true,
                    "CaptureExclusion did not read back the excluded affinity");
            Require(overlay.SetCaptureExclusion(false), "SetCaptureExclusion(false) failed");
            affinity = 0;
            Require(GetWindowDisplayAffinity(window, &affinity) != FALSE && affinity == WDA_NONE,
                    "Capture exclusion affinity was not cleared");
            Require(overlay.CaptureExclusion() == false, "CaptureExclusion did not read back WDA_NONE");
            bool closed = false;
            for (unsigned iteration = 0; iteration < 1000000 && !closed; ++iteration)
            {
                const bool alive = overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
                    Require(frame.index == frames,
                            "Overlay frame index did not start at zero or advance once");
                    auto canvas = frame.runtime.BackgroundCanvas();
                    const float x = 24.f + static_cast<float>(frame.index % 4) * 6.f;
                    canvas.AddRectFilled({x, 24.f}, {x + 180.f, 76.f}, meldra::Rgba8(86, 70, 220, 210), 12.f);
                    canvas.AddRect({x, 24.f}, {x + 180.f, 76.f}, meldra::Rgba8(255, 255, 255, 140), 12.f,
                                   2.f);
                    ++frames;
                    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::steady_clock::now() - started)
                                             .count();
                    if (frames == 4 && (holdMs == 0 || elapsed >= holdMs))
                        overlay.RequestClose();
                });
                if (holdMs && frames >= 4 &&
                    std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(holdMs))
                    overlay.RequestClose();
                if (!alive)
                {
                    closed = true;
                    break;
                }
            }
            Require(closed, "Overlay did not close after RequestClose");
            Require(frames >= 4, "Overlay did not present four requested frames");
            Require(!overlay.Pump(), "Closed overlay still reports live");
        }
        unsigned interactiveFrames = 0;
        {
            meldra::hosting::Win32OverlayOptions interactiveOptions = options;
            interactiveOptions.title = L"MeldraUI Overlay interactive smoke";
            interactiveOptions.clickThrough = false;
            interactiveOptions.excludeFromCapture = true;
            interactiveOptions.width = 240;
            interactiveOptions.height = 140;
            meldra::hosting::Win32Overlay overlay(runtime, interactiveOptions);
            const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
            Require(window != nullptr && IsWindow(window), "Interactive overlay did not create an HWND");
            const LONG_PTR exStyle = GetWindowLongPtrW(window, GWL_EXSTYLE);
            Require((exStyle & WS_EX_NOREDIRECTIONBITMAP) != 0,
                    "Interactive overlay lacks composition style");
            Require((exStyle & (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE)) == 0,
                    "Interactive overlay unexpectedly uses passthrough window styles");
            DWORD affinity = 0;
            Require(GetWindowDisplayAffinity(window, &affinity) != FALSE &&
                        affinity == CaptureExclusionAffinity,
                    "Overlay option excludeFromCapture did not take effect");
            bool closed = false;
            for (unsigned iteration = 0; iteration < 120 && !closed; ++iteration)
            {
                const bool alive = overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
                    auto canvas = frame.runtime.BackgroundCanvas();
                    canvas.AddCircleFilled({120.f, 70.f}, 28.f, meldra::Rgba8(86, 70, 220, 200));
                    ++interactiveFrames;
                    if (interactiveFrames == 2)
                        overlay.RequestClose();
                });
                if (!alive)
                    closed = true;
            }
            Require(closed && interactiveFrames == 2, "Interactive overlay did not present and close twice");
        }
        const wchar_t *targetClass = L"MeldraUI.OverlayTest.Target";
        WNDCLASSEXW targetClassInfo{sizeof(targetClassInfo)};
        targetClassInfo.lpfnWndProc = DefWindowProcW;
        targetClassInfo.hInstance = GetModuleHandleW(nullptr);
        targetClassInfo.lpszClassName = targetClass;
        Require(RegisterClassExW(&targetClassInfo) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS,
                "Cannot register overlay test target class");
        HWND target =
            CreateWindowExW(WS_EX_TOOLWINDOW, targetClass, L"Overlay test target", WS_POPUP | WS_VISIBLE, 200,
                            150, 300, 200, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        Require(target != nullptr && IsWindow(target), "Overlay test target window was not created");
        unsigned policyFrames = 0;
        unsigned hiddenFrames = 0;
        {
            meldra::hosting::Win32OverlayOptions trackedOptions = options;
            trackedOptions.title = L"MeldraUI Overlay tracked smoke";
            trackedOptions.width = 100;
            trackedOptions.height = 80;
            trackedOptions.x = 10;
            trackedOptions.y = 10;
            trackedOptions.clickThrough = false;
            trackedOptions.topMost = false;
            trackedOptions.targetWindow = reinterpret_cast<std::uintptr_t>(target);
            trackedOptions.targetBinding = meldra::hosting::Win32OverlayTargetBinding::ClientArea;
            trackedOptions.hideWithTarget = true;
            trackedOptions.draggable = true;
            trackedOptions.activateOnClick = false;
            meldra::hosting::Win32Overlay overlay(runtime, trackedOptions);
            const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
            Require(GetWindow(window, GW_OWNER) == target,
                    "Target-bound non-topmost overlay is not owned by the target window");
            Require((GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0,
                    "Target-bound overlay unexpectedly carries WS_EX_TOPMOST");
            Require((GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_NOACTIVATE) != 0,
                    "Mouse-driven target overlay lacks WS_EX_NOACTIVATE");
            Require(SendMessageW(window, WM_MOUSEACTIVATE, reinterpret_cast<WPARAM>(window),
                                 MAKELPARAM(HTCLIENT, WM_LBUTTONDOWN)) == MA_NOACTIVATE,
                    "Target-bound overlay would activate and deactivate its target");
            auto draw = [&](bool count = true) {
                const bool alive = overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &) {
                    if (count)
                        ++policyFrames;
                    else
                        ++hiddenFrames;
                });
                Require(alive, "Tracked overlay closed unexpectedly");
            };
            auto rect = [](HWND hwnd) {
                RECT value{};
                Require(GetWindowRect(hwnd, &value) != FALSE, "GetWindowRect failed");
                return value;
            };
            draw();
            RECT current = rect(window);
            Require(current.left == 200 && current.top == 150 && current.right == 500 &&
                        current.bottom == 350,
                    "Built-in target tracking did not match the target client rect");
            SetWindowPos(target, nullptr, 320, 210, 360, 240, SWP_NOZORDER | SWP_NOACTIVATE);
            draw();
            current = rect(window);
            Require(current.left == 320 && current.top == 210 && current.right == 680 &&
                        current.bottom == 450,
                    "Built-in target tracking did not follow target movement/resizing");
            SetWindowPos(target, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            std::array<meldra::hosting::Win32OverlayRect, 1> inputRegions{{{10, 20, 140, 90}}};
            overlay.SetInteractiveRegions(inputRegions);
            draw();
            POINT inside{320 + 40, 210 + 50};
            POINT outside{320 + 250, 210 + 150};
            Require(WindowFromPoint(inside) == window, "Interactive region did not receive input");
            Require(WindowFromPoint(outside) != window,
                    "Transparent area outside interactive regions still captured input");
            overlay.SetInteractiveRegions(std::span<const meldra::hosting::Win32OverlayRect>{});
            draw();
            Require(WindowFromPoint(outside) == window,
                    "Clearing interactive regions did not restore a fully interactive window");
            ShowWindow(target, SW_HIDE);
            draw(false);
            Require(!IsWindowVisible(window) && hiddenFrames == 0,
                    "Built-in policy did not hide while the target was hidden");
            ShowWindow(target, SW_SHOWNOACTIVATE);
            draw();
            Require(IsWindowVisible(window), "Built-in policy did not restore the overlay");
            overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
                return meldra::hosting::Win32OverlaySurfaceState{40, 50, 333, 222, true};
            });
            draw();
            current = rect(window);
            Require(current.left == 40 && current.top == 50 && current.right == 373 && current.bottom == 272,
                    "External state provider did not override the built-in target policy");
            overlay.SetStateProvider(
                []() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> { return std::nullopt; });
            draw();
            current = rect(window);
            Require(current.left == 320 && current.top == 210 && current.right == 680 &&
                        current.bottom == 450,
                    "nullopt provider did not fall back to the built-in target policy");
            overlay.SetStateProvider([]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
                return meldra::hosting::Win32OverlaySurfaceState{0, 0, 100, 100, false};
            });
            draw(false);
            Require(!IsWindowVisible(window) && hiddenFrames == 0, "External hidden state was not applied");
            // An owned window can be re-shown by the shell when its owner restores; a persistent
            // provider hidden state must be re-applied on the next frame.
            ShowWindow(window, SW_SHOWNOACTIVATE);
            Require(IsWindowVisible(window), "Test could not simulate shell re-show of owned overlay");
            draw(false);
            Require(!IsWindowVisible(window) && hiddenFrames == 0,
                    "Provider hidden state was not re-applied after the overlay was externally re-shown");
            overlay.SetStateProvider({});
            draw();
            Require(IsWindowVisible(window), "Clearing the provider did not restore the built-in policy");
            meldra::hosting::Win32OverlayOptions secondOptions = trackedOptions;
            secondOptions.title = L"MeldraUI Overlay second capture layer";
            secondOptions.clickThrough = true;
            secondOptions.excludeFromCapture = false;
            secondOptions.activateOnClick = true;
            meldra::hosting::Win32Overlay second(runtime, secondOptions);
            meldra::hosting::Win32Overlay *layers[]{&overlay, &second};
            meldra::hosting::Win32OverlayCaptureGroup group(layers);
            Require(group.Apply(true) && overlay.CaptureExclusion() == true &&
                        second.CaptureExclusion() == true && group.Effective() == true,
                    "Capture group did not atomically enable exclusion on every layer");
            Require(group.Apply(false) && overlay.CaptureExclusion() == false &&
                        second.CaptureExclusion() == false && group.Effective() == false,
                    "Capture group did not atomically clear exclusion on every layer");
            overlay.RequestClose();
            for (int attempt = 0; attempt < 5 && overlay.Pump(); ++attempt)
            {
            }
            Require(!overlay.Pump(), "Tracked overlay did not close");
        }
        DestroyWindow(target);
        UnregisterClassW(targetClass, GetModuleHandleW(nullptr));
        std::printf("Win32 overlay smoke passed: %u click-through, %u interactive, %u policy frames\n",
                    frames, interactiveFrames, policyFrames);
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Win32 overlay test failed: %s\n", error.what());
        return 1;
    }
}
