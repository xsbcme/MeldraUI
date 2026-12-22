#include <cstdio>
#include <meldra/hosting/Win32Overlay.h>
#include <string>
#include <violet_ui/Context.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
int main()
{
    try
    {
        meldra::Runtime runtime;
        violet_ui::Context ui(runtime);
        violet_ui::MenuState menu;
        bool enabled = true;
        unsigned applied = 0;
        constexpr violet_ui::Page pages[] = {{"overlay", "Overlay", "VioletUI on DirectComposition"}};
        meldra::hosting::Win32OverlayOptions options;
        options.title = L"VioletUI overlay usage";
        options.x = 120;
        options.y = 120;
        options.width = 1000;
        options.height = 680;
        options.clickThrough = false; // Interactive sample; set true for a zero-touch display-only overlay.
        options.draggable = true;     // Alt + left-drag moves the floating overlay window.
        meldra::hosting::Win32Overlay overlay(runtime, options);
        while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
            violet_ui::DrawMenu(ui, "hud", pages, menu, frame.display, [&](violet_ui::Context &context, int) {
                violet_ui::Text(context, "This menu is painted by D3D11 and composed by DirectComposition.");
                violet_ui::Text(context, "Alt + left-drag moves this overlay window.");
                violet_ui::Switch(context, "enabled", enabled);
                if (violet_ui::Button(context, "apply", enabled ? "Apply" : "Disabled"))
                    ++applied;
                const std::string count = "Apply requests: " + std::to_string(applied);
                violet_ui::Text(context, count);
                if (violet_ui::Button(context, "close", "Close overlay"))
                    overlay.RequestClose();
            });
        }))
        {
        }
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "VioletUI overlay usage failed: %s\n", error.what());
        return 1;
    }
}
