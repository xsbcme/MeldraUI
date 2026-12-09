#include "Caption.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
namespace violet_ui::widgets
{
std::string_view FirstLine(std::string_view text)
{
    return text.substr(0, text.find_first_of("\r\n"));
}
void Caption(std::string_view text, meldra::Vec2 min, meldra::Vec2 max, meldra::Color color,
             bool centered)
{
    text = FirstLine(text);
    if (text.empty() || max.x <= min.x || max.y <= min.y)
        return;
    auto sizeOf = [](std::string_view value) {
        return value.empty() ? meldra::Vec2{}
                             : meldra::ui::flow::MeasureText(value.data(), value.data() + value.size());
    };
    const float width = max.x - min.x;
    auto measured = sizeOf(text);
    const bool shortened = measured.x > width;
    constexpr std::string_view dots = "...";
    const auto dotSize = sizeOf(dots);
    if (shortened)
    {
        size_t lower = 0, upper = text.size(), fitting = 0;
        while (lower < upper)
        {
            const auto probe = lower + (upper - lower + 1) / 2;
            auto length = probe;
            while (length > 0 && length < text.size() &&
                   (static_cast<unsigned char>(text[length]) & 0xc0) == 0x80)
                --length;
            if (sizeOf(text.substr(0, length)).x + dotSize.x <= width)
            {
                lower = probe;
                fitting = length;
            }
            else
                upper = probe - 1;
        }
        text = text.substr(0, fitting);
        measured = sizeOf(text);
        measured.x += dotSize.x;
        measured.y = std::max(measured.y, dotSize.y);
    }
    const meldra::Vec2 pos{min.x + (centered ? std::max(0.f, (width - measured.x) / 2) : 0),
                             min.y + (max.y - min.y - measured.y) / 2};
    auto draw = meldra::ui::paint::Current();
    draw->PushClipRect(min, max, true);
    if (!text.empty())
        draw->AddText(pos, style::Color(color), text.data(), text.data() + text.size());
    if (shortened)
        draw->AddText({pos.x + sizeOf(text).x, pos.y}, style::Color(color), dots.data(),
                      dots.data() + dots.size());
    draw->PopClipRect();
}
} // namespace violet_ui::widgets
