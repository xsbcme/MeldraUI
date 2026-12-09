#pragma once
#include "state/ContextState.h"
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui::detail
{
enum class PaginationGlyph
{
    None,
    Previous,
    Next,
    Backward,
    Forward,
    Down
};
bool PaginationButton(Context &ui, const char *id, std::string_view label, PaginationGlyph glyph,
                      bool selected, bool background, meldra::Vec2 sizePx);
} // namespace violet_ui::detail
