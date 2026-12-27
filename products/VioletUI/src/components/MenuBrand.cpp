#include "MenuBrand.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/Menu.h>
#include <violet_ui/containers/Scrollbar.h>
namespace violet_ui::detail
{
void DrawMenuBrand(Context &ui, float widthLU, float heightLU, bool collapsed, const MenuOptions &options)
{
    const float inset = std::min(ui.GetTheme().spacing.md, widthLU / 2);
    if (widthLU <= 2 * inset || heightLU <= 0)
        return;
    const auto &s = ui.Scale();
    const auto start = meldra::ui::flow::Cursor();
    meldra::ui::flow::Cursor({start.x + s.Px(inset), start.y});
    meldra::containers::ChildContainer brand(UiAccess::Containers(ui), "brand",
                                             {widthLU - 2 * inset, heightLU}, {false, false, false, false});
    if (!brand)
        return;
    if (options.brandSlot)
    {
        options.brandSlot(ui, widthLU - 2 * inset, heightLU, collapsed);
        return;
    }
    const auto &theme = style::Get(ui);
    const auto &m = theme.metrics;
    const float size = std::min({m.brandSize, widthLU - 2 * inset, heightLU});
    if (size <= 0)
        return;
    const ScrollbarOptions scrollbar;
    const float gutter = std::max(scrollbar.thickness + 2 * scrollbar.inset, ui.GetTheme().spacing.md);
    const float leading =
        m.navigationMarkerWidth > 0
            ? std::max(m.horizontalPadding,
                       m.navigationMarkerInset + m.navigationMarkerWidth + m.horizontalPadding)
            : m.horizontalPadding;
    // Share the navigation icon column; the compact rail always centers the logo.
    const float centerX = collapsed ? widthLU / 2
                                    : std::clamp(gutter + leading + m.iconSize / 2, inset + size / 2,
                                                 widthLU - inset - size / 2);
    const auto origin = meldra::ui::flow::Cursor();
    const meldra::geometry::Rect bounds{origin.x + s.Px(centerX - inset - size / 2),
                                        origin.y + s.Px((heightLU - size) / 2), s.Px(size), s.Px(size)};
    auto canvas = meldra::ui::paint::Current();
    {
        canvas.PushClipRect({bounds.x, bounds.y}, {bounds.x + bounds.width, bounds.y + bounds.height});
        struct RestoreClip
        {
            meldra::graphics::Canvas &canvas;
            ~RestoreClip()
            {
                canvas.PopClipRect();
            }
        } restore{canvas};
        if (options.brandIconSlot)
            options.brandIconSlot(canvas, bounds, style::Color(theme.colors.accent), false);
        else
        {
            const auto point = [&](float x, float y) {
                return meldra::Vec2{bounds.x + bounds.width * x, bounds.y + bounds.height * y};
            };
            const float stroke = std::min(s.Px(m.iconWidth), bounds.width * .1f);
            if (stroke > 0)
            {
                canvas.AddLine(point(.16f, .16f), point(.5f, .84f), style::Color(theme.colors.muted), stroke);
                canvas.AddLine(point(.5f, .84f), point(.84f, .16f), style::Color(theme.colors.accent),
                               stroke);
            }
        }
    }
    if (!collapsed && !options.brandText.empty())
    {
        meldra::ui::appearance::PushFont(ui.Runtime(), UiAccess::Font(ui), s.Px(m.titleFont));
        struct RestoreFont
        {
            ~RestoreFont()
            {
                meldra::ui::appearance::PopFont();
            }
        } restore;
        widgets::Caption(options.brandText, {bounds.x + bounds.width + s.Px(m.horizontalPadding), origin.y},
                         {origin.x + s.Px(widthLU - 2 * inset), origin.y + s.Px(heightLU)}, theme.colors.text,
                         false);
    }
}
} // namespace violet_ui::detail
