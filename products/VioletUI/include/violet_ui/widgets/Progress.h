#pragma once
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class ProgressStatus
{
    Normal,
    Success,
    Warning,
    Error
};
struct ProgressOptions
{
    ProgressStatus status = ProgressStatus::Normal;
    bool showValue = true;
};
// Noninteractive display. Finite fraction is clamped to [0,1]; width is LU, 0 fills available content.
void Progress(Context &ui, const char *id, float fraction, float width = 0,
              const ProgressOptions &options = {});
} // namespace violet_ui
