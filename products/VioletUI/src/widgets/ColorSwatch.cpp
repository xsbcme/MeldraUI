#include "detail/ColorPainting.h"
#include "detail/ColorValue.h"
#include "detail/DisabledScope.h"
#include <violet_ui/widgets/ColorSwatch.h>

namespace violet_ui
{
ControlSize MeasureColorSwatch(Context &ui, float width, float height, const ColorSwatchOptions &options)
{
    (void)style::Get(ui);
    if (!std::isfinite(width) || !std::isfinite(height) || width <= 0 || height <= 0 || width > 100000 ||
        height > 100000 || options.mode < ColorSwatchMode::Split || options.mode > ColorSwatchMode::Alpha)
        throw std::invalid_argument("Invalid ColorSwatch geometry or mode");
    return {{width, height}, {width, height}};
}
void ColorSwatch(Context &ui, const ColorRgba &value, float width, float height,
                 const ColorSwatchOptions &options)
{
    MeasureColorSwatch(ui, width, height, options);
    widgets::ValidateColor(value);
    detail::DisabledScope disabled(options.disabled);
    meldra::ui::flow::Reserve(ui.Scale().Px(width, height));
    if (meldra::ui::interaction::Visible())
        widgets::PaintColorSwatch(ui, value, meldra::ui::flow::ItemMin(), meldra::ui::flow::ItemMax(),
                                  options.mode);
}
} // namespace violet_ui
