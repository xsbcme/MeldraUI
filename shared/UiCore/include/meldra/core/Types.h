#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace meldra
{
struct Vec2
{
    float x = 0, y = 0;
    constexpr Vec2() = default;
    constexpr Vec2(float xValue, float yValue) : x(xValue), y(yValue)
    {
    }
    bool operator==(const Vec2 &) const = default;
};
// Packed RGBA8, little-endian byte order R,G,B,A, straight alpha.
struct Color
{
    std::uint32_t rgba = 0;
    constexpr Color() = default;
    constexpr Color(std::uint32_t packed) : rgba(packed)
    {
    }
    constexpr operator std::uint32_t() const
    {
        return rgba;
    }
    bool operator==(const Color &) const = default;
    friend constexpr bool operator==(Color a, std::uint32_t b)
    {
        return a.rgba == b;
    }
    friend constexpr bool operator==(std::uint32_t a, Color b)
    {
        return a == b.rgba;
    }
};
constexpr Color Rgba8(unsigned r, unsigned g, unsigned b, unsigned a = 255)
{
    return {(r & 255u) | ((g & 255u) << 8) | ((b & 255u) << 16) | ((a & 255u) << 24)};
}
struct Rgba
{
    float r = 0, g = 0, b = 0, a = 1;
};
inline Rgba Channels(Color c)
{
    const auto v = c.rgba;
    return {(v & 255) / 255.f, ((v >> 8) & 255) / 255.f, ((v >> 16) & 255) / 255.f,
            ((v >> 24) & 255) / 255.f};
}
inline Color Pack(Rgba c)
{
    const auto channel = [](float v) {
        return static_cast<unsigned>(std::lround(std::clamp(v, 0.f, 1.f) * 255));
    };
    return Rgba8(channel(c.r), channel(c.g), channel(c.b), channel(c.a));
}
using ControlId = std::uint64_t;
struct FontHandle
{
    std::uint64_t owner = 0;
    std::uint32_t slot = 0, generation = 0;
    explicit operator bool() const
    {
        return owner != 0 && generation != 0;
    }
    bool operator==(const FontHandle &) const = default;
};
struct ImageHandle
{
    std::uint64_t owner = 0;
    std::uint32_t slot = 0, generation = 0;
    explicit operator bool() const
    {
        return owner != 0 && generation != 0;
    }
    bool operator==(const ImageHandle &) const = default;
};
struct ItemRef
{
    std::uint64_t owner = 0, frame = 0;
    ControlId id = 0;
    explicit operator bool() const
    {
        return owner != 0 && frame != 0 && id != 0;
    }
    bool operator==(const ItemRef &) const = default;
};
} // namespace meldra
