#include "style/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <meldra/layout/DrawLayout.h>
#include <slate_ui/Menu.h>
#include <slate_ui/Style.h>
#include <slate_ui/widgets/Button.h>
namespace slate_ui
{
void DrawMenu(Context &ui, const char *id, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage)
{
    if (pages.empty())
        return;
    if (!drawPage)
        throw std::invalid_argument("SlateUI menu needs content");
    for (size_t i = 0; i < pages.size(); ++i)
    {
        if (!pages[i].id || !*pages[i].id)
            throw std::invalid_argument("Invalid SlateUI page ID");
        for (size_t j = 0; j < i; ++j)
            if (std::string_view(pages[i].id) == pages[j].id)
                throw std::invalid_argument("Duplicate SlateUI page ID");
    }
    StyleScope style(ui, display);
    detail::IdScope key(ui, id);
    const auto &t = ui.GetTheme();
    const auto &s = ui.Scale();
    const auto surface =
        meldra::containers::Surface::FromDisplay(display, meldra::ui::flow::RootViewport().Pos);
    meldra::containers::WindowContainer menu(detail::UiAccess::Containers(ui), id, state.placement,
                                               {{t.menuWidth, t.menuHeight}, true, true, {360, 260}},
                                               surface);
    if (!menu)
        return;
    const auto origin = menu.Snapshot().geometry.localToScreen.origin;
    const auto size = menu.Snapshot().geometry.size;
    meldra::ui::paint::Current()->AddRectFilled({origin.x, origin.y},
                                                  {origin.x + s.Px(size.width), origin.y + s.Px(size.height)},
                                                  detail::Color(t.palette.background), s.Px(t.radius));
    state.selectedPage = std::clamp(state.selectedPage, 0, static_cast<int>(pages.size() - 1));
    namespace l = meldra::layout;
    l::Node root;
    root.kind = l::Kind::Row;
    root.spec.box.padding = {t.padding, t.padding, t.padding, t.padding};
    root.spec.gap = t.gap;
    l::Node nav, body;
    nav.spec.width = l::Dimension::Fixed(std::min(t.railWidth, size.width / 3));
    body.spec.width = l::Dimension::Fill();
    root.children = {nav, body};
    l::Arrange(root, {0, 0, size.width, size.height});
    l::DrawLayout(s, root, [&](size_t i, const l::Rect &, meldra::Vec2 allocated) {
        meldra::containers::ChildContainer child(detail::UiAccess::Containers(ui),
                                                   i == 0 ? "navigation" : "page",
                                                   {s.Lu(allocated.x), s.Lu(allocated.y)});
        if (!child)
            return;
        if (i == 0)
        {
            meldra::ui::flow::Text("SLATE UI");
            meldra::ui::flow::Separator();
            for (size_t j = 0; j < pages.size(); ++j)
                if (Button(
                        ui, pages[j].id, pages[j].title,
                        {.width = s.Lu(allocated.x), .selected = state.selectedPage == static_cast<int>(j)}))
                    state.selectedPage = static_cast<int>(j);
        }
        else
            drawPage(ui, state.selectedPage);
    });
}
} // namespace slate_ui
