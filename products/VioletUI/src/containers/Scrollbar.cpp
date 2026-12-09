#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <violet_ui/containers/Scrollbar.h>

namespace violet_ui
{
ScrollbarResult Scrollbar(Context &ui, const char *id, meldra::geometry::Size size,
                          const std::function<void()> &content, const ScrollbarOptions &options)
{
    const auto &theme = style::Get(ui);
    detail::IdScope identity(ui, id);
    auto themed = options;
    themed.trackColor = options.trackColor.value_or(theme.colors.scrollbarTrack);
    themed.thumbColor = options.thumbColor.value_or(theme.colors.scrollbarThumb);
    themed.hoveredColor = options.hoveredColor.value_or(theme.colors.scrollbarHovered);
    themed.activeColor = options.activeColor.value_or(theme.colors.scrollbarActive);
    return meldra::containers::Scrollbar(detail::UiAccess::Containers(ui), "area", size, ui.Scale(),
                                           content, themed);
}
} // namespace violet_ui
