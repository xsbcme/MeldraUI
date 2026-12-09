#pragma once
#include <meldra/graphics/Drawing.h>
namespace meldra::graphics::detail
{
struct DrawingTarget
{
    virtual ~DrawingTarget() = default;
    virtual Vec2 Available() const = 0;
    virtual Vec2 Cursor() const = 0;
    virtual Vec2 ItemMin() const = 0;
    virtual Vec2 ItemMax() const = 0;
    virtual void Reserve(Vec2) = 0;
    virtual void Inline(float, float) = 0;
    virtual void Gap() = 0;
    virtual void Scroll(float) = 0;
    virtual void Disable(bool) = 0;
    virtual void Enable() = 0;
    virtual void Wrap(float) = 0;
    virtual void Unwrap() = 0;
    virtual void Id(int) = 0;
    virtual void Id(const char *) = 0;
    virtual void Unid() = 0;
    virtual void Text(std::string_view) = 0;
};
struct DrawingAccess
{
    static Drawing Create(std::shared_ptr<DrawingTarget> t)
    {
        return Drawing(std::move(t));
    }
};
} // namespace meldra::graphics::detail
