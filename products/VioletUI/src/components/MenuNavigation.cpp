#include "MenuNavigation.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <vector>
#include <violet_ui/Layout.h>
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
    const ScrollbarOptions scrollbar;
    // Balance the reserved right rail on the left, keeping icons on the brand/footer centerline.
    meldra::layout::Node row;
    row.kind = meldra::layout::Kind::Row;
    row.spec.box.padding.left = std::min(widthLU / 2, scrollbar.thickness + 2 * scrollbar.inset);
    row.children.resize(1);
    row.children[0].spec.width = meldra::layout::Dimension::Fill();
    row.children[0].spec.height = meldra::layout::Dimension::Fill();
    meldra::layout::Arrange(row, {0, 0, widthLU, heightLU});
    DrawLayout(ui, row, [&](size_t, const auto &rect, meldra::Vec2) {
        Scrollbar(
            ui, "navigation", {rect.width, rect.height},
            [&] { NavigationMenu(ui, "pages", items, selectedPage, 0, {.iconOnly = true}); }, scrollbar);
    });
}
} // namespace violet_ui::detail
