#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/overlays/FloatingContainer.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
using PopoverSide = meldra::overlays::Side;
using PopoverAlignment = meldra::overlays::Alignment;
struct PopoverOptions
{
    PopoverSide side = PopoverSide::Bottom;
    PopoverAlignment alignment = PopoverAlignment::Start;
    float width = 280, maxHeight = 480, gap = 8; // LU; width includes padding, height fits content.
    float padding = -1;                          // -1 inherits Theme; 0 removes padding.
    bool disabled = false;
    bool surface =
        true; // false removes product background/border; padding remains independently configurable.
};
// Borrowed synchronous content scope, not retained by Popover or the caller.
class PopoverContext
{
  public:
    PopoverContext(meldra::overlays::FloatingContainer &container,
                   const meldra::display::ScaleContext &scale)
        : container_(container), scale_(scale.Factor())
    {
    }
    PopoverContext(const PopoverContext &) = delete;
    PopoverContext &operator=(const PopoverContext &) = delete;
    float ContentWidth() const;
    void Close();

  private:
    meldra::overlays::FloatingContainer &container_;
    float scale_;
};
struct PopoverSlots
{
    // Draw one native item (or an explicit group); return its click/keyboard activation.
    // The last item's rectangle is the anchor. Executed exactly once, including when disabled/closed.
    std::function<bool()> reference;
    // Called once only while open; may compose any controls, nested Popover or ColorPicker.
    std::function<void(PopoverContext &)> content;
};
struct PopoverResult
{
    bool open = false; // Native popup state at return; not a business-value change event.
};
PopoverResult Popover(Context &ui, const char *id, const PopoverSlots &slots,
                      const PopoverOptions &options = {});
} // namespace violet_ui
