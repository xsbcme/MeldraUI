#include "IconDrawing.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
namespace violet_ui::widgets
{
void ValidateIcon(IconName name)
{
    if (name < IconName::Close || name > IconName::Palette)
        throw std::invalid_argument("Invalid icon name");
}
meldra::Color ToneColor(Context &ui, TextTone tone)
{
    const auto &c = style::Get(ui).colors;
    switch (tone)
    {
    case TextTone::Normal:
        return c.text;
    case TextTone::Muted:
        return c.muted;
    case TextTone::Primary:
        return c.accent;
    case TextTone::Success:
        return c.success;
    case TextTone::Warning:
        return c.warning;
    case TextTone::Danger:
        return c.error;
    }
    throw std::invalid_argument("Invalid icon tone");
}
void DrawIcon(Context &ui, IconName name, meldra::Vec2 p, float sizePx, meldra::Color color)
{
    ValidateIcon(name);
    auto draw = meldra::ui::paint::Current();
    const float stroke = ui.Scale().Px(style::Get(ui).metrics.iconWidth);
    if (stroke == 0 || sizePx <= 0)
        return;
    const float u = sizePx / 24;
    const auto c = style::Color(color);
    const auto point = [&](float x, float y) { return meldra::Vec2{p.x + x * u, p.y + y * u}; };
    const auto line = [&](float x, float y, float a, float b) {
        draw->AddLine(point(x, y), point(a, b), c, stroke);
    };
    const auto circle = [&](float x, float y, float radius) {
        draw->AddCircle(point(x, y), radius * u, c, 0, stroke);
    };
    switch (name)
    {
    case IconName::Close:
    case IconName::Error:
        if (name == IconName::Error)
            circle(0, 0, 10);
        line(-5, -5, 5, 5);
        line(5, -5, -5, 5);
        break;
    case IconName::Check:
        line(-7, 0, -2, 5);
        line(-2, 5, 8, -6);
        break;
    case IconName::ChevronDown:
        line(-6, -3, 0, 3);
        line(0, 3, 6, -3);
        break;
    case IconName::ChevronLeft:
        line(3, -6, -3, 0);
        line(-3, 0, 3, 6);
        break;
    case IconName::ChevronRight:
        line(-3, -6, 3, 0);
        line(3, 0, -3, 6);
        break;
    case IconName::Search:
        circle(-2, -2, 6);
        line(3, 3, 9, 9);
        break;
    case IconName::Plus:
        line(0, -7, 0, 7);
        [[fallthrough]];
    case IconName::Minus:
        line(-7, 0, 7, 0);
        break;
    case IconName::Info:
        circle(0, 0, 10);
        line(0, -1, 0, 6);
        circle(0, -5, .7f);
        break;
    case IconName::Warning:
        line(0, -10, -10, 8);
        line(-10, 8, 10, 8);
        line(10, 8, 0, -10);
        line(0, -4, 0, 2);
        circle(0, 5, .7f);
        break;
    case IconName::Refresh:
        draw->PathArcTo(p, 8 * u, .3f, 5.5f, 24);
        draw->PathStroke(c, 0, stroke);
        line(6, -7, 6, -1);
        line(6, -1, 0, -1);
        break;
    case IconName::Settings:
        circle(0, 0, 6);
        circle(0, 0, 2);
        for (int i = 0; i < 8; ++i)
        {
            float a = i * 6.2831853f / 8;
            line(std::cos(a) * 7, std::sin(a) * 7, std::cos(a) * 10, std::sin(a) * 10);
        }
        break;
    case IconName::Folder:
        line(-10, -5, -10, 8);
        line(-10, 8, 10, 8);
        line(10, 8, 10, -5);
        line(10, -5, 0, -5);
        line(0, -5, -3, -8);
        line(-3, -8, -10, -8);
        line(-10, -8, -10, -5);
        break;
    case IconName::Grid:
        for (float x : {-9.f, 2.f})
            for (float y : {-9.f, 2.f})
                draw->AddRect(point(x, y), point(x + 7, y + 7), c, 0, stroke);
        break;
    case IconName::Menu:
        for (float y : {-6.f, 0.f, 6.f})
            line(-9, y, 9, y);
        break;
    case IconName::User:
        circle(0, -4, 4);
        draw->PathArcTo(point(0, 9), 8 * u, 3.1415926f, 6.2831853f, 16);
        draw->PathStroke(c, 0, stroke);
        break;
    case IconName::Sliders:
        for (int i = 0; i < 3; ++i)
        {
            float y = (i - 1) * 7.f;
            line(-9, y, 9, y);
            circle(i == 1 ? 4.f : -4.f, y, 2);
        }
        break;
    case IconName::Palette:
        circle(-4, -4, 6);
        circle(4, -1, 6);
        circle(-1, 5, 6);
        break;
    }
}
} // namespace violet_ui::widgets
