#pragma once
#include <meldra/core/Types.h>
#include <memory>
#include <string_view>
namespace meldra::graphics
{
namespace detail
{
struct DrawingTarget;
struct DrawingAccess;
} // namespace detail
// Frame-local flow helpers for custom content. Dimensions with Px suffix are drawing pixels.
class Drawing
{
  public:
    Vec2 AvailablePx() const;
    Vec2 CursorPx() const;
    Vec2 ItemMinPx() const;
    Vec2 ItemMaxPx() const;
    void ReservePx(Vec2 size);
    void Inline(float offsetPx = 0, float gapPx = -1);
    void Gap();
    void ScrollToY(float offsetPx);
    void BeginDisabled(bool disabled = true);
    void EndDisabled();
    void PushWrap(float localXPx = 0);
    void PopWrap();
    void PushId(int value);
    void PushId(const char *key);
    void PopId();
    void Text(std::string_view text);

  private:
    explicit Drawing(std::shared_ptr<detail::DrawingTarget> target) : target_(std::move(target))
    {
    }
    std::shared_ptr<detail::DrawingTarget> target_;
    friend struct detail::DrawingAccess;
};
class DisabledScope
{
  public:
    DisabledScope(Drawing drawing, bool disabled = true) : drawing_(std::move(drawing))
    {
        drawing_.BeginDisabled(disabled);
    }
    ~DisabledScope()
    {
        drawing_.EndDisabled();
    }
    DisabledScope(const DisabledScope &) = delete;
    DisabledScope &operator=(const DisabledScope &) = delete;

  private:
    Drawing drawing_;
};
} // namespace meldra::graphics
