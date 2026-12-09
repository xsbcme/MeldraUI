#pragma once

namespace violet_ui
{
// Caller-owned normalized RGB and opacity. No automatic color-space conversion.
struct ColorRgba
{
    float r = 1, g = 1, b = 1, a = 1;
    bool operator==(const ColorRgba &) const = default;
};
enum class ColorLanguage
{
    Chinese,
    English
};
} // namespace violet_ui
