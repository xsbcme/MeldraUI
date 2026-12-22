#include <Windows.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <meldra/hosting/Win32Overlay.h>
#include <stdexcept>
#include <string>
#include <violet_ui/Context.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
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
} // namespace
int main(int argc, char **argv)
{
    try
    {
        unsigned holdMs = 0;
        bool excludeFromCapture = false;
        for (int i = 1; i < argc; ++i)
        {
            if (std::strcmp(argv[i], "--exclude-capture") == 0)
                excludeFromCapture = true;
            else
                holdMs = static_cast<unsigned>(std::strtoul(argv[i], nullptr, 10));
        }
        meldra::Runtime runtime;
        violet_ui::Context ui(runtime);
        violet_ui::MenuState menu;
        bool enabled = true;
        unsigned applied = 0;
        constexpr violet_ui::Page pages[] = {{"overlay", "Overlay", "VioletUI rendered by the overlay host"}};
        meldra::hosting::Win32OverlayOptions options;
        options.title = L"MeldraUI Overlay E2E";
        options.x = 140;
        options.y = 140;
        options.width = 620;
        options.height = 400;
        options.topMost = false;
        options.clickThrough = false;
        options.excludeFromCapture = excludeFromCapture;
        meldra::hosting::Win32Overlay overlay(runtime, options);
        const HWND window = reinterpret_cast<HWND>(overlay.NativeWindowHandle());
        Require(window != nullptr && IsWindow(window), "Overlay E2E did not create an HWND");
        const LONG_PTR exStyle = GetWindowLongPtrW(window, GWL_EXSTYLE);
        Require((exStyle & WS_EX_NOREDIRECTIONBITMAP) != 0, "Overlay E2E is missing composition window style");
        if (excludeFromCapture)
        {
            DWORD affinity = 0;
            Require(GetWindowDisplayAffinity(window, &affinity) != FALSE &&
                        affinity == CaptureExclusionAffinity,
                    "Overlay E2E capture exclusion option was not applied");
        }
        const auto started = std::chrono::steady_clock::now();
        unsigned frames = 0;
        bool closed = false;
        for (unsigned iteration = 0; iteration < 1000000 && !closed; ++iteration)
        {
            const bool alive = overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
                Require(frame.index == frames, "Overlay E2E frame index did not advance once");
                violet_ui::DrawMenu(ui, "overlay-e2e", pages, menu, frame.display,
                                    [&](violet_ui::Context &context, int) {
                                        violet_ui::Text(context, "VioletUI is rendering inside a DirectComposition overlay.");
                                        violet_ui::Switch(context, "enabled", enabled);
                                        if (violet_ui::Button(context, "apply", enabled ? "Apply" : "Disabled"))
                                            ++applied;
                                        const std::string count = "Apply requests: " + std::to_string(applied);
                                        violet_ui::Text(context, count);
                                        if (violet_ui::Button(context, "close", "Close overlay"))
                                            overlay.RequestClose();
                                    });
                ++frames;
                const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                         std::chrono::steady_clock::now() - started)
                                         .count();
                if (frames == 6 && (holdMs == 0 || elapsed >= holdMs))
                    overlay.RequestClose();
            });
            if (holdMs && frames >= 6 &&
                std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(holdMs))
                overlay.RequestClose();
            if (!alive)
                closed = true;
        }
        Require(closed, "Overlay E2E did not close after RequestClose");
        Require(frames >= 6, "Overlay E2E did not present six frames");
        std::printf("Overlay VioletUI E2E passed: %u frames\n", frames);
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Overlay VioletUI E2E failed: %s\n", error.what());
        return 1;
    }
}
