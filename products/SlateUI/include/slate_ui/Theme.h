#pragma once
#include <meldra/core/Types.h>
#include <optional>
namespace slate_ui
{
struct Palette
{
    meldra::Color accent = meldra::Rgba8(16, 120, 145, 255),
                    background = meldra::Rgba8(233, 238, 241, 255);
    meldra::Color surface = meldra::Rgba8(255, 255, 255, 255),
                    field = meldra::Rgba8(245, 248, 250, 255);
    meldra::Color text = meldra::Rgba8(28, 45, 56, 255), muted = meldra::Rgba8(92, 110, 120, 255),
                    border = meldra::Rgba8(190, 204, 213, 255);
};
struct Theme
{
    Palette palette;
    float fontSize = 15, gap = 8, padding = 16, radius = 2, controlHeight = 30, borderWidth = 1;
    float menuWidth = 780, menuHeight = 520, railWidth = 154;
    std::optional<meldra::Color> hovered, pressed, selected;
};
} // namespace slate_ui
