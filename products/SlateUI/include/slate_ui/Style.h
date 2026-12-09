#pragma once
#include "Context.h"
namespace slate_ui
{
// Restores native font/style and enclosing same-instance DPI. Outermost exit keeps the frame DPI.
class StyleScope
{
  public:
    StyleScope(Context &ui, const meldra::display::DisplayMetrics &display);
    ~StyleScope();
    StyleScope(const StyleScope &) = delete;
    StyleScope &operator=(const StyleScope &) = delete;

  private:
    Context &ui_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace slate_ui
