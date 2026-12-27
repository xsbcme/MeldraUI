#pragma once
#include <array>
#include <meldra/layout/Grid.h>
#include <violet_ui/Layout.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Checkbox.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui_examples
{
struct CardLayoutsState
{
    bool masonry = false, showMiddle = true;
};
inline violet_ui::TextOptions WrappedText(float width)
{
    return {
        .layout = violet_ui::TextLayout::Wrap, .width = width, .widthMode = violet_ui::TextWidthMode::Fixed};
}
inline violet_ui::CardSlots TextCardSlots(violet_ui::Context &ui, std::string_view title,
                                          std::string_view body, std::string_view footer = {})
{
    violet_ui::CardSlots slots;
    const auto set = [&](std::string_view text, auto &draw, auto &measure) {
        if (text.empty())
            return;
        draw = [&ui, text] {
            violet_ui::Text(ui, text, WrappedText(ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x)));
        };
        measure = [&ui, text](float width) {
            return violet_ui::MeasureText(ui, text, WrappedText(width)).preferred.height;
        };
    };
    set(title, slots.header, slots.measureHeader);
    set(body, slots.body, slots.measureBody);
    set(footer, slots.footer, slots.measureFooter);
    return slots;
}
// All callbacks/views are borrowed only for this synchronous draw; IDs are independent of labels.
inline void DrawCardLayouts(violet_ui::Context &ui, CardLayoutsState &state)
{
    using namespace violet_ui;
    namespace l = meldra::layout;
    const auto available = ui.Runtime().Draw().AvailablePx();
    Scrollbar(ui, "card-layouts-scroll", {ui.Scale().Lu(available.x), ui.Scale().Lu(available.y)}, [&] {
        Checkbox(ui, "masonry", "Shortest-column masonry", state.masonry);
        Checkbox(ui, "middle", "Show middle item", state.showMiddle);
        const auto natural = TextCardSlots(ui, "Natural height",
                                           "Resize the window: content wraps at its actual allocated width. "
                                           "Card owns its padding, dividers and scrollbar rails.",
                                           "The footer fits on the first frame.");
        Card(ui, "natural", natural, {.height = {l::Sizing::Auto}});
        // The same component can use .height = Dimension::Fixed(240) or Dimension::Fill().
        const std::array cards{
            TextCardSlots(ui, "Long content",
                          "Rows stretch each automatic-height item to its row maximum. "
                          "Masonry instead places the next item in the shortest column. "
                          "The layout does not know which component draws an item."),
            TextCardSlots(ui, "Medium content", "Hidden items leave no blank cell or gap.")};
        const std::string_view plain = "A plain text item, without a Card shell.";
        std::vector<l::Node> items(3);
        for (std::size_t i = 0; i < cards.size(); ++i)
            items[i].measure = [&, i](float width) { return MeasureCard(ui, width, cards[i]); };
        items[1].visible = state.showMiddle;
        items[2].measure = [&](float width) { return MeasureText(ui, plain, WrappedText(width)).preferred; };
        const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
        auto grid = l::Grid(std::move(items), width,
                            {.minimumColumnWidth = 240,
                             .maximumColumns = 3,
                             .gap = ui.GetTheme().spacing.lg,
                             .mode = state.masonry ? l::GridMode::Masonry : l::GridMode::Rows});
        const char *ids[]{"long", "middle"};
        DrawLayout(ui, grid.root, [&](std::size_t group, const l::Rect &, meldra::Vec2) {
            DrawLayout(
                ui, grid.root.children[group],
                [&](std::size_t cell, const l::Rect &rect, meldra::Vec2) {
                    const auto i = grid.indices[group][cell];
                    if (i < cards.size())
                        Card(ui, ids[i], meldra::Vec2{rect.width, rect.height}, cards[i]);
                    else
                        Text(ui, plain, WrappedText(rect.width));
                },
                l::LayoutAnchor::Border);
        });
    });
}
} // namespace violet_ui_examples
