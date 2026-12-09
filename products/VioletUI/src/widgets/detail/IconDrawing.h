#pragma once
#include "state/ContextState.h"
#include <violet_ui/widgets/Icon.h>
namespace violet_ui::widgets
{
void ValidateIcon(IconName name);
meldra::Color ToneColor(Context &ui, TextTone tone);
// color has no host alpha; the helper applies it once and follows the current window clip.
void DrawIcon(Context &ui, IconName name, meldra::Vec2 center, float sizePx, meldra::Color color);
} // namespace violet_ui::widgets
