#include <array>
#include <meldra/demo/Host.h>
#include <memory>
#include <slate_ui/Menu.h>
#include <slate_ui/components/Select.h>
#include <slate_ui/containers/Card.h>
#include <slate_ui/widgets/Button.h>
#include <slate_ui/widgets/Input.h>
#include <string>
int main(int argc, char **argv)
{
    std::unique_ptr<slate_ui::Context> ui;
    slate_ui::MenuState menu;
    constexpr std::array pages{slate_ui::Page{"components", "Components"},
                               slate_ui::Page{"layout", "Layout"}};
    constexpr std::array options{slate_ui::SelectOption{1, "first", "First option"},
                                 slate_ui::SelectOption{2, "second", "Second option"},
                                 slate_ui::SelectOption{3, "locked", "Disabled option", true}};
    std::array<char, 128> name{"Independent SlateUI"};
    std::optional<int> selected = 1;
    int clicks = 0;
    return meldra::demo::Run(
        argc, argv, L"SlateUI / Dx11",
        {[&](meldra::Runtime &runtime) { ui = std::make_unique<slate_ui::Context>(runtime); },
         [&](const meldra::demo::Frame &frame) {
             if (frame.smokeTest)
                 menu.selectedPage = static_cast<int>((frame.index / 24) % 2);
             slate_ui::DrawMenu(
                 *ui, "slate", pages, menu, frame.display, [&](slate_ui::Context &context, int page) {
                     const auto available = context.Runtime().Draw().AvailablePx();
                     slate_ui::Card(
                         context, "sample",
                         page == 0 ? "Product-owned controls" : "Fixed header / scrollable body",
                         {context.Scale().Lu(available.x), context.Scale().Lu(available.y)}, [&] {
                             if (page == 0)
                             {
                                 context.Runtime().Draw().Text(
                                     "Light palette, square surfaces, separate source product.");
                                 slate_ui::Input(context, "name", name, 240);
                                 slate_ui::Select(context, "choice", options, selected, 240);
                                 if (slate_ui::Button(context, "action", "Run action"))
                                     ++clicks;
                                 context.Runtime().Draw().Text("Actions: " + std::to_string(clicks));
                             }
                             else
                                 for (int i = 0; i < 32; ++i)
                                     context.Runtime().Draw().Text("Content row " + std::to_string(i + 1));
                         });
                 });
         },
         [&] { ui.reset(); }});
}
