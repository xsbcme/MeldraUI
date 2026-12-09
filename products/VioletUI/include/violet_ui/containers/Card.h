#pragma once
#include <functional>
#include <meldra/core/Types.h>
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
};
struct CardOptions
{
    bool bodyScroll = true;
    // Reserved footer block height in LU, including its divider. Must be finite and nonnegative.
    // nullopt uses the previous rendered height; the first frame reserves zero. Width/content
    // changes settle one frame later; DPI changes discard the cached height. Slots are never replayed.
    std::optional<float> footerHeight;
};
// Header/footer keep their natural height; the body fills the remainder and may shrink to zero.
// Only the body scrolls, and only on overflow; otherwise the wheel reaches a scrolling ancestor.
// bodyScroll=false clips the body without scrolling and forwards the wheel to an ancestor.
// Slots run in header/body/footer order at most once. Fully clipped cards skip their slots;
// bodies below the native 4px minimum skip their callback/child. Oversized fixed slots are clipped by the
// card.
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots);
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options);
// Container component inside DrawMenu/StyleScope. sizeLU is the allocated drawing size.
// Empty title omits the header. Owns surface/padding/clipping; content supplies all controls/layout.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent);
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent, const CardOptions &options);
} // namespace violet_ui
