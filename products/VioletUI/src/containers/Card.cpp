#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/DividerLayout.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Divider.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui
{
namespace
{
namespace l = meldra::layout;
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
void Validate(const CardOptions &options)
{
    if (options.footerHeight && (!std::isfinite(*options.footerHeight) || *options.footerHeight < 0))
        throw std::invalid_argument("Card footerHeight must be finite and nonnegative");
}
void Validate(const CardSlots &slots, const CardOptions &options, bool requireMeasures)
{
    const auto section = [&](const auto &content, const auto &measure, bool explicitlySized = false) {
        if ((!content && measure) || (requireMeasures && content && !measure && !explicitlySized))
            throw std::invalid_argument("Card natural height needs pure measures for present sections");
    };
    section(slots.header, slots.measureHeader);
    section(slots.body, slots.measureBody);
    section(slots.footer, slots.measureFooter, options.footerHeight.has_value());
}
float ItemGap(Context &ui)
{
    return ui.Scale().Lu(meldra::ui::appearance::Current().ItemSpacing.y);
}
l::Node Section(Context &ui, l::Node content, bool header)
{
    auto divider = detail::DividerLayout(style::Get(ui).metrics.dividerGap, ItemGap(ui));
    return l::Column(header ? std::vector<l::Node>{std::move(content), std::move(divider)}
                            : std::vector<l::Node>{std::move(divider), std::move(content)},
                     {.gap = ItemGap(ui)});
}
l::Node CardLayout(Context &ui, l::Node header, l::Node body, l::Node footer, const CardOptions &options)
{
    const bool hasHeader = header.visible, hasFooter = footer.visible;
    header = Section(ui, std::move(header), true);
    footer = Section(ui, std::move(footer), false);
    header.visible = hasHeader;
    footer.visible = hasFooter;
    header.spec.height.shrink = footer.spec.height.shrink = 0;
    if (options.footerHeight)
        footer.spec.height = l::Dimension::Fixed(*options.footerHeight);
    footer.spec.height.shrink = 0;
    body.spec.height = l::Dimension::Fill();
    auto column = l::Column({std::move(header), std::move(body), std::move(footer)}, {.gap = ItemGap(ui)});
    column.spec.height = l::Dimension::Fill();
    return l::Box(std::move(column),
                  {.box = {.padding = l::Insets::Uniform(style::Get(ui).metrics.cardPadding)}});
}
l::Node ContentLayout(Context &ui, const CardSlots &slots, const CardOptions &options, bool requireMeasures)
{
    Validate(options);
    Validate(slots, options, requireMeasures);
    const auto node = [&](bool present, const std::function<float(float)> &measure, bool body = false) {
        l::Node leaf;
        leaf.visible = present;
        if (measure)
            leaf.measure = [measure, body, scrolling = options.bodyScroll, scale = ui.Scale()](float width) {
                const float contentWidth =
                    !body       ? width
                    : scrolling ? meldra::containers::MeasureScrollbarContent({width, 0}, scale).width
                                : meldra::containers::MeasureChildSize({width, 0}, scale).width;
                return l::Size{width, measure(contentWidth)};
            };
        return leaf;
    };
    return CardLayout(
        ui, node(bool(slots.header), slots.measureHeader), node(bool(slots.body), slots.measureBody, true),
        node(bool(slots.footer), options.footerHeight ? std::function<float(float)>{} : slots.measureFooter),
        options);
}
l::Size NaturalSize(Context &ui, float width, const CardSlots &slots, const CardOptions &options,
                    bool requireMeasures)
{
    auto layout = ContentLayout(ui, slots, options, requireMeasures);
    const auto &scale = ui.Scale();
    width = meldra::containers::MeasureChildSize({width, 0}, scale).width;
    layout.spec.width = l::Dimension::Fixed(width);
    auto size = l::Measure(layout, width);
    size.height = scale.Lu(std::ceil(scale.Px(size.height)));
    return size;
}
float DrawContent(const std::function<void()> &content)
{
    {
        detail::GroupScope group;
        content();
    }
    return meldra::ui::flow::ItemSize().y;
}
void DrawCard(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
              const CardOptions &options)
{
    // Validate before creating native scopes, including explicit zero allocations.
    auto layout = ContentLayout(ui, slots, options, false);
    if (!std::isfinite(sizeLU.x) || !std::isfinite(sizeLU.y) || sizeLU.x < 0 || sizeLU.y < 0)
        throw std::invalid_argument("Card sizeLU must be finite and nonnegative");
    if (ui.Scale().Px(sizeLU.x) < 4 || ui.Scale().Px(sizeLU.y) < 4)
    {
        meldra::ui::flow::Reserve(ui.Scale().Px(sizeLU.x, sizeLU.y));
        return;
    }
    const auto &theme = style::Get(ui);
    const auto &s = ui.Scale();
    detail::IdScope identity(ui, id);
    PaddingScope padding(s.Px(theme.metrics.cardPadding, theme.metrics.cardPadding));
    meldra::ui::flow::NextScroll({0, 0});
    meldra::containers::ChildContainer card(detail::UiAccess::Containers(ui), "card", {sizeLU.x, sizeLU.y}, s,
                                            {true, false, false, false});
    style::DrawSurface(ui, card.Snapshot(), theme.colors.card, s.Px(theme.metrics.cardRadius));
    if (!card)
        return;
    const auto contentOrigin = meldra::ui::flow::Cursor();
    const auto extent = card.Snapshot().geometry.size;
    const auto cacheId = card.Snapshot().id;
    const int frame = meldra::ui::session::FrameIndex();
    auto &header = layout.children[0].children[0].children[0];
    const bool submittedHeader = slots.header && !slots.measureHeader;
    if (submittedHeader)
    {
        detail::IdScope sectionId(ui, "header");
        header.preferred.height = s.Lu(DrawContent(slots.header));
    }
    if (slots.footer && !slots.measureFooter && !options.footerHeight)
    {
        float height = 0;
        auto &cache = detail::UiAccess::Get(ui).cardFooterHeights_;
        if (const auto it = cache.find(cacheId); it != cache.end() && it->second.scale == s.Factor())
        {
            height = it->second.height;
            it->second.lastFrame = frame;
        }
        layout.children[0].children[2].spec.height = l::Dimension::Fixed(height);
        layout.children[0].children[2].spec.height.shrink = 0;
    }
    l::Arrange(layout, {0, 0, extent.width, extent.height});
    auto &column = layout.children[0];
    meldra::ui::flow::Cursor(contentOrigin);
    // The native padding and Box describe the same content area. Anchor its arranged child at
    // the native content origin; never apply padding again to an already reduced Available().
    DrawLayout(
        ui, column,
        [&](size_t index, const l::Rect &rect, meldra::Vec2 size) {
            if (index == 1)
            {
                if (!slots.body || size.x < 4 || size.y < 4)
                    return;
                detail::IdScope bodyId(ui, "body");
                PaddingScope bodyPadding({0, 0});
                if (options.bodyScroll)
                    Scrollbar(ui, "scroll", {rect.width, rect.height}, slots.body);
                else
                {
                    meldra::ui::flow::NextScroll({0, 0});
                    meldra::containers::ChildContainer bodyArea(detail::UiAccess::Containers(ui), "content",
                                                                {rect.width, rect.height}, s,
                                                                {false, false, false, false});
                    if (bodyArea)
                        slots.body();
                }
                return;
            }
            const bool header = index == 0;
            const auto &content = header ? slots.header : slots.footer;
            if (!content)
                return;
            detail::IdScope sectionId(ui, header ? "header" : "footer");
            float actualHeight = 0;
            DrawLayout(
                ui, column.children[index],
                [&](size_t part, const l::Rect &, meldra::Vec2) {
                    if (part == (header ? 1u : 0u))
                        Divider(ui);
                    else if (!header || !submittedHeader)
                        actualHeight = s.Lu(DrawContent(content));
                },
                l::LayoutAnchor::Border);
            if (!header && !slots.measureFooter && !options.footerHeight)
            {
                l::Node natural;
                natural.preferred.height = actualHeight;
                const float height = l::Measure(Section(ui, std::move(natural), false), rect.width).height;
                // Nested content can rehash the cache. Acquire it only after the callback returns.
                detail::UiAccess::Get(ui).cardFooterHeights_[cacheId] = {height, s.Factor(), frame};
            }
        },
        l::LayoutAnchor::Border);
}
} // namespace
meldra::geometry::Size MeasureCard(Context &ui, float width, const CardSlots &slots,
                                   const CardOptions &options)
{
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("Card width must be finite and nonnegative");
    return NaturalSize(ui, width, slots, options, true);
}
void Card(Context &ui, const char *id, const CardSlots &slots, const CardOptions &options)
{
    const bool natural = options.height.sizing == l::Sizing::Auto;
    Validate(slots, options, natural);
    l::Node leaf;
    leaf.spec.width = options.width;
    leaf.spec.height = options.height;
    // A natural card owns its content height; a bounded parent chooses clipping or scrolling.
    // Fill uses the existing layout grow/shrink allocation, including min/max constraints.
    if (options.height.sizing != l::Sizing::Fill)
        leaf.spec.height.shrink = 0;
    leaf.measure = [&](float width) { return NaturalSize(ui, width, slots, options, natural); };
    auto parent = l::Column({std::move(leaf)});
    const auto available = ui.Runtime().Draw().AvailablePx();
    l::Arrange(parent,
               {0, 0, std::max(0.f, ui.Scale().Lu(available.x)), std::max(0.f, ui.Scale().Lu(available.y))});
    const auto size = parent.children[0].box.border;
    DrawCard(ui, id, {size.width, size.height}, slots, options);
}
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots)
{
    Card(ui, id, sizeLU, slots, {});
}
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options)
{
    DrawCard(ui, id, sizeLU, slots, options);
}
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &content)
{
    Card(ui, id, title, sizeLU, content, {});
}
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &content, const CardOptions &options)
{
    CardSlots slots;
    if (!title.empty())
        slots.header = [title] { Text(title); };
    slots.body = content;
    Card(ui, id, sizeLU, slots, options);
}
} // namespace violet_ui
