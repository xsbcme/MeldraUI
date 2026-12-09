#pragma once
#include "ControlSize.h"
#include <violet_ui/Context.h>
namespace violet_ui
{
ControlSize MeasureCloseButton(Context &ui);
// Icon-only, neutral at rest; uses native release/keyboard activation and disabled ownership.
bool CloseButton(Context &ui, const char *id);
} // namespace violet_ui
