#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class TagTone
{
    Neutral,
    Primary,
    Success,
    Warning,
    Danger
};
struct TagOptions
{
    TagTone tone = TagTone::Neutral;
};
// Read-only status text. Natural single-line width, clipped to available content; no close action.
void Tag(Context &ui, const char *id, std::string_view label, const TagOptions &options = {});
} // namespace violet_ui
