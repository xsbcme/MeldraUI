#include <array>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
#ifdef IMGUI_VERSION
#error Installed public headers must keep the UI engine private.
#endif

int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"main", "Package", "Installed SDK"}}};
    bool enabled = false;
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(ui, "main", pages, state, info.display, [&](auto &, int) {
            violet_ui::Switch(ui, "enabled", enabled);
        });
        auto output = frame.End();
        if (n == 2)
            return output.VertexCount() ? 0 : 1;
    }
    return 1;
}
