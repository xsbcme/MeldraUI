#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "detail/ItemGapScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Form.h>
namespace violet_ui
{
void Form(Context &ui, const char *id, const FormOptions &options,
          const std::function<void(FormContext &)> &content)
{
    const auto &theme = style::Get(ui);
    if (!content || !std::isfinite(options.labelWidth) || options.labelWidth < 0 ||
        !std::isfinite(options.itemGap) || (options.itemGap < 0 && options.itemGap != -1))
        throw std::invalid_argument("Form needs content and finite nonnegative layout options");
    detail::IdScope identity(ui, id);
    auto effective = options;
    if (effective.itemGap == -1)
        effective.itemGap = theme.metrics.formItemGap;
    detail::ItemGapScope scope(ui.Scale().Px(effective.itemGap));
    detail::DisabledScope disabled(options.disabled);
    FormContext form(ui, effective);
    content(form);
}
} // namespace violet_ui
