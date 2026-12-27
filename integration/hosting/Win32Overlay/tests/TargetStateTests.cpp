#include "TargetState.h"
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace
{
using namespace meldra::hosting;
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
class Window
{
  public:
    explicit Window(HWND owner = nullptr, DWORD style = WS_POPUP, DWORD extra = 0)
    {
        handle_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | extra, L"STATIC",
                                  L"MeldraUI target state test", style, 100, 100, 300, 180, owner, nullptr,
                                  GetModuleHandleW(nullptr), nullptr);
        Require(handle_ != nullptr, "Cannot create target-state fixture");
    }
    ~Window()
    {
        DestroyWindow(handle_);
    }
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;
    HWND Get() const
    {
        return handle_;
    }

  private:
    HWND handle_ = nullptr;
};
void GeometryTests()
{
    using G = Win32OverlayTargetGeometry;
    using meldra::hosting::detail::ClassifyTargetGeometry;
    const Win32OverlayRect monitor{-1920, -200, 1920, 1080};
    Require(ClassifyTargetGeometry(monitor, monitor) == G::CoversMonitor, "Full monitor not recognized");
    Require(ClassifyTargetGeometry({-2000, -300, 2200, 1300}, monitor) == G::CoversMonitor,
            "Spanning geometry does not cover its selected monitor");
    Require(ClassifyTargetGeometry({-1920, -200, 1920, 1040}, monitor) == G::PartialMonitor,
            "Work-area maximization was reported as monitor coverage");
    Require(ClassifyTargetGeometry({-1919, -200, 1919, 1080}, monitor) == G::PartialMonitor,
            "One-pixel gap was ignored");
    Require(ClassifyTargetGeometry({-80, -100, 160, 200}, monitor) == G::PartialMonitor,
            "Partially crossing window was reported as full coverage");
    Require(ClassifyTargetGeometry({0, -200, 100, 100}, monitor) == G::Unknown,
            "Nonintersecting monitor was accepted");
    Require(ClassifyTargetGeometry({-100, 0, 0, 100}, monitor) == G::Unknown, "Empty area was classified");
    const int maximum = std::numeric_limits<int>::max();
    Require(ClassifyTargetGeometry({maximum - 100, 0, 1000, 200}, {maximum - 50, 0, 500, 100}) ==
                G::CoversMonitor,
            "Geometry endpoint arithmetic overflowed");
}
void PolicyTests()
{
    using meldra::hosting::detail::ResolveTargetSurfaceState;
    Win32OverlayTargetState target;
    target.valid = target.visible = true;
    target.bounds = Win32OverlayRect{-300, 40, 200, 100};
    Require(ResolveTargetSurfaceState(target, true, false).visible, "Unknown hints hid a visible target");
    Require(!ResolveTargetSurfaceState(target, true, true).visible, "Unknown foreground was accepted");
    target.foreground = false;
    Require(!ResolveTargetSurfaceState(target, false, true).visible, "Foreground option was ignored");
    target.foreground = true;
    const auto surface = ResolveTargetSurfaceState(target, true, true);
    Require(surface.visible && surface.x == -300 && surface.y == 40 && surface.width == 200 &&
                surface.height == 100,
            "Target bounds were changed by the visibility policy");
    target.cloaked = true;
    Require(!ResolveTargetSurfaceState(target, true, false).visible, "Cloaked target stayed visible");
    Require(ResolveTargetSurfaceState(target, false, false).visible, "hideWithTarget=false was ignored");
    target.cloaked = false;
    target.minimized = true;
    Require(!ResolveTargetSurfaceState(target, true, false).visible, "Minimized target stayed visible");
    target.minimized = false;
    target.visible = false;
    Require(!ResolveTargetSurfaceState(target, true, false).visible, "Hidden target stayed visible");
    target.visible = true;
    target.geometry = Win32OverlayTargetGeometry::CoversMonitor;
    Require(ResolveTargetSurfaceState(target, true, false).visible, "Full-monitor geometry hid the target");
    target.valid = false;
    Require(!ResolveTargetSurfaceState(target, false, false).visible, "Invalid target stayed visible");
    target.valid = true;
    target.bounds.reset();
    Require(!ResolveTargetSurfaceState(target, false, false).visible, "Missing geometry stayed visible");
}
void WindowTests()
{
    using meldra::hosting::detail::QueryTargetForeground;
    using meldra::hosting::detail::QueryTargetState;
    Window target;
    Window popup(target.Get());
    Window nested(popup.Get());
    Window unrelated;
    Require(QueryTargetForeground(target.Get(), nullptr, target.Get()) == true, "Target not foreground");
    Require(QueryTargetForeground(target.Get(), nullptr, nested.Get()) == true, "Owned popup not recognized");
    Require(QueryTargetForeground(target.Get(), unrelated.Get(), unrelated.Get()) == true,
            "Activatable overlay not recognized");
    Require(QueryTargetForeground(target.Get(), nullptr, unrelated.Get()) == false,
            "Unrelated same-process window treated as target family");
    Require(!QueryTargetForeground(target.Get(), nullptr, nullptr), "Missing foreground was not unknown");
    Require(!QueryTargetForeground(reinterpret_cast<HWND>(1), nullptr, unrelated.Get()),
            "Unavailable target owner was not unknown");
    Require(!QueryTargetForeground(target.Get(), nullptr, reinterpret_cast<HWND>(1)),
            "Unavailable foreground owner was not unknown");
    Win32OverlayOptions options;
    auto query = [&](HWND window) { return QueryTargetState(window, nullptr, options); };
    auto state = query(target.Get());
    Require(state.valid && !state.visible && !state.minimized && state.bounds.has_value(),
            "Initial target state is incorrect");
    ShowWindow(target.Get(), SW_SHOWNOACTIVATE);
    state = query(target.Get());
    Require(state.visible && state.bounds == Win32OverlayRect{100, 100, 300, 180},
            "Visible target geometry is incorrect");
    const auto targetStyle = GetWindowLongPtrW(target.Get(), GWL_STYLE);
    const auto targetExtra = GetWindowLongPtrW(target.Get(), GWL_EXSTYLE);
    const auto targetOwner = GetWindow(target.Get(), GW_OWNER);
    MONITORINFO info{sizeof(info)};
    Require(GetMonitorInfoW(MonitorFromWindow(target.Get(), MONITOR_DEFAULTTONEAREST), &info) != FALSE,
            "Cannot read fixture monitor");
    const RECT full = info.rcMonitor;
    Require(SetWindowPos(target.Get(), nullptr, full.left, full.top, full.right - full.left,
                         full.bottom - full.top, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE,
            "Cannot set full-monitor fixture bounds");
    state = query(target.Get());
    Require(state.geometry == Win32OverlayTargetGeometry::CoversMonitor &&
                state.bounds == state.monitorBounds,
            "Actual monitor-sized client was not recognized");
    const auto fullState = state;
    options.detectTargetState = false;
    state = query(target.Get());
    Require(state.valid == fullState.valid && state.visible == fullState.visible &&
                state.minimized == fullState.minimized && state.cloaked == fullState.cloaked &&
                state.bounds == fullState.bounds && !state.foreground && !state.monitorBounds &&
                state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Disabled detection lost baseline state or retained optional details");
    options.foregroundOnly = true;
    state = query(target.Get());
    Require(state.foreground == QueryTargetForeground(target.Get(), nullptr, GetForegroundWindow()) &&
                !state.monitorBounds && state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Foreground-only policy did not request only its required observation");
    options.foregroundOnly = false;
    options.detectTargetState = true;
    Require(GetWindowLongPtrW(target.Get(), GWL_STYLE) == targetStyle &&
                GetWindowLongPtrW(target.Get(), GWL_EXSTYLE) == targetExtra &&
                GetWindow(target.Get(), GW_OWNER) == targetOwner,
            "Target observation changed its styles or ownership");
    ShowWindow(target.Get(), SW_SHOWMINNOACTIVE);
    state = query(target.Get());
    Require(state.minimized && state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Minimized placement was interpreted as monitor geometry");
    ShowWindow(target.Get(), SW_SHOWNOACTIVATE);
    Require(SetWindowPos(target.Get(), nullptr, 100, 100, 0, 100, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE,
            "Cannot set zero-width fixture");
    state = query(target.Get());
    Require(!state.bounds && state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Zero-width client was classified");
    Window mirrored(nullptr, WS_POPUP, WS_EX_LAYOUTRTL);
    state = query(mirrored.Get());
    Require(state.bounds == Win32OverlayRect{100, 100, 300, 180}, "Mirrored client mapping is incorrect");
    Window framed(nullptr, WS_OVERLAPPEDWINDOW);
    ShowWindow(framed.Get(), SW_SHOWNOACTIVATE);
    options.targetBinding = Win32OverlayTargetBinding::WindowFrame;
    state = query(framed.Get());
    Require(state.bounds && state.bounds->width > 0 && state.bounds->height > 0,
            "Window-frame binding has no bounds");
    options.detectTargetState = false;
    const auto frameBounds = state.bounds;
    state = query(framed.Get());
    Require(state.bounds == frameBounds && !state.foreground && !state.monitorBounds &&
                state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Window-frame binding failed with optional detection disabled");
    state = query(reinterpret_cast<HWND>(1));
    Require(!state.valid && !state.bounds && !state.cloaked && !state.foreground &&
                state.geometry == Win32OverlayTargetGeometry::Unknown,
            "Invalid target retained fabricated state");
}
} // namespace
int main()
{
    try
    {
        GeometryTests();
        PolicyTests();
        WindowTests();
        std::puts("Target state geometry, policy and native-window tests passed");
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Target state test failed: %s\n", error.what());
        return 1;
    }
}
