#include "detail/IconDrawing.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
ControlSize MeasureIcon(Context &ui, const IconOptions &options)
{
    if (!std::isfinite(options.size) || options.size < 0 || options.size > 100000)
        throw std::invalid_argument("Invalid icon size");
    widgets::ToneColor(ui, options.tone);
    const float size = options.size == 0 ? style::Get(ui).metrics.iconSize : options.size;
    return {{size, size}, {size, size}};
}
void Icon(Context &ui, IconName name, const IconOptions &options)
{
    widgets::ValidateIcon(name);
    const auto size = MeasureIcon(ui, options).preferred;
    const auto p = meldra::ui::flow::Cursor();
    const float px = ui.Scale().Px(size.width);
    meldra::ui::flow::Reserve({px, px});
    if (meldra::ui::interaction::Visible())
        widgets::DrawIcon(ui, name, {p.x + px / 2, p.y + px / 2}, px, widgets::ToneColor(ui, options.tone));
}
} // namespace violet_ui
