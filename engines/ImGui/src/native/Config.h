#pragma once
#include <meldra/core/Types.h>
// Conversions exist only in the private native build; project types never include ImGui.
#define IM_VEC2_CLASS_EXTRA                                                                                  \
    constexpr ImVec2(const meldra::Vec2 &v) : x(v.x), y(v.y)                                               \
    {                                                                                                        \
    }                                                                                                        \
    constexpr operator meldra::Vec2() const                                                                \
    {                                                                                                        \
        return {x, y};                                                                                       \
    }

#define ImDrawIdx unsigned int
