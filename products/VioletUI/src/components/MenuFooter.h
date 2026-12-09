#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui::detail
{
float MeasureMenuFooter(Context &ui, std::string_view text, float widthLU);
void DrawMenuFooter(Context &ui, std::string_view text, float widthLU, float heightLU);
} // namespace violet_ui::detail
