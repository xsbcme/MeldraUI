#include "Caption.h"
#include "TextLine.h"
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
void Caption(Context &ui, std::string_view text, meldra::Vec2 min, meldra::Vec2 max, meldra::Color color,
             bool centered)
{
    text = FirstLine(text);
    if (text.empty() || max.x <= min.x || max.y <= min.y)
        return;
    const float width = max.x - min.x;
    const auto line = Ellipsize(text, width);
    const auto content = line.Content();
    const auto measured = TextExtent(content);
    const meldra::Vec2 pos{min.x + (centered ? std::max(0.f, (width - measured.x) / 2) : 0),
                           min.y + (max.y - min.y - measured.y) / 2};
    auto draw = ui.Runtime().Painter();
    draw->PushClipRect(min, max, true);
    if (!content.empty())
        draw->AddText(pos, style::Color(color), content.data(), content.data() + content.size());
    draw->PopClipRect();
}
} // namespace violet_ui::widgets
