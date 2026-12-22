#include "OverlayGraphicsBackend.h"
#include <dwmapi.h>
#include <meldra/hosting/Win32Overlay.h>
#include <meldra/platforms/Win32.h>
#include <objbase.h>
#include <atomic>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>
namespace meldra::hosting
{
namespace
{
std::atomic<std::uint64_t> nextClassId{0};
[[noreturn]] void ThrowHresult(HRESULT result, const char *operation)
{
    std::ostringstream message;
    message << operation << " failed (HRESULT 0x" << std::hex << std::setw(8) << std::setfill('0')
            << static_cast<unsigned long>(result) << ')';
    throw std::runtime_error(message.str());
}
void Check(HRESULT result, const char *operation)
{
    if (FAILED(result))
        ThrowHresult(result, operation);
}
[[noreturn]] void ThrowLastError(const char *operation)
{
    const DWORD error = GetLastError();
    std::error_code code(static_cast<int>(error), std::system_category());
    throw std::system_error(code, operation);
}
constexpr int MaximumWindowSide = 32767;
constexpr DWORD CaptureExclusionAffinity =
#ifdef WDA_EXCLUDEFROMCAPTURE
    WDA_EXCLUDEFROMCAPTURE;
#else
    0x00000011;
#endif
} // namespace
struct Win32Overlay::Impl
{
    Impl(Runtime &runtime, Win32OverlayOptions options) : runtime_(runtime), options_(std::move(options))
    {
    }
    ~Impl()
    {
        graphics_.reset();
        platform_.reset();
        if (window_ && IsWindow(window_))
            DestroyWindow(window_);
        closeHandle_.store(nullptr, std::memory_order_release);
        window_ = nullptr;
        if (classRegistered_)
        {
            UnregisterClassW(className_.c_str(), module_);
            classRegistered_ = false;
        }
        if (comInitialized_)
        {
            CoUninitialize();
            comInitialized_ = false;
        }
    }
    void ValidateOptions()
    {
        if (options_.width < 0 || options_.height < 0 || (options_.width == 0) != (options_.height == 0))
            throw std::invalid_argument("Overlay width and height must both be zero or both be positive");
        if (options_.width > MaximumWindowSide || options_.height > MaximumWindowSide)
            throw std::invalid_argument("Overlay dimensions exceed the Win32 window limit");
        if (options_.width > 0 &&
            (options_.x > std::numeric_limits<int>::max() - options_.width ||
             options_.y > std::numeric_limits<int>::max() - options_.height))
            throw std::invalid_argument("Overlay bounds exceed the Win32 coordinate range");
    }
    void Initialize()
    {
        ValidateOptions();
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (com == RPC_E_CHANGED_MODE)
        {
            // The thread already initialized COM in another apartment; DirectComposition can still be used.
        }
        else
        {
            Check(com, "CoInitializeEx");
            comInitialized_ = true;
        }
        platforms::Win32::EnableDpiAwareness();
        CreateOverlayWindow();
        graphics_ = detail::CreateOverlayGraphicsBackend(window_, width_, height_, options_.topMost);
        platform_ = std::make_unique<platforms::Win32>(runtime_, window_);
        ApplySurfaceState(Win32OverlaySurfaceState{bounds_.left, bounds_.top, static_cast<int>(width_),
                                                    static_cast<int>(height_), true});
        if (!options_.topMost && options_.targetWindow != 0 &&
            options_.targetBinding != Win32OverlayTargetBinding::None)
        {
            HWND target = reinterpret_cast<HWND>(options_.targetWindow);
            if (IsWindow(target) && GetWindow(window_, GW_OWNER) == target)
                SetWindowPos(window_, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    void CreateOverlayWindow()
    {
        module_ = GetModuleHandleW(nullptr);
        className_ = L"MeldraUI.Hosting.Win32Overlay." + std::to_wstring(++nextClassId);
        WNDCLASSEXW windowClass{sizeof(windowClass)};
        windowClass.style = 0;
        windowClass.lpfnWndProc = &Impl::WindowProc;
        windowClass.hInstance = module_;
        windowClass.lpszClassName = className_.c_str();
        windowClass.hCursor = options_.clickThrough ? nullptr : LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassExW(&windowClass))
            ThrowLastError("RegisterClassExW");
        classRegistered_ = true;
        if (options_.width == 0)
        {
            MONITORINFO monitor{sizeof(monitor)};
            if (!GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &monitor))
                ThrowLastError("GetMonitorInfoW");
            bounds_ = monitor.rcWork;
        }
        else
        {
            bounds_ = {options_.x, options_.y, options_.x + options_.width, options_.y + options_.height};
        }
        DWORD exStyle = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW;
        if (options_.topMost)
            exStyle |= WS_EX_TOPMOST;
        if (options_.clickThrough)
            exStyle |= WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
        else if (!options_.activateOnClick)
            exStyle |= WS_EX_NOACTIVATE;
        HWND owner = nullptr;
        if (!options_.topMost && options_.targetWindow != 0 &&
            options_.targetBinding != Win32OverlayTargetBinding::None)
        {
            HWND target = reinterpret_cast<HWND>(options_.targetWindow);
            if (IsWindow(target))
                owner = target;
        }
        window_ = CreateWindowExW(exStyle, className_.c_str(), options_.title.c_str(), WS_POPUP, bounds_.left,
                                  bounds_.top, bounds_.right - bounds_.left, bounds_.bottom - bounds_.top,
                                  owner, nullptr, module_, this);
        if (!window_)
            ThrowLastError("CreateWindowExW");
        if (options_.clickThrough)
        {
            // Layered hit testing supplies cross-process passthrough; DComp still supplies every pixel.
            if (!SetLayeredWindowAttributes(window_, 0, 255, LWA_ALPHA))
                ThrowLastError("SetLayeredWindowAttributes");
        }
        if (options_.excludeFromCapture && !SetCaptureExclusion(true))
            ThrowLastError("SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE)");
        width_ = static_cast<unsigned>(bounds_.right - bounds_.left);
        height_ = static_cast<unsigned>(bounds_.bottom - bounds_.top);
        closeHandle_.store(window_, std::memory_order_release);
    }
    std::optional<Win32OverlaySurfaceState> ResolveSurfaceState()
    {
        if (stateProvider_)
        {
            if (auto state = stateProvider_())
                return state;
        }
        if (options_.targetWindow != 0 && options_.targetBinding != Win32OverlayTargetBinding::None)
        {
            HWND target = reinterpret_cast<HWND>(options_.targetWindow);
            if (!IsWindow(target))
                return Win32OverlaySurfaceState{appliedX_, appliedY_, appliedWidth_, appliedHeight_, false};
            bool visible = true;
            if (options_.hideWithTarget)
            {
                if (!IsWindowVisible(target) || IsIconic(target))
                    visible = false;
                DWORD cloaked = 0;
                if (SUCCEEDED(DwmGetWindowAttribute(target, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
                    visible = false;
            }
            RECT bounds{};
            if (options_.targetBinding == Win32OverlayTargetBinding::WindowFrame)
            {
                if (FAILED(DwmGetWindowAttribute(target, DWMWA_EXTENDED_FRAME_BOUNDS, &bounds, sizeof(bounds))) &&
                    !GetWindowRect(target, &bounds))
                    return Win32OverlaySurfaceState{appliedX_, appliedY_, appliedWidth_, appliedHeight_, false};
            }
            else
            {
                RECT client{};
                POINT origin{0, 0};
                if (!GetClientRect(target, &client) || !ClientToScreen(target, &origin))
                    return Win32OverlaySurfaceState{appliedX_, appliedY_, appliedWidth_, appliedHeight_, false};
                bounds = {origin.x, origin.y, origin.x + client.right, origin.y + client.bottom};
            }
            return Win32OverlaySurfaceState{bounds.left, bounds.top, bounds.right - bounds.left,
                                             bounds.bottom - bounds.top, visible};
        }
        if (window_)
        {
            RECT current{};
            if (GetWindowRect(window_, &current))
                return Win32OverlaySurfaceState{current.left, current.top, current.right - current.left,
                                                current.bottom - current.top, true};
        }
        return Win32OverlaySurfaceState{bounds_.left, bounds_.top, static_cast<int>(width_),
                                        static_cast<int>(height_), true};
    }
    bool ApplySurfaceState(const Win32OverlaySurfaceState &state)
    {
        if (!window_)
            return false;
        if (!state.visible || state.width <= 0 || state.height <= 0)
        {
            // Owned windows are hidden/restored together with their owner by the shell. A persistent
            // provider "hidden" state must win even if ownership restored the HWND behind our back.
            if (surfaceVisible_ || IsWindowVisible(window_))
            {
                ShowWindow(window_, SW_HIDE);
            }
            surfaceVisible_ = false;
            return false;
        }
        const bool changed = !surfaceVisible_ || state.x != appliedX_ || state.y != appliedY_ ||
                             state.width != appliedWidth_ || state.height != appliedHeight_;
        if (!changed)
            return true;
        // A topmost window already carries WS_EX_TOPMOST. Keep its band position stable while moving so
        // several overlays and the target never fight over z-order during drags.
        constexpr UINT flags = SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_SHOWWINDOW;
        if (!SetWindowPos(window_, nullptr, state.x, state.y, state.width, state.height, flags))
            ThrowLastError("SetWindowPos");
        appliedX_ = state.x;
        appliedY_ = state.y;
        appliedWidth_ = state.width;
        appliedHeight_ = state.height;
        surfaceVisible_ = true;
        resizeWidth_ = static_cast<unsigned>(state.width);
        resizeHeight_ = static_cast<unsigned>(state.height);
        return true;
    }
    bool SetCaptureExclusion(bool exclude) noexcept
    {
        if (!window_ || !IsWindow(window_))
            return false;
        return SetWindowDisplayAffinity(window_, exclude ? CaptureExclusionAffinity : WDA_NONE) != FALSE;
    }
    bool BeginWindowDrag() noexcept
    {
        if (!window_ || options_.clickThrough)
            return false;
        ReleaseCapture();
        SendMessageW(window_, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        return true;
    }
    void SetInteractiveRegions(std::span<const Win32OverlayRect> regions)
    {
        if (!window_ || options_.clickThrough)
            return;
        std::vector<Win32OverlayRect> next;
        next.reserve(regions.size());
        for (const auto &rect : regions)
        {
            if (rect.width <= 0 || rect.height <= 0)
                continue;
            next.push_back(rect);
        }
        if (next == interactiveRegions_)
            return;
        interactiveRegions_ = std::move(next);
        if (interactiveRegions_.empty())
        {
            SetWindowRgn(window_, nullptr, TRUE);
            return;
        }
        HRGN combined = CreateRectRgn(0, 0, 0, 0);
        if (!combined)
            return;
        for (const auto &rect : interactiveRegions_)
        {
            RECT native{rect.x, rect.y, rect.x + rect.width, rect.y + rect.height};
            HRGN piece = CreateRectRgnIndirect(&native);
            if (!piece)
            {
                DeleteObject(combined);
                return;
            }
            CombineRgn(combined, combined, piece, RGN_OR);
            DeleteObject(piece);
        }
        if (!SetWindowRgn(window_, combined, TRUE))
        {
            DeleteObject(combined);
            return;
        }
        // SetWindowRgn owns combined after success.
    }
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (!options_.clickThrough && options_.draggable && options_.targetBinding == Win32OverlayTargetBinding::None &&
            message == WM_LBUTTONDOWN && (GetKeyState(VK_MENU) & 0x8000) != 0)
        {
            BeginWindowDrag();
            return 0;
        }
        if (!options_.clickThrough && platform_ && platform_->ProcessMessage(message, wParam, lParam))
            return 1;
        switch (message)
        {
        case WM_MOUSEACTIVATE:
            if (!options_.activateOnClick)
                return MA_NOACTIVATE;
            break;
        case WM_CLOSE:
            closed_ = true;
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            closed_ = true;
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED)
            {
                resizeWidth_ = LOWORD(lParam);
                resizeHeight_ = HIWORD(lParam);
            }
            return 0;
        case WM_DPICHANGED:
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            ValidateRect(window, nullptr);
            return 0;
        case WM_NCHITTEST:
            if (options_.clickThrough)
                return HTTRANSPARENT;
            break;
        case WM_SETCURSOR:
            if (options_.clickThrough)
                return TRUE;
            break;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU)
                return 0;
            break;
        }
        return DefWindowProcW(window, message, wParam, lParam);
    }
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        Impl *self = nullptr;
        if (message == WM_NCCREATE)
        {
            self = static_cast<Impl *>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams);
            self->window_ = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        else
        {
            self = reinterpret_cast<Impl *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        }
        if (message == WM_NCDESTROY)
        {
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            if (self)
            {
                self->closeHandle_.store(nullptr, std::memory_order_release);
                if (self->window_ == window)
                    self->window_ = nullptr;
                self->closed_ = true;
            }
            return 0;
        }
        if (!self)
            return DefWindowProcW(window, message, wParam, lParam);
        return self->HandleMessage(window, message, wParam, lParam);
    }
    bool Pump()
    {
        HWND target = window_;
        if (!target || closed_)
            return false;
        MSG message;
        while (IsWindow(target) && PeekMessageW(&message, target, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        return !closed_ && window_ != nullptr;
    }
    bool Draw(const std::function<void(const Win32OverlayFrame &)> &draw)
    {
        if (!Pump())
            return false;
        if (!ApplySurfaceState(*ResolveSurfaceState()))
        {
            if (platform_)
                (void)platform_->Frame();
            return true;
        }
        if (IsIconic(window_))
        {
            Sleep(10);
            return true;
        }
        if (resizeWidth_ && resizeHeight_)
        {
            const unsigned width = resizeWidth_;
            const unsigned height = resizeHeight_;
            resizeWidth_ = resizeHeight_ = 0;
            graphics_->Resize(width, height);
            width_ = width;
            height_ = height;
        }
        const FrameInfo info = platform_->Frame();
        auto uiFrame = runtime_.BeginFrame(info);
        Win32OverlayFrame frame{info.display, info.deltaSeconds, frameIndex_, runtime_};
        if (draw)
            draw(frame);
        auto output = uiFrame.End();
        if (!options_.clickThrough)
            platform_->Apply(output.hostEffects);
        graphics_->Render(output);
        ++frameIndex_;
        return true;
    }
    Runtime &runtime_;
    Win32OverlayOptions options_;
    Win32OverlayStateProvider stateProvider_;
    std::unique_ptr<detail::OverlayGraphicsBackend> graphics_;
    std::unique_ptr<platforms::Win32> platform_;
    std::wstring className_;
    HMODULE module_ = nullptr;
    HWND window_ = nullptr;
    std::atomic<HWND> closeHandle_{nullptr};
    RECT bounds_{};
    unsigned width_ = 0;
    unsigned height_ = 0;
    unsigned resizeWidth_ = 0;
    unsigned resizeHeight_ = 0;
    int appliedX_ = 0;
    int appliedY_ = 0;
    int appliedWidth_ = 0;
    int appliedHeight_ = 0;
    std::uint64_t frameIndex_ = 0;
    bool classRegistered_ = false;
    bool comInitialized_ = false;
    bool closed_ = false;
    bool surfaceVisible_ = false;
    std::vector<Win32OverlayRect> interactiveRegions_;
};
Win32Overlay::Win32Overlay(Runtime &runtime, Win32OverlayOptions options)
    : impl_(std::make_unique<Impl>(runtime, std::move(options)))
{
    impl_->Initialize();
}
Win32Overlay::~Win32Overlay() = default;
bool Win32Overlay::Pump()
{
    return impl_->Pump();
}
bool Win32Overlay::Draw(const std::function<void(const Win32OverlayFrame &)> &draw)
{
    return impl_->Draw(draw);
}
void Win32Overlay::RequestClose() noexcept
{
    if (HWND window = impl_->closeHandle_.load(std::memory_order_acquire))
        PostMessageW(window, WM_CLOSE, 0, 0);
}
std::uintptr_t Win32Overlay::NativeWindowHandle() const noexcept
{
    return reinterpret_cast<std::uintptr_t>(impl_->window_);
}
bool Win32Overlay::SetCaptureExclusion(bool exclude) noexcept
{
    return impl_->SetCaptureExclusion(exclude);
}
std::optional<bool> Win32Overlay::CaptureExclusion() const noexcept
{
    if (!impl_->window_ || !IsWindow(impl_->window_))
        return std::nullopt;
    DWORD affinity = 0;
    if (!GetWindowDisplayAffinity(impl_->window_, &affinity))
        return std::nullopt;
    if (affinity == CaptureExclusionAffinity)
        return true;
    if (affinity == WDA_NONE)
        return false;
    return std::nullopt;
}
void Win32Overlay::SetStateProvider(Win32OverlayStateProvider provider)
{
    impl_->stateProvider_ = std::move(provider);
}
bool Win32Overlay::BeginWindowDrag() noexcept
{
    return impl_->BeginWindowDrag();
}
void Win32Overlay::SetInteractiveRegions(std::span<const Win32OverlayRect> regions)
{
    impl_->SetInteractiveRegions(regions);
}
Win32OverlayCaptureGroup::Win32OverlayCaptureGroup(std::span<Win32Overlay *const> overlays) noexcept
{
    for (Win32Overlay *overlay : overlays)
    {
        if (overlay)
            overlays_.push_back(overlay);
    }
}
bool Win32OverlayCaptureGroup::Apply(bool exclude) noexcept
{
    std::vector<std::optional<bool>> previous;
    previous.reserve(overlays_.size());
    for (Win32Overlay *overlay : overlays_)
        previous.push_back(overlay->CaptureExclusion());
    std::size_t applied = 0;
    for (; applied < overlays_.size(); ++applied)
    {
        if (!overlays_[applied]->SetCaptureExclusion(exclude))
            break;
    }
    if (applied == overlays_.size())
        return true;
    for (std::size_t index = 0; index < applied; ++index)
    {
        const bool fallback = previous[index] ? *previous[index] : !exclude;
        (void)overlays_[index]->SetCaptureExclusion(fallback);
    }
    return false;
}
std::optional<bool> Win32OverlayCaptureGroup::Effective() const noexcept
{
    if (overlays_.empty())
        return std::nullopt;
    const std::optional<bool> first = overlays_.front()->CaptureExclusion();
    if (!first)
        return std::nullopt;
    for (Win32Overlay *overlay : overlays_)
    {
        if (overlay->CaptureExclusion() != first)
            return std::nullopt;
    }
    return first;
}
} // namespace meldra::hosting
