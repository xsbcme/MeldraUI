#pragma once
#include <array>
#include <violet_ui/Context.h>
namespace violet_ui::example
{
struct StyleControlsState
{
    Theme draft;
    bool initialized = false, pending = false, enabled = true, selected = true;
    float value = .65f;
    std::array<char, 128> text{"输入与自绘使用同一套主题"};
};
void DrawStyleControls(Context &ui, StyleControlsState &state);
} // namespace violet_ui::example
