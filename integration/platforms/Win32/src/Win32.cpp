#include <cfloat>
#include <chrono>
#include <cwchar>
#include <meldra/platforms/Win32.h>
#include <imm.h>
#include <stdexcept>
#include <string>
#include <system_error>
#include <limits>
#include <windowsx.h>
namespace meldra::platforms
{
namespace
{
[[noreturn]] void ClipboardError(const char *operation)
{
    const auto error = GetLastError();
    throw std::system_error(error ? error : ERROR_GEN_FAILURE, std::system_category(), operation);
}
struct ClipboardScope
{
    explicit ClipboardScope(HWND window)
    {
        if (!OpenClipboard(window)) ClipboardError("OpenClipboard");
    }
    ~ClipboardScope() { CloseClipboard(); }
};
std::string Utf8(std::wstring_view text)
{
    if (text.empty())
        return {};
    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("Clipboard text is too long");
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0,
                                           nullptr, nullptr);
    if (!length) ClipboardError("WideCharToMultiByte");
    std::string out(length, '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
                             out.data(), length, nullptr, nullptr))
        ClipboardError("WideCharToMultiByte");
    return out;
}
std::wstring Utf16(std::string_view text)
{
    if (text.empty())
        return {};
    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("Clipboard text is too long");
    const int length =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (!length) ClipboardError("MultiByteToWideChar");
    std::wstring out(length, L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
                             out.data(), length))
        ClipboardError("MultiByteToWideChar");
    return out;
}
std::string ReadClipboard(HWND window)
{
    ClipboardScope clipboard(window);
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return {};
    auto data = GetClipboardData(CF_UNICODETEXT);
    if (!data) ClipboardError("GetClipboardData");
    const auto *text = static_cast<const wchar_t *>(GlobalLock(data));
    if (!text) ClipboardError("GlobalLock");
    struct Unlock { HANDLE handle; ~Unlock() { GlobalUnlock(handle); } } unlock{data};
    const auto length = GlobalSize(data) / sizeof(wchar_t);
    const auto *end = std::wmemchr(text, L'\0', length);
    if (!end) throw std::invalid_argument("Clipboard text is not terminated");
    return Utf8({text, static_cast<std::size_t>(end - text)});
}
void WriteClipboard(HWND window, std::string_view text)
{
    auto wide = Utf16(text);
    const auto bytes = (wide.size() + 1) * sizeof(wchar_t);
    auto memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory) ClipboardError("GlobalAlloc");
    struct Memory { HGLOBAL handle; ~Memory() { if (handle) GlobalFree(handle); } } owned{memory};
    auto *data = GlobalLock(memory);
    if (!data) ClipboardError("GlobalLock");
    memcpy(data, wide.c_str(), bytes);
    GlobalUnlock(memory);
    ClipboardScope clipboard(window);
    if (!EmptyClipboard()) ClipboardError("EmptyClipboard");
    if (!SetClipboardData(CF_UNICODETEXT, memory)) ClipboardError("SetClipboardData");
    owned.handle = nullptr; // The system owns the memory only after SetClipboardData succeeds.
}
input::Key TranslateKey(WPARAM key, LPARAM bits)
{
    using K = input::Key;
    if (key >= '0' && key <= '9')
        return static_cast<K>(static_cast<int>(K::D0) + key - '0');
    if (key >= 'A' && key <= 'Z')
        return static_cast<K>(static_cast<int>(K::A) + key - 'A');
    if (key >= VK_F1 && key <= VK_F12)
        return static_cast<K>(static_cast<int>(K::F1) + key - VK_F1);
    if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9)
        return static_cast<K>(static_cast<int>(K::Keypad0) + key - VK_NUMPAD0);
    const bool extended = (bits & (1 << 24)) != 0;
    switch (key)
    {
    case VK_TAB:
        return K::Tab;
    case VK_LEFT:
        return K::Left;
    case VK_RIGHT:
        return K::Right;
    case VK_UP:
        return K::Up;
    case VK_DOWN:
        return K::Down;
    case VK_PRIOR:
        return K::PageUp;
    case VK_NEXT:
        return K::PageDown;
    case VK_HOME:
        return K::Home;
    case VK_END:
        return K::End;
    case VK_INSERT:
        return K::Insert;
    case VK_DELETE:
        return K::Delete;
    case VK_BACK:
        return K::Backspace;
    case VK_SPACE:
        return K::Space;
    case VK_RETURN:
        return extended ? K::KeypadEnter : K::Enter;
    case VK_ESCAPE:
        return K::Escape;
    case VK_OEM_7:
        return K::Apostrophe;
    case VK_OEM_COMMA:
        return K::Comma;
    case VK_OEM_MINUS:
        return K::Minus;
    case VK_OEM_PERIOD:
        return K::Period;
    case VK_OEM_2:
        return K::Slash;
    case VK_OEM_1:
        return K::Semicolon;
    case VK_OEM_PLUS:
        return K::Equal;
    case VK_OEM_4:
        return K::LeftBracket;
    case VK_OEM_5:
        return K::Backslash;
    case VK_OEM_6:
        return K::RightBracket;
    case VK_OEM_3:
        return K::GraveAccent;
    case VK_CAPITAL:
        return K::CapsLock;
    case VK_SCROLL:
        return K::ScrollLock;
    case VK_NUMLOCK:
        return K::NumLock;
    case VK_SNAPSHOT:
        return K::PrintScreen;
    case VK_PAUSE:
        return K::Pause;
    case VK_DECIMAL:
        return K::KeypadDecimal;
    case VK_DIVIDE:
        return K::KeypadDivide;
    case VK_MULTIPLY:
        return K::KeypadMultiply;
    case VK_SUBTRACT:
        return K::KeypadSubtract;
    case VK_ADD:
        return K::KeypadAdd;
    case VK_SHIFT:
        return MapVirtualKeyW((bits >> 16) & 255, MAPVK_VSC_TO_VK_EX) == VK_RSHIFT ? K::RightShift
                                                                                   : K::LeftShift;
    case VK_CONTROL:
        return extended ? K::RightCtrl : K::LeftCtrl;
    case VK_MENU:
        return extended ? K::RightAlt : K::LeftAlt;
    case VK_LWIN:
        return K::LeftSuper;
    case VK_RWIN:
        return K::RightSuper;
    case VK_APPS:
        return K::Menu;
    default:
        return K::None;
    }
}
} // namespace
struct Win32::Impl
{
    struct ClipboardOwner
    {
        HWND window;
    };
    std::shared_ptr<ClipboardOwner> clipboard;
    PlatformBinding binding;
    Runtime &runtime;
    HWND window;
    unsigned buttons = 0;
    wchar_t highSurrogate = 0;
    bool tracking = false;
    input::Cursor cursor = input::Cursor::Arrow;
    std::chrono::steady_clock::time_point previous = std::chrono::steady_clock::now();
    void Modifiers()
    {
        auto &q = runtime.Input();
        q.Keyboard(input::Key::ModCtrl, (GetKeyState(VK_CONTROL) & 0x8000) != 0);
        q.Keyboard(input::Key::ModShift, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
        q.Keyboard(input::Key::ModAlt, (GetKeyState(VK_MENU) & 0x8000) != 0);
        q.Keyboard(input::Key::ModSuper, ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) != 0);
    }
    void ApplyCursor()
    {
        const wchar_t *ids[]{IDC_ARROW,    IDC_IBEAM,    IDC_SIZEALL, IDC_SIZENS, IDC_SIZEWE,
                             IDC_SIZENWSE, IDC_SIZENESW, IDC_HAND,    IDC_NO};
        SetCursor(cursor == input::Cursor::Hidden ? nullptr
                                                  : LoadCursorW(nullptr, ids[static_cast<unsigned>(cursor)]));
    }
};
Win32::Win32(Runtime &runtime, HWND window) : impl_(std::make_unique<Impl>(nullptr, PlatformBinding{}, runtime, window))
{
    if (!IsWindow(window))
        throw std::invalid_argument("Invalid Win32 integration window");
    impl_->clipboard = std::make_shared<Impl::ClipboardOwner>(window);
    std::weak_ptr<Impl::ClipboardOwner> clipboard = impl_->clipboard;
    impl_->binding = runtime.BindPlatformServices({[clipboard] {
                                     auto owner = clipboard.lock();
                                     return owner ? ReadClipboard(owner->window) : std::string{};
                                 },
                                 [clipboard](std::string_view text) {
                                     if (auto owner = clipboard.lock())
                                         WriteClipboard(owner->window, text);
                                 }});
    runtime.Input().Focus(GetForegroundWindow() == window);
}
Win32::~Win32()
{
    if (GetCapture() == impl_->window)
        ReleaseCapture();
    impl_->clipboard.reset();
}
void Win32::EnableDpiAwareness()
{
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
        SetProcessDPIAware();
}
bool Win32::ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    auto &s = *impl_;
    auto &q = s.runtime.Input();
    switch (message)
    {
    case WM_MOUSEMOVE:
        if (!s.tracking)
        {
            TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, s.window, 0};
            TrackMouseEvent(&e);
            s.tracking = true;
        }
        q.Pointer({static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))});
        break;
    case WM_MOUSELEAVE:
        s.tracking = false;
        q.Pointer({-FLT_MAX, -FLT_MAX});
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_XBUTTONUP: {
        const int button =
            (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP || message == WM_LBUTTONDBLCLK)   ? 0
            : (message == WM_RBUTTONDOWN || message == WM_RBUTTONUP || message == WM_RBUTTONDBLCLK) ? 1
            : (message == WM_MBUTTONDOWN || message == WM_MBUTTONUP || message == WM_MBUTTONDBLCLK)
                ? 2
                : (GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? 3 : 4);
        const bool down = message != WM_LBUTTONUP && message != WM_RBUTTONUP && message != WM_MBUTTONUP &&
                          message != WM_XBUTTONUP;
        if (down)
        {
            if (!s.buttons && !GetCapture())
                SetCapture(s.window);
            s.buttons |= 1u << button;
        }
        else
        {
            s.buttons &= ~(1u << button);
            if (!s.buttons && GetCapture() == s.window)
                ReleaseCapture();
        }
        q.Pointer({static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))});
        q.Button(button, down);
        break;
    }
    case WM_MOUSEWHEEL:
        q.Wheel({0, GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA)});
        break;
    case WM_MOUSEHWHEEL:
        q.Wheel({-GET_WHEEL_DELTA_WPARAM(wParam) / static_cast<float>(WHEEL_DELTA), 0});
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        s.Modifiers();
        const auto key = TranslateKey(wParam, lParam);
        const bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
        if (key == input::Key::PrintScreen && !down)
            q.Keyboard(key, true);
        if (key != input::Key::None)
            q.Keyboard(key, down);
        break;
    }
    case WM_CHAR: {
        wchar_t c = static_cast<wchar_t>(wParam);
        if (c >= 0xD800 && c <= 0xDBFF)
        {
            s.highSurrogate = c;
            break;
        }
        if (s.highSurrogate)
        {
            if (c >= 0xDC00 && c <= 0xDFFF)
            {
                wchar_t chars[]{s.highSurrogate, c};
                q.Text(Utf8({chars, 2}));
                s.highSurrogate = 0;
                break;
            }
            q.Text("\xEF\xBF\xBD");
            s.highSurrogate = 0;
        }
        if (c >= 0xDC00 && c <= 0xDFFF)
            q.Text("\xEF\xBF\xBD");
        else
            q.Text(Utf8({&c, 1}));
        break;
    }
    case WM_SETFOCUS:
        q.Focus(true);
        break;
    case WM_KILLFOCUS:
        q.Focus(false);
        s.highSurrogate = 0;
        for (int b = 0; b < 5; ++b)
            if (s.buttons & (1u << b))
                q.Button(b, false);
        s.buttons = 0;
        if (GetCapture() == s.window)
            ReleaseCapture();
        break;
    case WM_CAPTURECHANGED:
        if (reinterpret_cast<HWND>(lParam) != s.window)
        {
            for (int b = 0; b < 5; ++b)
                if (s.buttons & (1u << b))
                    q.Button(b, false);
            s.buttons = 0;
        }
        break;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT)
        {
            s.ApplyCursor();
            return true;
        }
        break;
    }
    return false;
}
FrameInfo Win32::Frame()
{
    auto &s = *impl_;
    RECT client{};
    GetClientRect(s.window, &client);
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(s.window, MONITOR_DEFAULTTONEAREST), &monitor);
    const auto now = std::chrono::steady_clock::now();
    const double delta = std::chrono::duration<double>(now - s.previous).count();
    s.previous = now;
    if (GetForegroundWindow() == s.window)
    {
        s.Modifiers();
        const std::pair<int, input::Key> modifiers[]{
            {VK_LSHIFT, input::Key::LeftShift},  {VK_RSHIFT, input::Key::RightShift},
            {VK_LCONTROL, input::Key::LeftCtrl}, {VK_RCONTROL, input::Key::RightCtrl},
            {VK_LMENU, input::Key::LeftAlt},     {VK_RMENU, input::Key::RightAlt},
            {VK_LWIN, input::Key::LeftSuper},    {VK_RWIN, input::Key::RightSuper}};
        for (auto [native, key] : modifiers)
            s.runtime.Input().Keyboard(key, (GetKeyState(native) & 0x8000) != 0);
    }
    if (GetForegroundWindow() == s.window || GetCapture() == s.window)
    {
        POINT p;
        if (GetCursorPos(&p) && ScreenToClient(s.window, &p))
            s.runtime.Input().Pointer({static_cast<float>(p.x), static_cast<float>(p.y)});
    }
    return {{static_cast<float>(GetDpiForWindow(s.window)),
             {static_cast<float>(client.right), static_cast<float>(client.bottom)},
             {static_cast<float>(monitor.rcWork.right - monitor.rcWork.left),
              static_cast<float>(monitor.rcWork.bottom - monitor.rcWork.top)}},
            delta > 0 ? delta : 1.0 / 60.0};
}
void Win32::Apply(const input::HostEffects &effects)
{
    auto &s = *impl_;
    s.cursor = effects.cursor;
    POINT cursor;
    if (GetCursorPos(&cursor) && WindowFromPoint(cursor) == s.window)
        s.ApplyCursor();
    if (effects.imeVisible)
    {
        if (HIMC context = ImmGetContext(s.window))
        {
            COMPOSITIONFORM form{};
            form.dwStyle = CFS_FORCE_POSITION;
            form.ptCurrentPos = {static_cast<LONG>(effects.imePositionPx.x),
                                 static_cast<LONG>(effects.imePositionPx.y)};
            ImmSetCompositionWindow(context, &form);
            CANDIDATEFORM candidate{};
            candidate.dwStyle = CFS_CANDIDATEPOS;
            candidate.ptCurrentPos = {form.ptCurrentPos.x,
                                      form.ptCurrentPos.y + static_cast<LONG>(effects.imeLineHeightPx)};
            ImmSetCandidateWindow(context, &candidate);
            ImmReleaseContext(s.window, context);
        }
    }
}
} // namespace meldra::platforms
