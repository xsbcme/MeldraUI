#include "detail/DividerLayout.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/Layout.h>
#include <violet_ui/widgets/Divider.h>
namespace violet_ui
{
void Divider(Context &ui)
{
    const auto &theme = style::Get(ui);
    const auto &s = ui.Scale();
    auto layout = detail::DividerLayout(theme.metrics.dividerGap,
                                        s.Lu(meldra::ui::appearance::Current().ItemSpacing.y));
    const float width = std::max(0.f, s.Lu(meldra::ui::flow::Available().x));
    meldra::layout::Arrange(layout, {0, 0, width, meldra::layout::Measure(layout, width).height});
    DrawLayout(ui, layout, [](size_t index, const meldra::layout::Rect &, meldra::Vec2 size) {
        if (index == 1)
            meldra::ui::flow::Separator();
        else
            meldra::ui::flow::Reserve(size);
    });
}
} // namespace violet_ui
