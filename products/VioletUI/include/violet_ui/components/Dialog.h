#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/overlays/DialogContainer.h>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct DialogState
{
    bool open = false;
    meldra::containers::Placement placement;
};
struct DialogOptions
{
    float width = 480, height = 320;
    bool movable = true, closeOnEscape = true, showClose = true;
    bool surface = true, backdrop = true;
    float padding = -1; // -1 inherits Theme. Zero is explicit.
    float headerHeight = -1,
          footerHeight = -1; // Slot bases; shrink only when even the fixed sections cannot fit.
};
class DialogContext
{
  public:
    float ContentWidth() const;
    void Close()
    {
        container_.Close();
    }

  private:
    DialogContext(meldra::overlays::DialogContainer &c, float scale) : container_(c), scale_(scale)
    {
    }
    meldra::overlays::DialogContainer &container_;
    float scale_;
    friend bool Dialog(Context &, const char *, std::string_view, DialogState &, const struct DialogSlots &,
                       const DialogOptions &);
};
struct DialogSlots
{
    std::function<void(DialogContext &)> header;
    std::function<void(DialogContext &)> content;
    std::function<void(DialogContext &)> footer;
};
// Submit in DrawMenu's overlay callback, after page content. Slots are borrowed and run at most once.
// Column flexes the body independently of fixed header/footer. Each opening starts centered in this menu.
bool Dialog(Context &, const char *id, std::string_view title, DialogState &, const DialogSlots &,
            const DialogOptions & = {});
} // namespace violet_ui
