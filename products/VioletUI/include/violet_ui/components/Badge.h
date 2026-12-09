#pragma once
#include <functional>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct BadgeOptions
{
    bool dot = false;
    bool hidden = false;
    bool showZero = false;
    int max = 99;
};
// Caller owns count. Draws the synchronous content slot once, then attaches a count/dot to its top right.
// Reserves badge overhang in the surrounding layout. Does not fetch messages or handle content actions.
void Badge(Context &ui, const char *id, int count, const std::function<void()> &content,
           const BadgeOptions &options = {});
} // namespace violet_ui
