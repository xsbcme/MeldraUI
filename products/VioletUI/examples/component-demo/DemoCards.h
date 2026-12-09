#pragma once
#include <functional>
#include <span>
#include <violet_ui/Context.h>

namespace violet_ui::example
{
// Example-only page composition; each callback draws its content once per frame.
struct DemoCard
{
    const char *id;
    const char *title;
    float height;
    std::function<void()> draw;
    bool visible = true;
    bool bodyScroll = true;
};
void Cards(Context &ui, std::span<const DemoCard> cards);
} // namespace violet_ui::example
