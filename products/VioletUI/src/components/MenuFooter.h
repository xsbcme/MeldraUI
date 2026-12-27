#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui::detail
{
float MeasureMenuFooter(Context &ui, std::string_view text, float widthLU, bool compact = false);
void DrawMenuFooter(Context &ui, std::string_view text, float widthLU, float heightLU, bool compact = false);
} // namespace violet_ui::detail
