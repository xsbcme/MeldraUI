#pragma once
#include "ControlSize.h"
#include <violet_ui/Context.h>
namespace violet_ui
{
// Pure measurement in DrawMenu/StyleScope. Allocates a full field-height hit target.
ControlSize MeasureSwitch(Context &ui);
// Owns only its hit area, track and knob. Caller owns value and accompanying label/layout.
bool Switch(Context &ui, const char *id, bool &value);
} // namespace violet_ui
