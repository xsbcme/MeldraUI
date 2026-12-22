#include <Windows.h>
#include <string>
namespace
{
LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        HBRUSH background = CreateSolidBrush(RGB(22, 32, 58));
        FillRect(dc, &client, background);
        DeleteObject(background);
        RECT header{0, 0, client.right, 92};
        HBRUSH headerBrush = CreateSolidBrush(RGB(25, 140, 110));
        FillRect(dc, &header, headerBrush);
        DeleteObject(headerBrush);
        RECT accent{client.right - 220, 120, client.right - 40, 340};
        HBRUSH accentBrush = CreateSolidBrush(RGB(230, 132, 44));
        FillRect(dc, &accent, accentBrush);
        DeleteObject(accentBrush);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(244, 247, 255));
        HFONT font = CreateFontW(34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HGDIOBJ previous = SelectObject(dc, font);
        RECT title{32, 20, client.right - 32, 80};
        DrawTextW(dc, L"CAPTURE TARGET - normal application content", -1, &title,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        font = static_cast<HFONT>(SelectObject(dc, font));
        DeleteObject(font);
        font = CreateFontW(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        SelectObject(dc, font);
        RECT body{32, 126, client.right - 260, 260};
        DrawTextW(dc,
                  L"This window is an ordinary target process.\n"
                  L"A capture should keep all target pixels visible while omitting the overlay window.",
                  -1, &body, DT_LEFT | DT_WORDBREAK);
        font = static_cast<HFONT>(SelectObject(dc, font));
        DeleteObject(font);
        SelectObject(dc, previous);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDPIAware();
    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.lpfnWndProc = &WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"MeldraUI.OverlayDemo.Target";
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&windowClass))
        return 1;
    HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"MeldraUI Overlay Capture Target",
                                  WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 1120, 760, nullptr, nullptr,
                                  instance, nullptr);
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
