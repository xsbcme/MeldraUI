#pragma once
#include <meldra/containers/Container.h>
#include <meldra/detail/Engine.h>
#include <meldra/detail/Ui.h>
#include <meldra/overlays/FloatingContainer.h>
#include <slate_ui/Context.h>
namespace slate_ui
{
struct Context::Impl
{
    explicit Impl(meldra::Runtime &runtime) : runtime_(&runtime), containers_(runtime), floating_(runtime)
    {
    }
    meldra::FontHandle font_;
    meldra::Runtime *runtime_ = nullptr;
    Theme theme_;
    meldra::display::ScaleContext scale_;
    meldra::containers::ContainerRuntime containers_;
    meldra::overlays::FloatingRuntime floating_;
    unsigned depth_ = 0;
};
namespace detail
{
struct UiAccess
{
    static meldra::FontHandle Font(Context &ui)
    {
        return ui.impl_->font_;
    }
    static meldra::containers::ContainerRuntime &Containers(Context &ui)
    {
        return ui.impl_->containers_;
    }
    static meldra::overlays::FloatingRuntime &Floating(Context &ui)
    {
        return ui.impl_->floating_;
    }
};
} // namespace detail
} // namespace slate_ui
