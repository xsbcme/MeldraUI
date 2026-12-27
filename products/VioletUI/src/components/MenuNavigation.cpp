#include "MenuNavigation.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <vector>
#include <violet_ui/Layout.h>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Tooltip.h>
namespace violet_ui::detail
{
void DrawMenuNavigation(Context &ui, std::span<const Page> pages, int &selectedPage, float widthLU,
                        float heightLU, bool collapsed)
{
    std::vector<NavigationItem> items;
    for (size_t i = 0; i < pages.size(); ++i)
    {
        NavigationItem item;
        item.value = static_cast<int>(i);
        item.id = pages[i].id;
        item.label = pages[i].title;
        item.icon = pages[i].icon;
        item.iconSlot = pages[i].iconSlot;
        items.push_back(std::move(item));
    }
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
    const float track = scrollbar.thickness + 2 * scrollbar.inset;
    const float gutter = collapsed ? track : std::max(track, ui.GetTheme().spacing.md);
    row.spec.box.padding.left = gutter;
    row.spec.box.padding.right = gutter - track;
    row.children.resize(1);
    row.children[0].spec.width = meldra::layout::Dimension::Fill();
    row.children[0].spec.height = meldra::layout::Dimension::Fill();
    meldra::layout::Arrange(row, {0, 0, widthLU, heightLU});
    DrawLayout(ui, row, [&](size_t, const auto &rect, meldra::Vec2) {
        Scrollbar(
            ui, "navigation", {rect.width, rect.height},
            [&] { NavigationMenu(ui, "pages", items, selectedPage, 0, {.iconOnly = collapsed}); }, scrollbar);
    });
}
float MeasureMenuToggle(Context &ui)
{
    const auto &m = style::Get(ui).metrics;
    return std::max({m.control, m.iconSize,
                     ui.Scale().Lu(meldra::ui::flow::TextHeight()) + 2 * m.verticalPadding}) +
           2 * ui.GetTheme().spacing.xs;
}
void DrawMenuToggle(Context &ui, float widthLU, float heightLU, bool collapsed, MenuState &state,
                    const MenuOptions &options)
{
    meldra::containers::ChildContainer toggle(UiAccess::Containers(ui), "sidebar-toggle", {widthLU, heightLU},
                                              {false, false, false, false});
    if (!toggle)
        return;
    const ScrollbarOptions scrollbar;
    const float track = scrollbar.thickness + 2 * scrollbar.inset;
    const float gutter = collapsed ? track : std::max(track, ui.GetTheme().spacing.md);
    const auto &theme = style::Get(ui);
    const auto &m = theme.metrics;
    const auto &s = ui.Scale();
    const float inset = ui.GetTheme().spacing.xs;
    const float height = std::max(0.f, heightLU - 2 * inset);
    if (height <= 0 || widthLU <= 2 * gutter)
        return;
    IdScope identity(ui, "action");
    meldra::ui::flow::LocalCursor(s.Px(gutter, inset));
    if (widgets::Activate(s.Px(widthLU - 2 * gutter, height), "##toggle"))
        state.sidebarCollapsed = !state.sidebarCollapsed;
    if (!meldra::ui::interaction::Visible())
        return;
    const auto feedback = widgets::LastFeedback(ui);
    const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
    const float radius = s.Px(m.buttonRadius);
    auto canvas = meldra::ui::paint::Current();
    canvas.AddRectFilled(
        a, b,
        style::Color(feedback.held ? theme.colors.pressed
                                   : style::Mix(meldra::Color{}, theme.colors.hovered, feedback.hover)),
        radius);
    const float leading =
        m.navigationMarkerWidth > 0
            ? std::max(m.horizontalPadding,
                       m.navigationMarkerInset + m.navigationMarkerWidth + m.horizontalPadding)
            : m.horizontalPadding;
    const float glyph = s.Px(m.iconSize);
    const float glyphX = collapsed ? (a.x + b.x) / 2 : a.x + s.Px(leading) + glyph / 2;
    widgets::DrawIcon(ui, collapsed ? IconName::ChevronRight : IconName::ChevronLeft,
                      {glyphX, (a.y + b.y) / 2}, glyph, theme.colors.muted);
    const auto label = collapsed ? options.sidebarExpandLabel : options.sidebarCollapseLabel;
    if (!collapsed)
        widgets::Caption(label, {glyphX + glyph / 2 + s.Px(m.horizontalPadding), a.y},
                         {b.x - s.Px(m.horizontalPadding), b.y}, theme.colors.muted, false);
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, a, b, radius);
    Tooltip(ui, "label", label);
}
} // namespace violet_ui::detail
