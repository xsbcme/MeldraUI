#pragma once
#include "state/ContextState.h"
#include <violet_ui/widgets/Spinner.h>
namespace violet_ui::widgets
{
void DrawSpinner(Context &ui, meldra::graphics::Canvas &draw, meldra::Vec2 center, float sizePx,
                 const SpinnerOptions &options);
} // namespace violet_ui::widgets
