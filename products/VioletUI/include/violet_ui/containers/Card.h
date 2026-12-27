#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/layout/Layout.h>
#include <optional>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct CardSlots
{
    std::function<void()> header;
    std::function<void()> body;
    std::function<void()> footer;
    // Optional pure CONTENT heights in LU at the allocated content width. Match drawing fonts/layout.
    // Required for each present section when measuring or using Auto height (except an explicitly
    // sized footer). Measurement may repeat; drawing callbacks run synchronously at most once.
    std::function<float(float)> measureHeader;
    std::function<float(float)> measureBody;
    std::function<float(float)> measureFooter;
};
struct CardOptions
{
    bool bodyScroll = true;
    // Entire footer block in LU, including its divider. Overrides measureFooter.
    // Without either, fixed/fill cards use the preceding frame's height (first frame: zero).
    // Width/content changes settle one frame later; DPI changes discard the cache.
    std::optional<float> footerHeight;
    // Border-box dimensions for Card(ui, id, slots, options), using the shared box-model semantics.
    // Default: fill available width, natural content height. Auto height can overflow its parent;
    // use a scrolling parent, or Fixed/Fill height for a bounded, independently scrolling body.
    meldra::layout::Dimension width = meldra::layout::Dimension::Fill();
    meldra::layout::Dimension height;
};
// Pure natural border-box size at an explicitly ALLOCATED outer width, including zero, in StyleScope.
// Does not read cursor/available space, update caches or draw. Options width/height are parent sizing
// rules and do not change this natural measurement. Padding/dividers/gaps/rails are included once.
// Width follows child pixel rounding; height rounds up to contain measured content.
meldra::geometry::Size MeasureCard(Context &ui, float width, const CardSlots &slots,
                                   const CardOptions &options = {});
// Resolve options.width/height in the current allocation, then draw the same Card component.
// Auto height requires pure section measures. Fixed/Fill also accept unmeasured drawing slots.
void Card(Context &ui, const char *id, const CardSlots &slots, const CardOptions &options = {});
// Explicit allocation adapter: sizeLU overrides options.width/height. Header/footer stay fixed;
// only body stretches/shrinks and scrolls on overflow. bodyScroll=false clips and forwards wheel.
// Fully clipped cards skip drawing; bodies below the native 4px minimum skip their child/callback.
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots);
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options);
// Empty title omits the header. Owns surface/padding/clipping; content supplies controls/layout.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent);
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent, const CardOptions &options);
} // namespace violet_ui
