#include "components/MenuBrand.h"
#include "components/MenuFooter.h"
#include "components/MenuNavigation.h"
#include "detail/MenuSurfaceScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/Style.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
void DrawMenu(Context &ui, const char *instanceId, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage, const MenuOptions &options,
              const std::function<void(Context &)> &drawOverlays)
{
    const auto &theme = style::Get(ui);
    if (pages.empty())
        return;
    if (!instanceId || !drawPage)
        throw std::invalid_argument("Menu needs an instance ID and page callback");
    if (!std::isfinite(options.sidebarExpandedWidth) || options.sidebarExpandedWidth <= 0 ||
        options.sidebarExpandedWidth > 100000 || !std::isfinite(options.sidebarBreakpoint) ||
        options.sidebarBreakpoint < 0 || options.sidebarBreakpoint > 100000)
        throw std::invalid_argument("Menu needs a positive sidebar width and nonnegative breakpoint in LU");
    StyleScope scope(ui, display);
    const auto &s = ui.Scale();
    auto &selectedPage = state.selectedPage;
    selectedPage = std::clamp(selectedPage, 0, static_cast<int>(pages.size() - 1));
    meldra::Vec2 available = display.clientSizePx;
    if (available.x <= 0 || available.y <= 0)
        return;
    const auto surface =
        meldra::containers::Surface::FromDisplay(display, meldra::ui::flow::RootViewport().Pos);
    meldra::containers::WindowSpec spec{{theme.metrics.width, theme.metrics.height}};
    spec.movable = options.movable;
    spec.resizable = options.resizable;
    spec.minimum = options.minimum;
    meldra::containers::WindowContainer menu(detail::UiAccess::Containers(ui), instanceId, state.placement,
                                             spec, surface);
    if (menu)
    {
        style::DrawSurface(ui, menu.Snapshot(), theme.colors.shell, s.Px(theme.metrics.shellRadius));
        const auto logicalSize = menu.Snapshot().geometry.size;
        const auto origin = menu.Snapshot().geometry.localToScreen.origin;
        detail::MenuSurfaceScope menuSurface(
            ui, {origin.x, origin.y, s.Px(logicalSize.width), s.Px(logicalSize.height)});
        const meldra::Vec2 size = s.Px(logicalSize.width, logicalSize.height);
        meldra::ui::flow::PushInstance(&ui);
        struct MenuIdScope
        {
            ~MenuIdScope()
            {
                meldra::ui::flow::PopId();
            }
        } menuIdentity;
        const NavigationItem probe{0, "minimum", {}, IconName::Grid};
        const ScrollbarOptions scrollbar;
        const float track = scrollbar.thickness + 2 * scrollbar.inset;
        const float collapsedWidth = std::max(
            theme.metrics.rail,
            MeasureNavigationMenu(ui, std::span(&probe, 1), 0, {.iconOnly = true}).minimum.width + 2 * track);
        const float expandedWidth = std::max(options.sidebarExpandedWidth, collapsedWidth);
        const float bodyMinimum = std::max(0.f, options.minimum.width - collapsedWidth);
        const bool autoCollapsed = options.sidebarCollapsible && options.sidebarAutoCollapse &&
                                   (logicalSize.width < options.sidebarBreakpoint ||
                                    logicalSize.width < expandedWidth + bodyMinimum);
        const bool collapsed = !options.sidebarCollapsible || state.sidebarCollapsed || autoCollapsed;
        const float railLU = std::min(collapsed ? collapsedWidth : expandedWidth, logicalSize.width);
        const bool compactFooter = options.sidebarCollapsible && collapsed;
        const bool compactBrand = options.sidebarCollapsible && !ui.GetTheme().components.menu.navigationTop;
        const float brandContentHeight = std::max(
            theme.metrics.brandSize,
            !collapsed && !options.brandText.empty() && !options.brandSlot ? theme.metrics.titleFont : 0.f);
        const float brandHeight =
            compactBrand ? brandContentHeight
                         : std::max(0.f, std::min(brandContentHeight, theme.metrics.navigationTop -
                                                                          theme.metrics.brandTop -
                                                                          theme.metrics.navigationGap));
        const float navigationTop = compactBrand
                                        ? theme.metrics.brandTop + brandHeight + ui.GetTheme().spacing.xl
                                        : theme.metrics.navigationTop;
        const float rail = s.Px(railLU);
        meldra::ui::flow::LocalCursor(s.Px(0, theme.metrics.brandTop));
        detail::DrawMenuBrand(ui, railLU, brandHeight, collapsed, options);
        const float footerHeight =
            std::min(detail::MeasureMenuFooter(ui, options.footerText, railLU, compactFooter),
                     std::max(0.f, logicalSize.height - navigationTop));
        const float toggleHeight =
            options.sidebarCollapsible && !autoCollapsed
                ? std::min(detail::MeasureMenuToggle(ui),
                           std::max(0.f, logicalSize.height - footerHeight - navigationTop))
                : 0.f;
        const float navigationHeight =
            std::max(0.f, logicalSize.height - navigationTop -
                              (options.sidebarCollapsible ? 0.f : theme.metrics.navigationBottom) -
                              footerHeight - toggleHeight);
        meldra::ui::flow::LocalCursor(s.Px(0, navigationTop));
        if (navigationHeight > 0)
            detail::DrawMenuNavigation(ui, pages, selectedPage, railLU, navigationHeight, collapsed);
        if (toggleHeight > 0)
        {
            meldra::ui::flow::LocalCursor(s.Px(0, logicalSize.height - footerHeight - toggleHeight));
            detail::DrawMenuToggle(ui, railLU, toggleHeight, collapsed, state, options);
        }
        meldra::ui::flow::LocalCursor(s.Px(0, logicalSize.height - footerHeight));
        detail::DrawMenuFooter(ui, options.footerText, railLU, footerHeight, compactFooter);
        meldra::ui::flow::LocalCursor({rail, 0});
        {
            meldra::containers::ChildContainer body(detail::UiAccess::Containers(ui), "body",
                                                    {s.Lu(size.x - rail), logicalSize.height},
                                                    {false, false, false, true});
            style::DrawSurface(ui, body.Snapshot(), theme.colors.body, s.Px(theme.metrics.cardRadius));
            meldra::ui::flow::LocalCursor(s.Px(theme.metrics.headingX, theme.metrics.headingY));
            meldra::ui::appearance::PushFont(ui.Runtime(), detail::UiAccess::Font(ui),
                                             s.Px(theme.metrics.titleFont));
            Text(pages[static_cast<size_t>(selectedPage)].title);
            meldra::ui::appearance::PopFont();
            meldra::ui::flow::LocalCursor(s.Px(theme.metrics.headingX, theme.metrics.descriptionY));
            meldra::ui::appearance::PushFont(ui.Runtime(), detail::UiAccess::Font(ui),
                                             s.Px(theme.metrics.smallFont));
            Text(pages[static_cast<size_t>(selectedPage)].description, true);
            meldra::ui::appearance::PopFont();
            meldra::ui::flow::LocalCursor(s.Px(theme.metrics.contentInset, theme.metrics.title));
            meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding,
                                         s.Px(theme.metrics.contentPadding, theme.metrics.contentPadding));
            meldra::Vec2 bodyAvail = meldra::ui::flow::Available();
            {
                const meldra::geometry::Size pageSize{
                    s.Lu(std::max(1.f, bodyAvail.x - s.Px(theme.metrics.contentInset))),
                    s.Lu(std::max(1.f, bodyAvail.y - s.Px(theme.metrics.contentBottom)))};
                if (options.pageScroll)
                    Scrollbar(ui, "scroll", pageSize, [&] { drawPage(ui, selectedPage); });
                else
                {
                    meldra::ui::flow::NextScroll({0, 0});
                    meldra::containers::ChildContainer page(detail::UiAccess::Containers(ui), "page",
                                                            pageSize, s, {true, false, false, false});
                    if (page)
                        drawPage(ui, selectedPage);
                }
            }
            meldra::ui::appearance::Pop();
            if (options.resizable && theme.metrics.borderWidth > 0)
            {
                const auto p = meldra::ui::flow::SurfaceOrigin();
                const auto extent = meldra::ui::flow::SurfaceSize();
                const meldra::Vec2 corner{p.x + extent.x - s.Px(4), p.y + extent.y - s.Px(4)};
                for (float length : {4.f, 8.f})
                    ui.Runtime().Painter()->AddLine(
                        {corner.x - s.Px(length), corner.y}, {corner.x, corner.y - s.Px(length)},
                        style::Color(theme.colors.muted), s.Px(theme.metrics.borderWidth));
            }
        }
        if (drawOverlays)
            drawOverlays(ui);
        DrawMessages(ui, ui.MenuBounds());
    }
}
} // namespace violet_ui
