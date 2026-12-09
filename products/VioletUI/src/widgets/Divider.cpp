#include "state/ContextState.h"
#include "style/Style.h"
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/Divider.h>
namespace violet_ui
{
void Divider(Context &ui)
{
    const auto &theme = style::Get(ui);
    meldra::ui::flow::Reserve(ui.Scale().Px(0, theme.metrics.dividerGap));
    meldra::ui::flow::Separator();
    meldra::ui::flow::Reserve(ui.Scale().Px(0, theme.metrics.dividerGap));
}
} // namespace violet_ui
