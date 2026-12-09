#pragma once
#include "state/ContextState.h"
#include <stdexcept>
#include <violet_ui/Context.h>
namespace violet_ui::detail
{
class MenuSurfaceScope
{
  public:
    MenuSurfaceScope(Context &ui, meldra::geometry::Rect bounds) : ui_(ui)
    {
        if (ui.impl_->menuSurfaceActive_)
            throw std::logic_error("A Context cannot own nested menu surfaces");
        ui.impl_->menuSurfaceActive_ = true;
        ui.impl_->menuBounds_ = bounds;
    }
    ~MenuSurfaceScope()
    {
        ui_.impl_->menuSurfaceActive_ = false;
        ui_.impl_->menuBounds_ = {};
    }
    MenuSurfaceScope(const MenuSurfaceScope &) = delete;
    MenuSurfaceScope &operator=(const MenuSurfaceScope &) = delete;

  private:
    Context &ui_;
};
} // namespace violet_ui::detail
