#pragma once
#include <violet_ui/widgets/ColorPicker.h>
namespace violet_ui::widgets
{
struct Hsv
{
    float hue = 0, saturation = 0, value = 0;
};
inline Hsv ToHsv(ColorRgba color, Hsv previous)
{
    const float high = std::max({color.r, color.g, color.b});
    const float low = std::min({color.r, color.g, color.b});
    const float delta = high - low;
    Hsv result{previous.hue, high > 0 ? delta / high : previous.saturation, high};
    if (delta > 0)
    {
        float sector = high == color.r   ? (color.g - color.b) / delta
                       : high == color.g ? (color.b - color.r) / delta + 2
                                         : (color.r - color.g) / delta + 4;
        result.hue = sector / 6;
        if (result.hue < 0)
            result.hue += 1;
    }
    return result;
}
inline ColorRgba ToRgb(Hsv color, float alpha = 1)
{
    const float h = (color.hue - std::floor(color.hue)) * 6;
    const float c = color.value * color.saturation;
    const float x = c * (1 - std::abs(std::fmod(h, 2.f) - 1));
    const float m = color.value - c;
    ColorRgba result;
    switch (static_cast<int>(h))
    {
    case 0:
        result = {c, x, 0, alpha};
        break;
    case 1:
        result = {x, c, 0, alpha};
        break;
    case 2:
        result = {0, c, x, alpha};
        break;
    case 3:
        result = {0, x, c, alpha};
        break;
    case 4:
        result = {x, 0, c, alpha};
        break;
    default:
        result = {c, 0, x, alpha};
        break;
    }
    result.r += m;
    result.g += m;
    result.b += m;
    return result;
}
} // namespace violet_ui::widgets
