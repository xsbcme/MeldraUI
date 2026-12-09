#pragma once
#include "Theme.h"
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace slate_ui
{
namespace detail
{
struct UiAccess;
}
class StyleScope;
class Context
{
  public:
    explicit Context(meldra::Runtime &runtime, meldra::FontHandle font = {});
    ~Context();
    Context(const Context &) = delete;
    Context &operator=(const Context &) = delete;
    const Theme &GetTheme() const;
    void SetTheme(const Theme &theme);
    const meldra::display::ScaleContext &Scale() const;
    meldra::Runtime &Runtime() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend class StyleScope;
    friend struct detail::UiAccess;
};
} // namespace slate_ui
