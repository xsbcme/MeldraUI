#include "style/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/containers/Scrollbar.h>
#include <meldra/detail/Ui.h>
#include <meldra/layout/BoxModel.h>
#include <slate_ui/containers/Card.h>
namespace slate_ui
{
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &body)
{
    if (!body || !std::isfinite(sizeLU.x) || !std::isfinite(sizeLU.y) || sizeLU.x <= 0 || sizeLU.y <= 0)
        throw std::invalid_argument("Invalid SlateUI Card");
    detail::IdScope key(ui, id);
    const auto &s = ui.Scale();
    const auto &t = ui.GetTheme();
    const meldra::layout::BoxModel model{.padding = meldra::layout::Insets::Uniform(t.padding)};
    meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding,
                                   s.Px(model.padding.left, model.padding.top));
    struct PaddingScope
    {
        ~PaddingScope()
        {
            meldra::ui::appearance::Pop();
        }
    } padding;
    meldra::ui::flow::NextScroll({0, 0});
    meldra::containers::ChildContainer card(detail::UiAccess::Containers(ui), "card", {sizeLU.x, sizeLU.y},
                                              {true, false, false, false});
    if (!card)
        return;
    const auto p = meldra::ui::flow::SurfaceOrigin();
    auto draw = meldra::ui::paint::Current();
    draw->AddRectFilled(p, {p.x + s.Px(sizeLU.x), p.y + s.Px(sizeLU.y)}, detail::Color(t.palette.surface),
                        s.Px(t.radius));
    const auto extent = card.Snapshot().geometry.size;
    const auto boxes = meldra::layout::ResolveBox({0, 0, extent.width, extent.height}, model);
    if (!title.empty())
    {
        meldra::ui::flow::Text(title.data(), title.data() + title.size());
        meldra::ui::flow::Separator();
    }
    const float available =
        boxes.content.y + boxes.content.height - s.Lu(meldra::ui::flow::Cursor().y - p.y);
    if (s.Px(available) < 4 || s.Px(boxes.content.width) < 4)
        return;
    meldra::containers::ScrollbarOptions scroll;
    scroll.thumbColor = t.palette.accent;
    meldra::containers::Scrollbar(detail::UiAccess::Containers(ui), "body",
                                    {boxes.content.width, available}, s, body, scroll);
}
} // namespace slate_ui
