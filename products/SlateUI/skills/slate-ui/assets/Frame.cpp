#include <array>
#include <iostream>
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    slate_ui::Context ui(runtime);
    slate_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<slate_ui::Page, 1> pages{{{"main", "Controls"}}};
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        slate_ui::DrawMenu(ui, "main", pages, state, info.display,
                           [&](auto &, int) { slate_ui::Button(ui, "save", "Save"); });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
