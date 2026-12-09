#pragma once
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
namespace violet_ui
{
struct ControlSize
{
    meldra::geometry::Size minimum, preferred; // Logical units, using the current scoped font.
};
} // namespace violet_ui
