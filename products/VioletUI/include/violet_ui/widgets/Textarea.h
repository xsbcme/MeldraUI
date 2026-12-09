#pragma once
#include "Input.h"
namespace violet_ui
{
struct TextareaOptions
{
    float height = 96; // LU; native editor owns selection, IME and scrolling.
    bool readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
};
ControlSize MeasureTextarea(Context &ui, float width, const TextareaOptions &options = {});
// Enter inserts a newline. True only when the caller's buffer actually changes.
bool Textarea(Context &ui, const char *id, std::span<char> buffer, float width,
              const TextareaOptions &options = {});
} // namespace violet_ui
