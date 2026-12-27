#pragma once
#include <meldra/detail/Ui.h>
#include <string>
#include <string_view>

namespace violet_ui::widgets
{
inline meldra::Vec2 TextExtent(std::string_view text, float wrapWidth = 0)
{
    const char *begin = text.empty() ? "" : text.data();
    return meldra::ui::flow::MeasureText(begin, begin + text.size(), false, wrapWidth);
}
struct TextLine
{
    std::string_view source;
    std::string clipped;
    bool shortened = false;
    std::string_view Content() const
    {
        return shortened ? std::string_view(clipped) : source;
    }
};
// Borrow full text. A truncated line uses one reusable buffer, including all binary probes.
// Measure prefix + suffix together so fractional glyph advances round exactly as drawn.
inline TextLine Ellipsize(std::string_view text, float width)
{
    TextLine line{text};
    if (TextExtent(text).x <= width)
        return line;
    line.shortened = true;
    constexpr std::string_view dots = "...";
    if (TextExtent(dots).x > width)
        return line;
    line.clipped.reserve(text.size() + dots.size());
    std::size_t lower = 0, upper = text.size(), fitting = 0;
    while (lower < upper)
    {
        const auto probe = lower + (upper - lower + 1) / 2;
        auto length = probe;
        while (length > 0 && length < text.size() &&
               (static_cast<unsigned char>(text[length]) & 0xc0) == 0x80)
            --length;
        line.clipped.assign(text.substr(0, length));
        line.clipped.append(dots);
        if (TextExtent(line.clipped).x <= width)
        {
            lower = probe;
            fitting = length;
        }
        else
            upper = probe - 1;
    }
    line.clipped.assign(text.substr(0, fitting));
    line.clipped.append(dots);
    return line;
}
} // namespace violet_ui::widgets
