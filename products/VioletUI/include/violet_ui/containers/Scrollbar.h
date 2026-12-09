#pragma once
#include <meldra/containers/Scrollbar.h>
#include <meldra/core/Types.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
using ScrollbarVisibility = meldra::containers::ScrollbarVisibility;
using ScrollbarOptions = meldra::containers::ScrollbarOptions;
using ScrollbarResult = meldra::containers::ScrollbarResult;

// Thin product adapter: supplies VioletUI colors and instance identity only.
// Geometry, overlay painting, hover policy and input belong to UiRuntime's shared Scrollbar.
ScrollbarResult Scrollbar(Context &ui, const char *id, meldra::geometry::Size size,
                          const std::function<void()> &content, const ScrollbarOptions &options = {});
} // namespace violet_ui
