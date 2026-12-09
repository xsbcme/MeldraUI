#pragma once
#include "Theme.h"
#include "components/Message.h"
#include <meldra/geometry/Geometry.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace violet_ui
{
namespace style
{
struct ResolvedTheme;
struct ThemeAccess;
} // namespace style
namespace detail
{
struct UiAccess;
class MenuSurfaceScope;
} // namespace detail
class StyleScope;
struct CardSlots;
struct CardOptions;
class Context
{
  public:
    // Runtime must outlive this product context; all access is on the runtime's UI thread.
    explicit Context(meldra::Runtime &runtime, meldra::FontHandle font = {});
    ~Context();
    Context(const Context &) = delete;
    Context &operator=(const Context &) = delete;
    const meldra::display::ScaleContext &Scale() const;
    MessageService &Messages();
    bool HasMenuSurface() const;
    meldra::geometry::Rect MenuBounds() const;
    void SetTheme(const Theme &theme);
    const Theme &GetTheme() const;
    meldra::Runtime &Runtime() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend struct detail::UiAccess;
    friend struct style::ThemeAccess;
    friend class detail::MenuSurfaceScope;
    friend class StyleScope;
    friend void Card(Context &, const char *, meldra::Vec2, const CardSlots &, const CardOptions &);
};
} // namespace violet_ui
