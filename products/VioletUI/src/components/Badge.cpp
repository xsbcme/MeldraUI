#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <string>
#include <violet_ui/components/Badge.h>
namespace violet_ui
{
void Badge(Context &ui, const char *id, int count, const std::function<void()> &content,
           const BadgeOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!content || count < 0 || options.max <= 0)
        throw std::invalid_argument("Badge requires a content slot, nonnegative count and positive maximum");
    detail::IdScope identity(ui, id);
    detail::GroupScope outer;
    const auto &s = ui.Scale();
    const bool visible = !options.hidden && (count > 0 || options.showZero);
    const auto text = count > options.max ? std::to_string(options.max) + "+" : std::to_string(count);
    const float height =
        visible
            ? (options.dot ? s.Px(theme.metrics.badgeDot)
                           : std::max(s.Px(theme.metrics.badgeHeight),
                                      meldra::ui::flow::FontSize() + s.Px(2 * theme.metrics.badgePaddingY)))
            : 0;
    const float width = !visible      ? 0
                        : options.dot ? height
                                      : std::max(height, meldra::ui::flow::MeasureText(text.c_str()).x +
                                                             s.Px(2 * theme.metrics.badgePaddingX));
    const auto origin = meldra::ui::flow::Cursor();
    meldra::ui::flow::Cursor({origin.x, origin.y + height / 2});
    {
        detail::GroupScope slot;
        content();
    }
    const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
    if (visible && meldra::ui::interaction::Visible())
    {
        const meldra::Vec2 badgeMin{b.x - width / 2, a.y - height / 2};
        const meldra::Vec2 badgeMax{badgeMin.x + width, badgeMin.y + height};
        meldra::ui::paint::Current()->AddRectFilled(badgeMin, badgeMax, style::Color(theme.colors.accent),
                                                      height / 2);
        if (!options.dot)
            widgets::Caption(text, badgeMin, badgeMax, theme.colors.onPrimary);
    }
    meldra::ui::flow::Cursor(origin);
    meldra::ui::flow::Reserve({b.x - origin.x + width / 2, b.y - origin.y});
}
} // namespace violet_ui
