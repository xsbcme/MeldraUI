#pragma once
#include "Context.h"

namespace violet_ui
{
// Use between NewFrame/Render, around balanced window and widget scopes.
// Applies this instance's Theme once at the supplied system DPI; restores font/style on exit.
// Nested scopes also restore the enclosing scale. Outermost exit keeps the latest frame DPI snapshot.
// BeginDisabled may surround this scope or be nested inside it. Context must outlive the scope.
// SetTheme is not allowed until all scopes for that instance have ended.
class StyleScope
{
  public:
    StyleScope(Context &ui, const meldra::display::DisplayMetrics &display);
    ~StyleScope();
    StyleScope(const StyleScope &) = delete;
    StyleScope &operator=(const StyleScope &) = delete;
    StyleScope(StyleScope &&) = delete;
    StyleScope &operator=(StyleScope &&) = delete;

  private:
    Context &ui_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace violet_ui
