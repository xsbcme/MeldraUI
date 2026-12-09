#include "detail/Caption.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <type_traits>
#include <violet_ui/widgets/Slider.h>
namespace violet_ui
{
namespace
{
class SliderInteractionStyle
{
  public:
    explicit SliderInteractionStyle(Context &ui)
    {
        const auto &theme = style::Get(ui);
        for (auto c : {meldra::ui::ColorRole::FrameBg, meldra::ui::ColorRole::FrameBgHovered,
                       meldra::ui::ColorRole::FrameBgActive, meldra::ui::ColorRole::SliderGrab,
                       meldra::ui::ColorRole::SliderGrabActive, meldra::ui::ColorRole::Text,
                       meldra::ui::ColorRole::Border, meldra::ui::ColorRole::NavCursor})
            meldra::ui::appearance::PushColor(c, meldra::ui::Vec4(0, 0, 0, 0));
        meldra::ui::appearance::Push(meldra::ui::Metric::GrabMinSize,
                                       ui.Scale().Px(theme.metrics.sliderGrab));
        auto padding = meldra::ui::appearance::Current().FramePadding;
        padding.y = (ui.Scale().Px(MeasureSlider(ui).preferred.height) - meldra::ui::flow::FontSize()) / 2;
        meldra::ui::appearance::Push(meldra::ui::Metric::FramePadding, padding);
    }
    ~SliderInteractionStyle()
    {
        meldra::ui::appearance::Pop(2);
        meldra::ui::appearance::PopColor(8);
    }
    SliderInteractionStyle(const SliderInteractionStyle &) = delete;
    SliderInteractionStyle &operator=(const SliderInteractionStyle &) = delete;
};
template <class T> void Number(char (&text)[64], T value)
{
    if constexpr (std::is_integral_v<T>)
        std::snprintf(text, sizeof(text), "%lld", static_cast<long long>(value));
    else
        std::snprintf(text, sizeof(text), "%.2f", static_cast<double>(value));
}
template <class T> bool DrawSlider(Context &ui, const char *id, T &value, T minValue, T maxValue, float width)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(width) || width <= 0)
        throw std::invalid_argument("Slider width must be finite and positive");
    detail::IdScope identity(ui, id);
    detail::GroupScope group;
    const auto &s = ui.Scale();
    width = std::max(width, MeasureSlider(ui).minimum.width);
    char low[64], high[64], number[64];
    Number(low, minValue);
    Number(high, maxValue);
    Number(number, value);
    const float naturalBadge =
        std::max({meldra::ui::flow::MeasureText(low).x, meldra::ui::flow::MeasureText(high).x,
                  meldra::ui::flow::MeasureText(number).x}) +
        s.Px(2 * theme.metrics.horizontalPadding);
    const bool showValue = width >= theme.metrics.sliderValueBreakpoint;
    const float badgeWidth = showValue ? std::min(naturalBadge, s.Px(width * 0.4f)) : 0;
    const float gap = showValue ? s.Px(theme.metrics.sliderValueGap) : 0;
    meldra::ui::flow::NextWidth(s.Px(width) - badgeWidth - gap);
    meldra::ui::interaction::SliderResult interaction;
    {
        SliderInteractionStyle native(ui);
        // Widen native arithmetic so the full public int/float ranges cannot overflow internally.
        interaction = meldra::ui::interaction::Slider("##slider", value, minValue, maxValue);
    }
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const bool visible = meldra::ui::interaction::Visible(), active = meldra::ui::interaction::Active(),
               focusVisible = meldra::ui::interaction::FocusVisible(ui.Runtime());
    const float hovered = detail::UiAccess::Animate(ui, meldra::ui::flow::Id("hover"),
                                                    meldra::ui::interaction::Hovered() ? 1.f : 0.f);
    if (visible)
    {
        const float left = interaction.start, right = interaction.end;
        const double range = static_cast<double>(maxValue) - static_cast<double>(minValue);
        const float fraction =
            static_cast<float>(std::clamp((static_cast<double>(value) - minValue) / range, 0., 1.));
        const float x = left + (right - left) * fraction, y = (min.y + max.y) / 2;
        auto draw = meldra::ui::paint::Current();
        const float track = s.Px(theme.metrics.sliderTrack);
        draw->AddRectFilled({left, y - track / 2}, {right, y + track / 2}, style::Color(theme.colors.border),
                            track / 2);
        if (fraction > 0)
            draw->AddRectFilled({left, y - track / 2}, {x, y + track / 2}, style::Color(theme.colors.accent),
                                track / 2);
        const float radius = s.Px(theme.metrics.sliderThumb);
        if (hovered > 0.01f || active)
            draw->AddCircleFilled(
                {x, y}, radius + s.Px(theme.metrics.focusWidth * (active ? 2.f : 1.5f)),
                style::Color(style::Mix(theme.colors.element,
                                        active ? theme.colors.pressed : theme.colors.hovered,
                                        active ? 1.f : hovered)));
        draw->AddCircleFilled({x, y}, radius, style::Color(theme.colors.accent));
        draw->AddCircleFilled({x, y}, std::max(0.f, radius - s.Px(theme.metrics.borderWidth * 2)),
                              style::Color(theme.colors.knob));
        if (focusVisible)
            widgets::FocusOutline(ui, min, max, s.Px(theme.metrics.sliderRadius));
    }
    if (showValue)
    {
        meldra::ui::flow::Inline(0, gap);
        meldra::ui::flow::Reserve({badgeWidth, max.y - min.y});
        if (meldra::ui::interaction::Visible())
        {
            Number(number, value);
            const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
            meldra::ui::paint::Current()->AddRectFilled(a, b, style::Color(theme.colors.element),
                                                          s.Px(theme.metrics.sliderRadius));
            widgets::Caption(number, {a.x + s.Px(theme.metrics.sliderValuePadding), a.y},
                             {b.x - s.Px(theme.metrics.sliderValuePadding), b.y}, theme.colors.text);
        }
    }
    return interaction.changed;
}
} // namespace
ControlSize MeasureSlider(Context &ui)
{
    const auto &theme = style::Get(ui);
    const float height = std::max({theme.metrics.control, theme.metrics.sliderThumb * 2,
                                   ui.Scale().Lu(meldra::ui::flow::FieldHeight())});
    return {{theme.metrics.sliderMinimumWidth, height}, {theme.metrics.sliderPreferredWidth, height}};
}
bool Slider(Context &ui, const char *id, float &value, float min, float max, float width)
{
    if (!(max > min) || !std::isfinite(min) || !std::isfinite(max) || !std::isfinite(value))
        throw std::invalid_argument("Slider needs a finite increasing range and value");
    double nativeValue = value;
    const bool changed =
        DrawSlider(ui, id, nativeValue, static_cast<double>(min), static_cast<double>(max), width);
    const float before = value;
    if (changed)
        value = static_cast<float>(nativeValue);
    return value != before;
}
bool Slider(Context &ui, const char *id, int &value, int min, int max, float width)
{
    if (!(max > min))
        throw std::invalid_argument("Slider range must increase");
    std::int64_t nativeValue = value;
    const bool changed = DrawSlider(ui, id, nativeValue, static_cast<std::int64_t>(min),
                                    static_cast<std::int64_t>(max), width);
    if (changed)
        value = static_cast<int>(nativeValue);
    return changed;
}
} // namespace violet_ui
