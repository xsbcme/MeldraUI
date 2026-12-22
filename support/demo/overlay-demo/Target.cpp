#include <Windows.h>
#include <cstdio>
#include <cwchar>
namespace
{
constexpr int ButtonAId = 101;
constexpr int ButtonBId = 102;
constexpr int ResetId = 103;
constexpr int StatusId = 104;
struct TargetState
{
    HWND status = nullptr;
    HFONT font = nullptr;
    HBRUSH background = nullptr;
    int clicksA = 0;
    int clicksB = 0;
};
void UpdateStatus(TargetState &state, const wchar_t *last)
{
    wchar_t text[256];
    std::swprintf(text, sizeof(text) / sizeof(text[0]), L"Target clicks: A=%d, B=%d, total=%d\nLast event: %s", state.clicksA,
                  state.clicksB, state.clicksA + state.clicksB, last);
    SetWindowTextW(state.status, text);
}
LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    TargetState *state = reinterpret_cast<TargetState *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message)
    {
    case WM_NCCREATE:
        SetWindowLongPtrW(window, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams));
        return DefWindowProcW(window, message, wParam, lParam);
    case WM_CREATE: {
        state = reinterpret_cast<TargetState *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        state->background = CreateSolidBrush(RGB(22, 32, 58));
        state->font = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        auto child = [&](const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int width, int height,
                         int id) {
            HWND control = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, width, height, window,
                                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(state->font), TRUE);
            return control;
        };
        child(L"STATIC", L"Normal target controls", 0, 32, 210, 260, 28, 0);
        child(L"BUTTON", L"Target Button A", BS_PUSHBUTTON | WS_TABSTOP, 32, 246, 250, 46, ButtonAId);
        child(L"BUTTON", L"Target Button B", BS_PUSHBUTTON | WS_TABSTOP, 32, 304, 250, 46, ButtonBId);
        child(L"BUTTON", L"Reset clicks", BS_PUSHBUTTON | WS_TABSTOP, 32, 362, 250, 40, ResetId);
        state->status = child(L"STATIC", L"Target clicks: A=0, B=0, total=0\nLast event: none", 0, 32, 420, 260,
                             80, StatusId);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        if (!state)
            break;
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, RGB(244, 247, 255));
        SetBkColor(dc, RGB(22, 32, 58));
        return reinterpret_cast<LRESULT>(state->background);
    }
    case WM_COMMAND: {
        if (!state)
            break;
        const int id = LOWORD(wParam);
        if (HIWORD(wParam) != BN_CLICKED)
            return 0;
        if (id == ButtonAId)
        {
            ++state->clicksA;
            UpdateStatus(*state, L"Target Button A");
        }
        else if (id == ButtonBId)
        {
            ++state->clicksB;
            UpdateStatus(*state, L"Target Button B");
        }
        else if (id == ResetId)
        {
            state->clicksA = 0;
            state->clicksB = 0;
            UpdateStatus(*state, L"Reset clicks");
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        FillRect(dc, &client, state && state->background ? state->background
                                                         : static_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH)));
        RECT header{0, 0, client.right, 104};
        HBRUSH headerBrush = CreateSolidBrush(RGB(25, 140, 110));
        FillRect(dc, &header, headerBrush);
        DeleteObject(headerBrush);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(244, 247, 255));
        HFONT titleFont = CreateFontW(34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                      DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HGDIOBJ previous = SelectObject(dc, titleFont);
        RECT title{32, 20, client.right - 32, 84};
        DrawTextW(dc, L"OVERLAY TARGET - a normal interactive application", -1, &title,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(dc, previous);
        DeleteObject(titleFont);
        HFONT bodyFont = state && state->font ? state->font : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        previous = SelectObject(dc, bodyFont);
        RECT body{32, 126, client.right - 32, 198};
        DrawTextW(dc,
                  L"Click Target Button A / B through the transparent overlay, or drag this window. "
                  L"The overlay should follow without flicker; HUD graphics stay click-through.",
                  -1, &body, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
        body = RECT{32, 520, 290, 680};
        DrawTextW(dc,
                  L"Overlay menu: INSERT shows / hides.\n"
                  L"Clicks on transparent HUD / empty overlay areas must arrive here.\n"
                  L"Clicks inside the VioletUI menu stay in the overlay.",
                  -1, &body, DT_LEFT | DT_WORDBREAK);
        SelectObject(dc, previous);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        if (state)
        {
            if (state->font)
                DeleteObject(state->font);
            if (state->background)
                DeleteObject(state->background);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDPIAware();
    TargetState state;
    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.lpfnWndProc = &WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"MeldraUI.OverlayDemo.Target";
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&windowClass))
        return 1;
    HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"MeldraUI Overlay Capture Target",
                                  WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN, 60, 60, 1600, 900, nullptr,
                                  nullptr, instance, &state);
    if (!window)
        return 1;
    ShowWindow(window, SW_SHOWDEFAULT);
    UpdateWindow(window);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}
