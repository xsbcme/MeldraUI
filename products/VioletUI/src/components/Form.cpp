#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Form.h>
namespace violet_ui
{
namespace
{
class FormScope
{
  public:
    FormScope(Context &ui, const FormOptions &options)
    {
        const auto &theme = style::Get(ui);
        meldra::ui::appearance::Push(
            meldra::ui::Metric::ItemSpacing,
            meldra::Vec2{
                meldra::ui::appearance::Current().ItemSpacing.x,
                ui.Scale().Px(options.itemGap == -1 ? theme.metrics.formItemGap : options.itemGap)});
    }
    ~FormScope()
    {
        meldra::ui::appearance::Pop();
    }
    FormScope(const FormScope &) = delete;
    FormScope &operator=(const FormScope &) = delete;
};
} // namespace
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
    FormScope scope(ui, effective);
    detail::DisabledScope disabled(options.disabled);
    FormContext form(ui, effective);
    content(form);
}
} // namespace violet_ui
