#include "MenuNavigation.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <meldra/detail/Ui.h>
#include <vector>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/containers/Scrollbar.h>
namespace violet_ui::detail
{
void DrawMenuNavigation(Context &ui, std::span<const Page> pages, int &selectedPage, float widthLU,
                        float heightLU)
{
    std::vector<NavigationItem> items;
    for (size_t i = 0; i < pages.size(); ++i)
        items.push_back({static_cast<int>(i), pages[i].id, pages[i].title, pages[i].icon});
    meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, meldra::Vec2(0, 0));
    struct Restore
    {
        ~Restore()
        {
            meldra::ui::appearance::Pop();
        }
    } restore;
    Scrollbar(ui, "navigation", {widthLU, heightLU},
              [&] { NavigationMenu(ui, "pages", items, selectedPage, widthLU, {.iconOnly = true}); });
}
} // namespace violet_ui::detail
