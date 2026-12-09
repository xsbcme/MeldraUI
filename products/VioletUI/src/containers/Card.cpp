#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <meldra/layout/Layout.h>
#include <stdexcept>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Divider.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
namespace
{
class PaddingScope
{
  public:
    explicit PaddingScope(meldra::Vec2 padding)
    {
        meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, padding);
    }
    ~PaddingScope()
    {
        meldra::ui::appearance::Pop();
    }
    PaddingScope(const PaddingScope &) = delete;
    PaddingScope &operator=(const PaddingScope &) = delete;
};
float DrawFixedSlot(Context &ui, const char *id, const std::function<void()> &content, bool header)
{
    detail::IdScope identity(ui, id);
    {
        detail::GroupScope group;
        if (!header)
            Divider(ui);
        content();
        if (header)
            Divider(ui);
    }
    return std::max(0.f, ui.Scale().Lu(meldra::ui::flow::ItemSize().y));
}
} // namespace
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots)
{
    Card(ui, id, sizeLU, slots, {});
}
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(sizeLU.x) || !std::isfinite(sizeLU.y) || sizeLU.x < 0 || sizeLU.y < 0)
        throw std::invalid_argument("Card sizeLU must be finite and nonnegative");
    if (options.footerHeight && (!std::isfinite(*options.footerHeight) || *options.footerHeight < 0))
        throw std::invalid_argument("Card footerHeight must be finite and nonnegative");
    namespace l = meldra::layout;
    const auto &s = ui.Scale();
    detail::IdScope identity(ui, id);
    const l::BoxModel model{.padding = l::Insets::Uniform(theme.metrics.cardPadding)};
    // Native padding enforces the content region/clip; Layout owns its geometry below.
    // Never subtract native Available() and then apply the same box padding again.
    PaddingScope padding(s.Px(model.padding.left, model.padding.top));
    // NoScrollbar alone still permits navigation/programmatic scrolling of the fixed shell.
    meldra::ui::flow::NextScroll({0, 0});
    meldra::containers::ChildContainer card(detail::UiAccess::Containers(ui), "card", {sizeLU.x, sizeLU.y},
                                              s, {true, false, false, false});
    style::DrawSurface(card.Snapshot(), theme.colors.card, s.Px(theme.metrics.cardRadius));
    if (!card)
        return;

    const auto origin = card.Snapshot().geometry.localToScreen.origin;
    const auto contentOrigin = meldra::ui::flow::Cursor();
    const auto extent = card.Snapshot().geometry.size;
    const auto cacheId = card.Snapshot().id;
    const int frame = meldra::ui::session::FrameIndex();
    float footerHeight = 0;
    if (slots.footer)
    {
        const auto cached = ui.impl_->cardFooterHeights_.find(cacheId);
        if (cached != ui.impl_->cardFooterHeights_.end() && cached->second.scale == s.Factor())
        {
            footerHeight = cached->second.height;
            cached->second.lastFrame = frame;
        }
        footerHeight = options.footerHeight.value_or(footerHeight);
    }
    // Header is drawn once before arranging; Layout only sees numeric natural sizes.
    const float headerHeight = slots.header ? DrawFixedSlot(ui, "header", slots.header, true) : 0;
    l::Node column, header, body, footer;
    column.kind = l::Kind::Column;
    column.spec.box = model;
    column.spec.gap = s.Lu(meldra::ui::appearance::Current().ItemSpacing.y);
    header.visible = static_cast<bool>(slots.header);
    header.preferred.height = headerHeight;
    header.spec.height.shrink = 0;
    body.visible = static_cast<bool>(slots.body);
    body.spec.height = l::Dimension::Fill(1, 0);
    footer.visible = static_cast<bool>(slots.footer);
    footer.preferred.height = footerHeight;
    footer.spec.height.shrink = 0;
    column.children = {header, body, footer};
    l::Arrange(column, {0, 0, extent.width, extent.height});
    const auto position = [&](const l::Rect &rect) {
        meldra::ui::flow::Cursor({origin.x + s.Px(rect.x), origin.y + s.Px(rect.y)});
    };
    const auto bodyRect = column.children[1].box.border;
    // BeginChild interprets zero as native fill and clamps tiny sizes to four pixels.
    // Hide allocations below the native minimum rather than enlarging them over the fixed slots.
    if (slots.body && s.Px(bodyRect.width) >= 4 && s.Px(bodyRect.height) >= 4)
    {
        position(bodyRect);
        detail::IdScope bodyIdentity(ui, "body");
        PaddingScope bodyPadding({0, 0});
        if (options.bodyScroll)
            Scrollbar(ui, "scroll", {bodyRect.width, bodyRect.height}, slots.body);
        else
        {
            meldra::ui::flow::NextScroll({0, 0});
            meldra::containers::ChildContainer bodyArea(detail::UiAccess::Containers(ui), "content",
                                                          {bodyRect.width, bodyRect.height}, s,
                                                          {false, false, false, false});
            if (bodyArea)
                slots.body();
        }
    }
    if (slots.footer)
    {
        position(column.children[2].box.border);
        const float measured = DrawFixedSlot(ui, "footer", slots.footer, false);
        // Do not keep a map reference across callbacks: nested cards may rehash the cache.
        ui.impl_->cardFooterHeights_.insert_or_assign(
            cacheId, Context::Impl::CardFooterHeight{measured, s.Factor(), frame});
    }
    meldra::ui::flow::Cursor(contentOrigin);
    meldra::ui::flow::Reserve(s.Px(column.box.content.width, column.box.content.height));
}
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent)
{
    Card(ui, id, title, sizeLU, drawContent, {});
}
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent, const CardOptions &options)
{
    CardSlots slots;
    if (!title.empty())
        slots.header = [title] { Text(title); };
    slots.body = drawContent;
    Card(ui, id, sizeLU, slots, options);
}
} // namespace violet_ui
