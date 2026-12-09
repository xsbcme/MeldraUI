#pragma once
#include <functional>
#include <string_view>
namespace violet_ui
{
// Synchronous content slot borrowed by Tabs for this draw only. IDs and values must be unique.
struct TabPane
{
    int value;
    const char *id;
    std::string_view label;
    std::function<void()> content;
    bool disabled = false;
};
} // namespace violet_ui
