#include <cstdio>
#include <meldra/hosting/Win32Overlay.h>
#include <slate_ui/Context.h>
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
int main()
{
    try
    {
        meldra::Runtime runtime;
        slate_ui::Context ui(runtime);
        slate_ui::MenuState menu;
        constexpr slate_ui::Page pages[] = {{"overlay", "Overlay"}};
        meldra::hosting::Win32OverlayOptions options;
        options.title = L"SlateUI overlay usage";
        options.x = 120;
        options.y = 120;
        options.width = 1000;
        options.height = 680;
        options.clickThrough = false; // Interactive sample; set true for a zero-touch display-only overlay.
        options.draggable = true;     // Alt + left-drag moves the floating overlay window.
        bool menuVisible = true;      // Business-owned visibility; default gesture is INSERT.
        bool insertDown = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        meldra::hosting::Win32Overlay overlay(runtime, options);
        while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
            const bool insert = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
            if (insert && !insertDown)
                menuVisible = !menuVisible;
            insertDown = insert;
            if (menuVisible)
            {
                slate_ui::DrawMenu(ui, "hud", pages, menu, frame.display,
                                   [&](slate_ui::Context &context, int) {
                                       auto drawing = context.Runtime().Draw();
                                       drawing.Text("SlateUI on D3D11 + DirectComposition.");
                                       drawing.Text("INSERT show/hide. Alt + left-drag moves the overlay window.");
                                       drawing.Gap();
                                       const float width = context.Scale().Lu(drawing.AvailablePx().x);
                                       if (slate_ui::Button(context, "close", "Close overlay", {.width = width}))
                                           overlay.RequestClose();
                                   });
            }
        }))
        {
        }
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "SlateUI overlay usage failed: %s\n", error.what());
        return 1;
    }
}
