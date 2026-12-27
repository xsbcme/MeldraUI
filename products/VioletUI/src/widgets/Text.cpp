#include "detail/Caption.h"
#include "detail/TextLine.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <string>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
namespace
{
class TextFontScope
{
  public:
    TextFontScope(Context &ui, TextSize size) : active_(size != TextSize::Inherit)
    {
        if (!active_)
            return;
        const auto &m = style::Get(ui).metrics;
        float value;
        switch (size)
        {
        case TextSize::Body:
            value = m.font;
            break;
        case TextSize::Small:
            value = m.smallFont;
            break;
        case TextSize::Title:
            value = m.titleFont;
            break;
        case TextSize::Brand:
            value = m.brandFont;
            break;
        default:
            throw std::invalid_argument("Invalid text size");
        }
        meldra::ui::appearance::PushFont(ui.Runtime(), detail::UiAccess::Font(ui), ui.Scale().Px(value));
    }
    ~TextFontScope()
    {
        if (active_)
            meldra::ui::appearance::PopFont();
    }
    TextFontScope(const TextFontScope &) = delete;
    TextFontScope &operator=(const TextFontScope &) = delete;

  private:
    bool active_;
};
struct TextRun
{
    widgets::TextLine line;
    meldra::Vec2 size;
    float wrapWidth = 0;
};
float TextWidthPx(Context &ui, const TextOptions &options)
{
    if (options.widthMode != TextWidthMode::Auto && options.widthMode != TextWidthMode::Fixed)
        throw std::invalid_argument("Invalid text width mode");
    if (options.align != TextAlign::Left && options.align != TextAlign::Center &&
        options.align != TextAlign::Right)
        throw std::invalid_argument("Invalid text alignment");
    const float width = ui.Scale().Px(options.width);
    if (!std::isfinite(width) || options.width < 0)
        throw std::invalid_argument("Text width must be finite and nonnegative");
    return width;
}
TextRun LayoutText(std::string_view text, TextLayout layout, float width, bool bounded)
{
    if (layout == TextLayout::SingleLine || layout == TextLayout::Ellipsis)
        text = widgets::FirstLine(text);
    TextRun run;
    run.line =
        bounded && layout == TextLayout::Ellipsis ? widgets::Ellipsize(text, width) : widgets::TextLine{text};
    if (bounded && layout == TextLayout::Wrap && width > 0)
        run.wrapWidth = width;
    run.size = widgets::TextExtent(run.line.Content(), run.wrapWidth);
    if (bounded)
        run.size.x = width;
    // No horizontal space still reserves one readable line, without submitting invisible glyphs.
    if (bounded && width == 0)
        run.size.y = meldra::ui::flow::TextHeight();
    return run;
}
meldra::Color TextColor(Context &ui, TextTone tone)
{
    const auto &theme = style::Get(ui);
    switch (tone)
    {
    case TextTone::Muted:
        return theme.colors.muted;
    case TextTone::Primary:
        return theme.colors.accent;
    case TextTone::Success:
        return theme.colors.success;
    case TextTone::Warning:
        return theme.colors.warning;
    case TextTone::Danger:
        return theme.colors.error;
    default:
        return theme.colors.text;
    }
}
} // namespace
ControlSize MeasureText(Context &ui, std::string_view text, const TextOptions &options)
{
    TextFontScope font(ui, options.size);
    const auto run = LayoutText(text, options.layout, TextWidthPx(ui, options),
                                options.widthMode == TextWidthMode::Fixed || options.width > 0);
    return {{0, ui.Scale().Lu(meldra::ui::flow::TextHeight())},
            {ui.Scale().Lu(run.size.x), ui.Scale().Lu(run.size.y)}};
}
void Text(Context &ui, std::string_view text, const TextOptions &options)
{
    TextFontScope font(ui, options.size);
    float width = TextWidthPx(ui, options);
    const bool bounded = options.widthMode == TextWidthMode::Fixed || options.width > 0 ||
                         options.layout != TextLayout::Natural;
    if (options.widthMode == TextWidthMode::Auto && options.width == 0 && bounded)
        width = std::max(0.f, meldra::ui::flow::Available().x);
    const auto run = LayoutText(text, options.layout, width, bounded);
    const auto content = run.line.Content();
    meldra::ui::flow::Reserve(run.size);
    if (!meldra::ui::interaction::Visible() || content.empty() || run.size.x <= 0)
        return;
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    auto draw = ui.Runtime().Painter();
    draw->PushClipRect(min, max, true);
    const auto color = style::Color(TextColor(ui, options.tone));
    const float fontSize = meldra::ui::flow::FontSize();
    if (options.align == TextAlign::Left)
        draw->AddText(meldra::FontHandle{}, fontSize, min, color, content.data(),
                      content.data() + content.size(), run.wrapWidth);
    else
    {
        float y = min.y;
        for (const auto line : meldra::ui::flow::TextLines(content, run.wrapWidth))
        {
            const float lineWidth = widgets::TextExtent(line).x;
            const float offset =
                std::max(0.f, run.size.x - lineWidth) * (options.align == TextAlign::Center ? .5f : 1.f);
            draw->AddText(meldra::FontHandle{}, fontSize, {min.x + offset, y}, color, line.data(),
                          line.data() + line.size());
            y += meldra::ui::flow::TextHeight();
        }
    }
    draw->PopClipRect();
}
void Text(std::string_view text, bool muted)
{
    if (muted)
        meldra::ui::appearance::PushColor(
            meldra::ui::ColorRole::Text,
            meldra::ui::appearance::GetColor(meldra::ui::ColorRole::TextDisabled));
    const char *begin = text.empty() ? "" : text.data();
    meldra::ui::flow::Text(begin, begin + text.size());
    if (muted)
        meldra::ui::appearance::PopColor();
}
} // namespace violet_ui
