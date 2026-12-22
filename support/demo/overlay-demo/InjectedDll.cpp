#include "OverlayScene.h"
#include <Windows.h>
#include <atomic>
namespace
{
std::atomic<HWND> overlayWindow{nullptr};
std::atomic<bool> running{false};
void PublishWindow(std::uintptr_t window)
{
    overlayWindow.store(reinterpret_cast<HWND>(window), std::memory_order_release);
}
DWORD WINAPI Worker(LPVOID)
{
    meldra::demo::overlay::SceneOptions options;
    options.title = L"MeldraUI Overlay - injected DLL";
    options.excludeFromCapture = true;
    options.clickThrough = false;
    options.ready = &PublishWindow;
    const int result = meldra::demo::overlay::RunOverlayScene(options);
    overlayWindow.store(nullptr, std::memory_order_release);
    running.store(false, std::memory_order_release);
    return static_cast<DWORD>(result);
}
} // namespace
extern "C" __declspec(dllexport) DWORD WINAPI MeldraOverlayStart(LPVOID)
{
    bool expected = false;
    if (!running.compare_exchange_strong(expected, true))
        return 1;
    HANDLE thread = CreateThread(nullptr, 0, &Worker, nullptr, 0, nullptr);
    if (!thread)
    {
        running.store(false, std::memory_order_release);
        return 0;
    }
    CloseHandle(thread);
    return 1;
}
extern "C" __declspec(dllexport) DWORD WINAPI MeldraOverlayStop()
{
    if (HWND window = overlayWindow.load(std::memory_order_acquire))
        return PostMessageW(window, WM_CLOSE, 0, 0) ? 1 : 0;
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(instance);
    return TRUE;
}
