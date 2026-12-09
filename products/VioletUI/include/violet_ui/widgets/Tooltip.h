#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct TooltipOptions
{
    bool disabled = false;
    float maxWidth = 280; // LU, further constrained to the current viewport.
    bool instant = false; // Default uses the engine's stationary/short-delay tooltip policy.
};
// Call immediately after the trigger item. Plain text only; never takes focus or submits a trigger.
// Native hover/navigation ownership, including disabled triggers. Returns whether a tooltip was shown.
bool Tooltip(Context &ui, const char *id, std::string_view content, const TooltipOptions &options = {});
} // namespace violet_ui
