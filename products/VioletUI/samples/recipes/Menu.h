#pragma once
#include "CardLayouts.h"
#include "Overlays.h"
#include "Pagination.h"
#include "Settings.h"
#include "Table.h"
#include "Tabs.h"
#include <violet_ui/Menu.h>
#include <violet_ui/containers/Card.h>

namespace violet_ui_examples
{
struct MenuState
{
    violet_ui::MenuState menu;
    SettingsState settings;
    OverlayState overlays;
    PaginationState pagination;
    TabsState tabs;
    TableState table;
    CardLayoutsState cards;
};

// Change a copy outside any StyleScope; the application chooses when to apply the configuration.
inline void ConfigureAppearance(violet_ui::Context &ui)
{
    auto theme = ui.GetTheme();
    theme.palette.primary = meldra::Rgba8(135, 145, 250, 255);
    theme.spacing.md = 12;
    ui.SetTheme(theme);
}

inline void DrawMenu(violet_ui::Context &ui, MenuState &state, const meldra::display::DisplayMetrics &display)
{
    const violet_ui::Page pages[]{
        {"settings", "Settings", "Caller-owned form values", violet_ui::IconName::Settings,
         [](meldra::graphics::Canvas &canvas, const meldra::geometry::Rect &bounds, meldra::Color tint,
            bool) {
             canvas.AddCircle({bounds.x + bounds.width / 2, bounds.y + bounds.height / 2},
                              bounds.width * .35f, tint, 0, bounds.width * .08f);
         }},
        {"overlays", "Overlays", "Color popover and confirmation", violet_ui::IconName::Folder},
        {"pagination", "Pagination", "Caller-owned page and total", violet_ui::IconName::ChevronRight},
        {"tabs", "Tabs", "Fixed header with independently scrolling content", violet_ui::IconName::Menu},
        {"table", "Table", "Stable keys, custom cells and caller-owned pagination",
         violet_ui::IconName::Grid},
        {"cards", "Cards", "Natural height, aligned rows and masonry", violet_ui::IconName::Grid}};
    violet_ui::DrawMenu(
        ui, "usage-menu", pages, state.menu, display,
        [&](violet_ui::Context &context, int page) {
            if (page == 5)
            {
                DrawCardLayouts(context, state.cards);
                return;
            }
            if (page == 4)
            {
                DrawTable(context, state.table);
                return;
            }
            if (page == 3)
            {
                DrawTabs(context, state.tabs);
                return;
            }
            const auto available = context.Runtime().Draw().AvailablePx();
            const auto &scale = context.Scale();
            const meldra::Vec2 size{scale.Lu(available.x), scale.Lu(available.y)};
            violet_ui::Card(context, "page-card", pages[page].title, size, [&] {
                switch (page)
                {
                case 0:
                    DrawSettings(context, state.settings);
                    break;
                case 1:
                    DrawOverlayTriggers(context, state.overlays);
                    break;
                case 2:
                    DrawPagination(context, state.pagination);
                    break;
                }
            });
        },
        {.footerText = "VioletUI usage recipes",
         .pageScroll = false,
         .sidebarCollapsible = true,
         .brandText = "My Application",
         .brandIconSlot =
             [](meldra::graphics::Canvas &canvas, const meldra::geometry::Rect &bounds, meldra::Color tint,
                bool) {
                 canvas.AddCircle({bounds.x + bounds.width / 2, bounds.y + bounds.height / 2},
                                  bounds.width * .35f, tint, 0, bounds.width * .08f);
             }},
        [&](violet_ui::Context &context) { DrawOverlays(context, state.overlays); });
}
} // namespace violet_ui_examples
