#pragma once
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <violet_ui/widgets/ColorRgba.h>

namespace violet_ui::widgets
{
inline void ValidateColor(const ColorRgba &value)
{
    for (float c : {value.r, value.g, value.b, value.a})
        if (!std::isfinite(c) || c < 0 || c > 1)
            throw std::invalid_argument("Color components must be finite and in 0..1");
}
inline void ValidateColorLanguage(ColorLanguage language)
{
    if (language != ColorLanguage::Chinese && language != ColorLanguage::English)
        throw std::invalid_argument("Invalid color language");
}
inline int ColorByte(float value)
{
    return static_cast<int>(std::lround(value * 255));
}
inline std::string ColorHex(const ColorRgba &value)
{
    char text[10];
    std::snprintf(text, sizeof(text), "#%02X%02X%02X", ColorByte(value.r), ColorByte(value.g),
                  ColorByte(value.b));
    return text;
}
inline std::string ColorOpacity(const ColorRgba &value)
{
    return std::to_string(static_cast<int>(std::lround(value.a * 100))) + "%";
}
// Parse to a copy: failure cannot partially modify caller data. RGB edits preserve exact alpha.
inline bool ParseColorHex(std::string_view text, bool alpha, ColorRgba &value)
{
    if (text.empty() || text.front() != '#' || (text.size() != 7 && (text.size() != 9 || !alpha)))
        return false;
    auto result = value;
    std::array<float *, 4> channels{&result.r, &result.g, &result.b, &result.a};
    for (size_t i = 0; i < (text.size() - 1) / 2; ++i)
    {
        const auto begin = text.data() + 1 + i * 2;
        unsigned byte = 0;
        const auto parsed = std::from_chars(begin, begin + 2, byte, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != begin + 2)
            return false;
        *channels[i] = byte / 255.f;
    }
    value = result;
    return true;
}
inline bool ParseColorByte(std::string_view text, float &value)
{
    int byte = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), byte);
    if (text.empty() || parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || byte < 0 ||
        byte > 255)
        return false;
    value = byte / 255.f;
    return true;
}
} // namespace violet_ui::widgets
