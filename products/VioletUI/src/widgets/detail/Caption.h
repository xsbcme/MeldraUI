#pragma once
#include "state/ContextState.h"
#include <meldra/detail/Ui.h>
#include <string_view>
namespace violet_ui::widgets
{
std::string_view FirstLine(std::string_view text);
// Product-private single-line text: UTF-8 ellipsis and clipping, no submitted item.
void Caption(Context &ui, std::string_view text, meldra::Vec2 min, meldra::Vec2 max, meldra::Color color,
             bool centered = true);
} // namespace violet_ui::widgets
