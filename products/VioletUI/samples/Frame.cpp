#include <array>
#include <iostream>
#include <violet_ui/Layout.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"main", "Controls", "Customer-owned data"}}};
    bool enabled = false;
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(ui, "main", pages, state, info.display, [&](auto &, int) {
            violet_ui::Switch(ui, "enabled", enabled);
            namespace l = meldra::layout;
            l::Node action;
            action.preferred = violet_ui::MeasureButton(ui, "Save").preferred;
            action.spec.width = l::Dimension::Fixed(120);
            auto box = l::Box(action, {.box = {.margin = l::Insets::Uniform(ui.GetTheme().spacing.xxs),
                                               .padding = l::Insets::Uniform(ui.GetTheme().spacing.sm)}});
            const float width = ui.Scale().Lu(runtime.Draw().AvailablePx().x);
            l::Arrange(box, {0, 0, width, l::Measure(box, width).height});
            violet_ui::DrawLayout(ui, box, [&](size_t, const l::Rect &rect, meldra::Vec2) {
                violet_ui::Button(ui, "save", "Save", rect.width);
            });
        });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
