#include "MenuBrand.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/Layout.h>
namespace violet_ui::detail
{
void DrawMenuBrand(Context &ui, float widthLU, float heightLU)
{
    const auto &theme = style::Get(ui);
    const auto &s = ui.Scale();
    const float inset = theme.metrics.horizontalPadding;
    const float size = std::max(0.f, std::min({theme.metrics.brandSize, widthLU - 2 * inset, heightLU}));
    if (size <= 0)
        return;
    using namespace meldra::layout;
    Node row;
    row.kind = Kind::Row;
    row.spec.justify = Justify::Center;
    Node mark;
    mark.preferred = {size, size};
    mark.spec.width.shrink = 0;
    row.children.push_back(mark);
    Arrange(row, {0, 0, widthLU, size});
    DrawLayout(ui, row, [&](size_t, const Rect &, meldra::Vec2 extent) {
        const auto p = meldra::ui::flow::Cursor();
        auto canvas = meldra::ui::paint::Current();
        const auto point = [&](float x, float y) {
            return meldra::Vec2{p.x + extent.x * x, p.y + extent.y * y};
        };
        const float stroke = std::min(s.Px(theme.metrics.iconWidth), extent.x * .1f);
        if (stroke > 0)
        {
            canvas->AddLine(point(.16f, .16f), point(.5f, .84f), style::Color(theme.colors.muted), stroke);
            canvas->AddLine(point(.5f, .84f), point(.84f, .16f), style::Color(theme.colors.accent), stroke);
        }
        meldra::ui::flow::Reserve(extent);
    });
}
} // namespace violet_ui::detail
