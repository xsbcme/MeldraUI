#include "detail/DisabledScope.h"
#include "detail/FieldStyle.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/IconDrawing.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <meldra/detail/Ui.h>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <violet_ui/widgets/IconButton.h>
#include <violet_ui/widgets/InputNumber.h>
namespace violet_ui
{
namespace
{
float StepWidth(Context &ui)
{
    const auto &m = style::Get(ui).metrics;
    return std::max(m.iconButtonSize, m.iconSize);
}
bool HasSteps(Context &ui, float width, const InputNumberOptions &options)
{
    return options.step > 0 && width >= StepWidth(ui) * 3;
}
// The native editor keeps text selection, undo and keyboard handling, but shares the outer skin.
class NumberFieldStyle
{
  public:
    NumberFieldStyle(bool integrated, float height) : integrated_(integrated)
    {
        if (!integrated_)
            return;
        previous_ = meldra::ui::appearance::Current();
        auto current = previous_;
        current.FrameBorderSize = 0;
        current.FrameRounding = 0;
        current.FramePadding.y = (height - meldra::ui::flow::FontSize()) / 2;
        for (auto role : {meldra::ui::FrameBg, meldra::ui::FrameBgHovered, meldra::ui::FrameBgActive})
            current.Colors[role] = {0, 0, 0, 0};
        meldra::ui::appearance::Apply(current);
    }
    ~NumberFieldStyle()
    {
        if (integrated_)
            meldra::ui::appearance::Apply(previous_);
    }
    NumberFieldStyle(const NumberFieldStyle &) = delete;
    NumberFieldStyle &operator=(const NumberFieldStyle &) = delete;

  private:
    bool integrated_;
    meldra::ui::Style previous_;
};
} // namespace
ControlSize MeasureInputNumber(Context &ui, float width, const InputNumberOptions &options)
{
    if (!std::isfinite(width) || width <= 0 || width > 100000 || !std::isfinite(options.step) ||
        options.step < 0)
        throw std::invalid_argument("Invalid InputNumber dimensions/step");
    style::FieldColor(ui, options.status);
    const float height = std::max(ui.Scale().Lu(meldra::ui::flow::FieldHeight()),
                                  HasSteps(ui, width, options) ? StepWidth(ui) : 0.f);
    return {{0, height}, {width, height}};
}
namespace
{
template <class T>
bool Number(Context &ui, const char *id, T &value, float width, const InputNumberOptions &o)
{
    constexpr bool integral = std::is_same_v<T, int>;
    const double low = o.minimum.value_or(std::numeric_limits<T>::lowest());
    const double high = o.maximum.value_or(std::numeric_limits<T>::max());
    if (!std::isfinite(width) || width <= 0 || width > 100000 || !std::isfinite(value) ||
        !std::isfinite(low) || !std::isfinite(high) || low > high || low < std::numeric_limits<T>::lowest() ||
        high > std::numeric_limits<T>::max() || !std::isfinite(o.step) || o.step < 0 ||
        o.step > std::numeric_limits<T>::max() || o.precision < 0 || o.precision > 9 ||
        (integral && (std::trunc(low) != low || std::trunc(high) != high || std::trunc(o.step) != o.step)))
        throw std::invalid_argument("Invalid InputNumber bounds, step, precision or value");
    style::FieldStateScope stateStyle(ui, o.status);
    const auto measured = MeasureInputNumber(ui, width, o).preferred;
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(o.disabled);
    detail::GroupScope group;
    const T before = value;
    const auto store = [&](double requested) {
        requested = std::clamp(requested, low, high);
        if constexpr (!integral)
        {
            const double factor = std::pow(10., o.precision);
            requested = std::clamp(std::round(requested * factor) / factor, low, high);
        }
        value = static_cast<T>(requested);
    };
    const auto &theme = style::Get(ui);
    const float side = ui.Scale().Px(StepWidth(ui));
    const bool stepping = HasSteps(ui, width, o);
    const auto min = meldra::ui::flow::Cursor();
    const auto extent = ui.Scale().Px(measured.width, measured.height);
    const meldra::Vec2 max{min.x + extent.x, min.y + extent.y};
    const float radius = ui.Scale().Px(theme.metrics.elementRadius);
    const auto border = meldra::ui::appearance::ColorWithAlpha(meldra::ui::Border);
    const auto surface = meldra::ui::Pack(meldra::ui::appearance::GetColor(meldra::ui::FrameBg));
    bool focused = false;
    const auto section = [&](meldra::Vec2 start, meldra::Vec2 end, meldra::Color color) {
        auto draw = meldra::ui::paint::Current();
        // Clip one rounded surface into adjoining parts: only the outside corners remain rounded.
        draw->PushClipRect(start, end);
        draw->AddRectFilled(min, max, style::Color(color), radius);
        draw->PopClipRect();
    };
    const auto step = [&](const char *localId, IconName icon, bool locked) {
        detail::IdScope identity(ui, localId);
        bool activated;
        widgets::Feedback feedback;
        {
            detail::DisabledScope disabled(locked);
            activated = widgets::Activate({side, extent.y}, "##button");
            feedback = widgets::LastFeedback(ui);
        }
        if (meldra::ui::interaction::Visible())
        {
            const auto start = meldra::ui::flow::ItemMin(), end = meldra::ui::flow::ItemMax();
            // A bound/read-only button dims its glyph, while the common surface stays continuous.
            section(start, end, feedback.held ? theme.colors.pressed
                                             : style::Mix(surface, theme.colors.hovered, feedback.hover));
            detail::DisabledScope disabled(locked);
            widgets::DrawIcon(ui, icon, {(start.x + end.x) / 2, (start.y + end.y) / 2},
                              ui.Scale().Px(theme.metrics.iconSize), theme.colors.text);
            focused |= feedback.focusVisible;
        }
        return activated;
    };
    bool decrease = false;
    if (stepping)
    {
        decrease = step("decrease", IconName::Minus, o.readOnly || value <= low);
        meldra::ui::flow::Inline(0, 0);
        section({min.x + side, min.y}, {max.x - side, max.y}, surface);
    }
    char buffer[96];
    if constexpr (integral)
        std::snprintf(buffer, sizeof(buffer), "%d", value);
    else
        std::snprintf(buffer, sizeof(buffer), "%.*f", o.precision, static_cast<double>(value));
    {
        NumberFieldStyle integrated(stepping, extent.y);
        widgets::FieldStyleScope fieldStyle(ui);
        meldra::ui::flow::NextWidth(stepping ? extent.x - 2 * side : extent.x);
        const auto flags =
            (integral ? meldra::ui::interaction::Decimal : meldra::ui::interaction::Scientific) |
            (o.commitOnEnter ? meldra::ui::interaction::SubmitOnEnter : 0) |
            (o.readOnly ? meldra::ui::interaction::ReadOnly : 0);
        if (meldra::ui::interaction::Edit("##input", buffer, sizeof(buffer), flags) && !o.readOnly)
        {
            std::string_view text(buffer);
            if (text.starts_with('+'))
                text.remove_prefix(1);
            using Parsed = std::conditional_t<integral, int, double>;
            Parsed parsed{};
            const auto result = std::from_chars(text.data(), text.data() + text.size(), parsed);
            if (result.ec == std::errc{} && result.ptr == text.data() + text.size() && std::isfinite(parsed))
                store(static_cast<double>(parsed));
        }
        if (stepping)
            focused |= meldra::ui::interaction::Visible() &&
                       meldra::ui::session::AppFocused(ui.Runtime()) &&
                       (meldra::ui::interaction::Active() ||
                        meldra::ui::interaction::FocusVisible(ui.Runtime()));
        else
            fieldStyle.DrawFocus();
    }
    if (stepping)
    {
        if (decrease)
            store(static_cast<double>(value) - o.step);
        meldra::ui::flow::Inline(0, 0);
        if (step("increase", IconName::Plus, o.readOnly || value >= high))
            store(static_cast<double>(value) + o.step);
        auto draw = meldra::ui::paint::Current();
        const float thickness = ui.Scale().Px(theme.metrics.borderWidth), inset = thickness / 2;
        if (thickness > 0)
        {
            draw->AddRect({min.x + inset, min.y + inset}, {max.x - inset, max.y - inset}, border, radius,
                          thickness);
            for (float x : {min.x + side, max.x - side})
                draw->AddLine({x, min.y + inset}, {x, max.y - inset}, border, thickness);
        }
        if (focused)
            widgets::FocusOutline(ui, min, max, radius);
    }
    return value != before;
}
} // namespace
bool InputNumber(Context &ui, const char *id, int &value, float width)
{
    return Number(ui, id, value, width, {});
}
bool InputNumber(Context &ui, const char *id, float &value, float width)
{
    return Number(ui, id, value, width, {});
}
bool InputNumber(Context &ui, const char *id, int &value, float width, const InputNumberOptions &options)
{
    return Number(ui, id, value, width, options);
}
bool InputNumber(Context &ui, const char *id, float &value, float width, const InputNumberOptions &options)
{
    return Number(ui, id, value, width, options);
}
} // namespace violet_ui
