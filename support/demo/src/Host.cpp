#include "Renderer.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <meldra/demo/Host.h>
#include <meldra/platforms/Win32.h>
#include <string_view>
namespace meldra::demo
{
namespace
{
class Host
{
  public:
    Host(const Callbacks &callbacks) : callbacks_(callbacks)
    {
    }
    ~Host()
    {
        if (callbacksStarted_ && callbacks_.shutdown)
        {
            try
            {
                callbacks_.shutdown();
            }
            catch (...)
            {
            }
        }
        renderer_.reset();
        platform_.reset();
        runtime_.reset();
        if (window_)
            DestroyWindow(window_);
        if (registered_)
            UnregisterClassW(L"MeldraUI.Demo.Host", GetModuleHandleW(nullptr));
    }
    int Execute(int argc, char **argv, const wchar_t *title)
    {
        bool warp = false, narrow = false;
        for (int i = 1; i < argc; ++i)
        {
            std::string_view arg = argv[i];
            if (arg == "--smoke-test")
                smoke_ = true;
            else if (arg == "--warp")
                warp = true;
            else if (arg == "--narrow")
                narrow = true;
            else if (arg.starts_with("--frames="))
                frameLimit_ = std::stoull(std::string(arg.substr(9)));
        }
        if (smoke_ && !frameLimit_)
            frameLimit_ = 36;
        platforms::Win32::EnableDpiAwareness();
        WNDCLASSEXW wc{sizeof(WNDCLASSEXW)};
        wc.style = CS_CLASSDC;
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"MeldraUI.Demo.Host";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        registered_ = RegisterClassExW(&wc) != 0;
        if (!registered_)
            throw std::runtime_error("Cannot register demo window");
        float dpiScale = static_cast<float>(GetDpiForSystem()) / 96.f;
        RECT area{0, 0, static_cast<LONG>((narrow ? 480 : 1280) * dpiScale),
                  static_cast<LONG>((narrow ? 730 : 850) * dpiScale)};
        AdjustWindowRectExForDpi(&area, WS_OVERLAPPEDWINDOW, FALSE, 0, static_cast<UINT>(96 * dpiScale));
        MONITORINFO primary{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &primary);
        area.right = area.left + std::min(area.right - area.left, primary.rcWork.right - primary.rcWork.left);
        area.bottom = area.top + std::min(area.bottom - area.top, primary.rcWork.bottom - primary.rcWork.top);
        window_ = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                                  CW_USEDEFAULT, area.right - area.left, area.bottom - area.top, nullptr,
                                  nullptr, wc.hInstance, this);
        if (!window_)
            throw std::runtime_error("Cannot create demo window");
        runtime_ = std::make_unique<Runtime>();
        platform_ = std::make_unique<platforms::Win32>(*runtime_, window_);
        renderer_ = CreateRenderer();
        renderer_->Initialize(window_, warp);
        callbacksStarted_ = true;
        if (callbacks_.initialize)
            callbacks_.initialize(*runtime_);
        ShowWindow(window_, SW_SHOWDEFAULT);
        UpdateWindow(window_);
        bool done = false;
        bool producedGeometry = false;
        uint64_t index = 0;
        while (!done)
        {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                if (msg.message == WM_QUIT)
                    done = true;
            }
            if (done)
                break;
            if (IsIconic(window_))
            {
                Sleep(10);
                continue;
            }
            if (resizeWidth_ && resizeHeight_)
            {
                renderer_->Resize(resizeWidth_, resizeHeight_);
                resizeWidth_ = resizeHeight_ = 0;
            }
            if (!renderer_->NewFrame())
            {
                Sleep(10);
                continue;
            }
            const auto info = platform_->Frame();
            auto uiFrame = runtime_->BeginFrame(info);
            Frame frame{info.display, index, smoke_, *runtime_};
            callbacks_.draw(frame);
            auto output = uiFrame.End();
            // A hidden menu still advances input, resources and presentation with an empty frame.
            producedGeometry |= output.VertexCount() != 0;
            platform_->Apply(output.hostEffects);
            renderer_->Render(output);
            if (smoke_ && index % 24 == 8)
                SetWindowPos(window_, nullptr, 0, 0, 640, 560, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (smoke_ && index % 24 == 20)
                SetWindowPos(window_, nullptr, 0, 0, 1100, 790, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            ++index;
            if (frameLimit_ && index >= frameLimit_)
                break;
        }
        if (!producedGeometry)
            throw std::runtime_error("Demo produced no geometry during its run");
        std::printf("Demo completed: %llu frames%s\n", static_cast<unsigned long long>(index),
                    smoke_ ? ", resize smoke passed" : "");
        return 0;
    }

  private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        auto *self = reinterpret_cast<Host *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_NCCREATE)
        {
            self = static_cast<Host *>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (self && self->platform_ && self->platform_->ProcessMessage(message, wParam, lParam))
            return 1;
        switch (message)
        {
        case WM_SIZE:
            if (self && wParam != SIZE_MINIMIZED)
            {
                self->resizeWidth_ = LOWORD(lParam);
                self->resizeHeight_ = HIWORD(lParam);
            }
            return 0;
        case WM_DPICHANGED: {
            auto *r = reinterpret_cast<RECT *>(lParam);
            SetWindowPos(window, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU)
                return 0;
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(window, message, wParam, lParam);
    }
    const Callbacks &callbacks_;
    HWND window_ = nullptr;
    std::unique_ptr<Runtime> runtime_;
    std::unique_ptr<platforms::Win32> platform_;
    std::unique_ptr<Renderer> renderer_;
    bool registered_ = false, callbacksStarted_ = false, smoke_ = false;
    unsigned resizeWidth_ = 0, resizeHeight_ = 0;
    uint64_t frameLimit_ = 0;
};
} // namespace
int Run(int argc, char **argv, const wchar_t *title, const Callbacks &callbacks)
{
#ifdef _MSC_VER
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--smoke-test" || std::string_view(argv[i]).starts_with("--frames="))
        {
            _set_error_mode(_OUT_TO_STDERR);
            _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
            break;
        }
#endif
    try
    {
        return Host(callbacks).Execute(argc, argv, title);
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "Demo error: %s\n", e.what());
        bool unattended = false;
        for (int i = 1; i < argc; ++i)
            unattended |= std::string_view(argv[i]) == "--smoke-test" ||
                          std::string_view(argv[i]).starts_with("--frames=");
        if (!unattended)
            MessageBoxA(nullptr, e.what(), "MeldraUI demo", MB_OK | MB_ICONERROR);
        return 1;
    }
}
} // namespace meldra::demo
