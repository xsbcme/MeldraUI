#pragma once
#include "state/ContextState.h"
#include <meldra/detail/Ui.h>
#include <violet_ui/components/Message.h>
namespace violet_ui::detail
{
// Pixel geometry and final color are supplied by Message; no layout, input or queue ownership.
void DrawMessageIcon(meldra::graphics::Canvas &, MessageType, meldra::Vec2 center, float size,
                     meldra::Color color, float stroke);
} // namespace violet_ui::detail
