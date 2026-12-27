#pragma once
#include <violet_ui/Menu.h>

namespace violet_ui::detail
{
// Product-private composition; page identity and selection remain owned by the caller.
void DrawMenuNavigation(Context &ui, std::span<const Page> pages, int &selectedPage, float widthLU,
                        float heightLU, bool collapsed);
float MeasureMenuToggle(Context &ui);
void DrawMenuToggle(Context &ui, float widthLU, float heightLU, bool collapsed, MenuState &state,
                    const MenuOptions &options);
} // namespace violet_ui::detail
