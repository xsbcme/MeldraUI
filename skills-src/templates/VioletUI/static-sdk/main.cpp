#include <array>
#include <iostream>
#include <violet_ui/Layout.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"main", "Static SDK", "Installed package sample"}}};
    bool enabled = false;
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(ui, "main", pages, state, info.display, [&](auto &, int) {
            violet_ui::Switch(ui, "enabled", enabled);
            violet_ui::Button(ui, "apply", "Apply");
        });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
    return 1;
}
