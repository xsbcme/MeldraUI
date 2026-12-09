#include <future>
#include <imgui.h>
#include <iostream>
#include <meldra/detail/Engine.h>
#include <meldra/platforms/Win32.h>
#include <stdexcept>
#include <system_error>
#include <thread>

namespace
{
struct Window
{
    HWND handle = CreateWindowExW(0, L"STATIC", L"Meldra clipboard test", 0, 0, 0, 0, 0, HWND_MESSAGE,
                                  nullptr, GetModuleHandleW(nullptr), nullptr);
    Window()
    {
        if (!handle)
            throw std::runtime_error("Could not create clipboard test window");
    }
    ~Window()
    {
        DestroyWindow(handle);
    }
};
void Tests()
{
    Window window;
    meldra::Runtime runtime;
    meldra::platforms::Win32 platform(runtime, window.handle);
    meldra::detail::RuntimeAccess::Activate(runtime);
    std::promise<bool> locked;
    std::promise<void> release;
    auto releaseFuture = release.get_future();
    // Open but never empty or write the real clipboard, preserving the user's contents.
    std::jthread blocker([&] {
        Window owner;
        const bool opened = OpenClipboard(owner.handle) != 0;
        locked.set_value(opened);
        if (!opened)
            return;
        releaseFuture.wait();
        CloseClipboard();
    });
    struct Release
    {
        std::promise<void> &signal;
        ~Release()
        {
            signal.set_value();
        }
    } unblock{release};
    if (!locked.get_future().get())
        throw std::runtime_error("Could not lock clipboard for failure test");
    int reported = 0;
    try
    {
        (void)ImGui::GetClipboardText();
    }
    catch (const std::system_error &)
    {
        ++reported;
    }
    try
    {
        ImGui::SetClipboardText("must not be written");
    }
    catch (const std::system_error &)
    {
        ++reported;
    }
    if (reported != 2)
        throw std::runtime_error("Clipboard access failure was silently ignored");
    bool invalidUtf8 = false;
    try
    {
        ImGui::SetClipboardText("\xff");
    }
    catch (const std::system_error &error)
    {
        invalidUtf8 = error.code().value() == ERROR_NO_UNICODE_TRANSLATION;
    }
    if (!invalidUtf8)
        throw std::runtime_error("Invalid UTF-8 did not report conversion failure");
}
} // namespace
int main()
{
    try
    {
        Tests();
        std::cout << "Clipboard failure contracts passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
