#pragma once
#include <violet_ui/Context.h>
namespace violet_ui
{
struct MenuOptions;
}
namespace violet_ui::detail
{
void DrawMenuBrand(Context &ui, float widthLU, float heightLU, bool collapsed, const MenuOptions &options);
} // namespace violet_ui::detail
