#include "DemoCards.h"
#include <violet_ui/Layout.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui::example
{
void Cards(Context &ui, std::span<const DemoCard> cards)
{
    using namespace meldra::layout;
    const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
    Node root;
    root.kind = Kind::Row;
    root.spec.wrap = true;
    const auto &theme = ui.GetTheme();
    const float gap = theme.spacing.lg;
    root.spec.gap = gap;
    const float cardWidth = width >= 600 + gap ? (width - gap) / 2 : width;
    for (const auto &card : cards)
    {
        Node node;
        node.spec.width = Dimension::Fixed(cardWidth);
        node.spec.height = Dimension::Fixed(card.height + (cardWidth < 358 ? 90 : 0));
        node.visible = card.visible;
        root.children.push_back(node);
    }
    Arrange(root, {0, 0, width, Measure(root, width).height});
    DrawLayout(ui, root, [&](size_t i, const Rect &, meldra::Vec2 size) {
        Card(ui, cards[i].id, {ui.Scale().Lu(size.x), ui.Scale().Lu(size.y)},
             CardSlots{.header =
                           [&] {
                               ui.Runtime().Draw().PushWrap(0);
                               Text(cards[i].title);
                               ui.Runtime().Draw().PopWrap();
                           },
                       .body = cards[i].draw},
             {.bodyScroll = cards[i].bodyScroll});
    });
}
} // namespace violet_ui::example
