#pragma once
#include <functional>
#include <string_view>
namespace violet_ui
{
// Borrowed synchronous slot; content is called only while its caller-owned value is expanded.
struct CollapseItem
{
    int value;
    const char *id;
    std::string_view label;
    std::function<void()> content;
    bool disabled = false;
};
} // namespace violet_ui
