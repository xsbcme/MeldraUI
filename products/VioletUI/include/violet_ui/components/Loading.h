#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
#include <string_view>
#include <violet_ui/widgets/Spinner.h>
namespace violet_ui
{
struct LoadingOptions
{
    bool blocking = true;
    std::string_view text = "加载中";
    SpinnerOptions spinner;
};
// Local flow container with a product overlay. Size in LU, content once when visible.
// Blocking uses native disabled ownership, including descendants; it never starts a task.
void Loading(Context &ui, const char *id, meldra::geometry::Size size, bool active,
             const std::function<void()> &content, const LoadingOptions &options = {});
} // namespace violet_ui
