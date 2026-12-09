#pragma once
#include "Icon.h"
namespace violet_ui
{
struct SpinnerOptions
{
    float size = 0, speed = 1; // LU; speed is rotations/sec, 0 pauses. No progress/business state.
    TextTone tone = TextTone::Primary;
};
ControlSize MeasureSpinner(Context &ui, const SpinnerOptions &options = {});
void Spinner(Context &ui, const SpinnerOptions &options = {});
} // namespace violet_ui
