#pragma once

namespace meldra::layout
{
struct Size
{
    float width = 0, height = 0;
};
struct Rect
{
    float x = 0, y = 0, width = 0, height = 0;
};
struct Insets
{
    float left = 0, top = 0, right = 0, bottom = 0;
    static Insets Uniform(float value)
    {
        return {value, value, value, value};
    }
    float Horizontal() const
    {
        return left + right;
    }
    float Vertical() const
    {
        return top + bottom;
    }
};
// All edges are nonnegative LU. Border is reserved geometry; products own its visual appearance.
// Width/height and min/max always describe the border box. Margin is additional outer occupation.
struct BoxModel
{
    Insets margin, border, padding;
};
struct BoxRects
{
    Rect margin, border, padding, content;
};
// Pure geometry. Insets saturate within the supplied bounds; never produce negative extents.
// Invalid/nonfinite bounds or edges throw. ResolveBox receives the allocated MARGIN box.
Rect Inset(Rect bounds, Insets edges);
void Validate(const BoxModel &model);
BoxRects ResolveBox(Rect marginBounds, const BoxModel &model);
} // namespace meldra::layout
