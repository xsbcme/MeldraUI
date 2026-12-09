#pragma once
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
// Inside DrawMenu/StyleScope. Native continuous drag/navigation, no input popup. True on changes.
// LU width; minimum 40. Numeric badge is omitted below 100 LU to preserve an operable track.
ControlSize MeasureSlider(Context &ui);
bool Slider(Context &ui, const char *id, int &value, int min, int max, float width);
bool Slider(Context &ui, const char *id, float &value, float min, float max, float width);
} // namespace violet_ui
