#pragma once
#include <functional>
#include <meldra/display/Display.h>
#include <meldra/geometry/Geometry.h>

namespace meldra::layout
{
// Synchronously delivers the caller's current available size in LU once per invocation/frame.
// This measures the caller location, not the callback's subsequently drawn content. No native
// window, ID, item, observer, or layout space is added. An empty callback is a no-op.
void AutoResizer(const display::ScaleContext &scale, const std::function<void(geometry::Size)> &content);
} // namespace meldra::layout
