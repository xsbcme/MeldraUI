#pragma once
#include "Context.h"
#include <functional>
#include <meldra/containers/Container.h>
#include <meldra/core/Types.h>
#include <span>
#include <string_view>
namespace slate_ui
{
struct Page
{
    const char *id;
    std::string_view title;
};
struct MenuState
{
    int selectedPage = 0;
    meldra::containers::Placement placement;
};
void DrawMenu(Context &ui, const char *id, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage);
} // namespace slate_ui
