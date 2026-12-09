#pragma once
#include "Settings.h"
#include <slate_ui/Menu.h>
#include <slate_ui/containers/Card.h>

namespace slate_ui_examples
{
struct MenuState
{
    slate_ui::MenuState menu;
    SettingsState settings;
};

inline void ConfigureAppearance(slate_ui::Context &ui)
{
    auto theme = ui.GetTheme();
    theme.palette.accent = meldra::Rgba8(20, 125, 145, 255);
    theme.radius = 3;
    ui.SetTheme(theme); // Outside an active StyleScope.
}

inline void DrawMenu(slate_ui::Context &ui, MenuState &state,
                     const meldra::display::DisplayMetrics &display)
{
    constexpr slate_ui::Page pages[]{{"settings", "Settings"}};
    slate_ui::DrawMenu(ui, "usage-menu", pages, state.menu, display,
        [&](slate_ui::Context &context, int) {
            const auto sizePx = context.Runtime().Draw().AvailablePx();
            const auto &scale = context.Scale();
            slate_ui::Card(context, "settings-card", "Settings",
                {scale.Lu(sizePx.x), scale.Lu(sizePx.y)},
                [&] { DrawSettings(context, state.settings); });
        });
}
} // namespace slate_ui_examples
