#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Popover.h>

namespace violet_ui
{
namespace
{
class PopoverStyleScope
{
  public:
    PopoverStyleScope(Context &ui, float padding)
    {
        const auto &theme = style::Get(ui);
        meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, ui.Scale().Px(padding, padding));
        meldra::ui::appearance::Push(meldra::ui::Metric::PopupRounding,
                                       ui.Scale().Px(theme.metrics.popoverRadius));
    }
    ~PopoverStyleScope()
    {
        meldra::ui::appearance::Pop(2);
    }
    PopoverStyleScope(const PopoverStyleScope &) = delete;
    PopoverStyleScope &operator=(const PopoverStyleScope &) = delete;
};
void Surface(Context &ui)
{
    const auto &theme = style::Get(ui);
    const auto origin = meldra::ui::flow::SurfaceOrigin(), size = meldra::ui::flow::SurfaceSize();
    const meldra::Vec2 end{origin.x + size.x, origin.y + size.y};
    auto draw = meldra::ui::paint::Current();
    draw->PushClipRect(origin, end, false);
    const auto &s = ui.Scale();
    draw->AddRectFilled(origin, end, style::Color(theme.colors.popoverSurface),
                        s.Px(theme.metrics.popoverRadius));
    const float half = s.Px(theme.metrics.borderWidth / 2);
    if (theme.metrics.borderWidth > 0)
        draw->AddRect({origin.x + half, origin.y + half}, {end.x - half, end.y - half},
                      style::Color(theme.colors.border), s.Px(theme.metrics.popoverRadius),
                      s.Px(theme.metrics.borderWidth));
    draw->PopClipRect();
}
} // namespace
float PopoverContext::ContentWidth() const
{
    return std::max(0.f, meldra::ui::flow::Available().x / scale_);
}
void PopoverContext::Close()
{
    container_.Close();
}
PopoverResult Popover(Context &ui, const char *id, const PopoverSlots &slots, const PopoverOptions &requested)
{
    const auto &theme = style::Get(ui);
    auto options = requested;
    if (options.padding == -1)
        options.padding = theme.metrics.popoverPadding;
    if (!slots.reference || !slots.content || !std::isfinite(options.padding) || options.padding < 0 ||
        !std::isfinite(options.width) || options.width <= 0 || !std::isfinite(options.maxHeight) ||
        options.maxHeight <= 0 || !std::isfinite(options.gap) || options.gap < 0 ||
        options.width <= options.padding * 2 || options.maxHeight <= options.padding * 2 ||
        options.side < PopoverSide::Top || options.side > PopoverSide::Left ||
        options.alignment < PopoverAlignment::Start || options.alignment > PopoverAlignment::End)
        throw std::invalid_argument(
            "Popover requires reference/content slots and valid dimensions/placement");
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    bool activated;
    meldra::overlays::Anchor anchor;
    {
        detail::IdScope reference(ui, "reference");
        activated = slots.reference();
        anchor = meldra::overlays::CaptureAnchor();
    }
    PopoverStyleScope style(ui, options.padding);
    meldra::overlays::FloatingContainer container(detail::UiAccess::Floating(ui), "popover", anchor,
                                                    activated, ui.Scale(),
                                                    {.side = options.side,
                                                     .alignment = options.alignment,
                                                     .width = options.width,
                                                     .maxHeight = options.maxHeight,
                                                     .gap = options.gap,
                                                     .boundaryPadding = theme.metrics.popoverBoundary});
    if (container)
    {
        if (options.surface)
            Surface(ui);
        detail::IdScope content(ui, "content");
        PopoverContext scope(container, ui.Scale());
        slots.content(scope);
    }
    return {container.IsOpen()};
}
} // namespace violet_ui
