#include <meldra/detail/Ui.h>
#pragma once
#include "state/ContextState.h"
#include <stdexcept>
#include <violet_ui/Context.h>
namespace violet_ui::detail
{
// Product-private identity scope. Context and caller key isolate native IDs without a widget hierarchy.
class IdScope
{
  public:
    IdScope(Context &ui, const char *id)
    {
        if (!id || !*id)
            throw std::invalid_argument("Component needs a nonempty stable ID");
        meldra::ui::flow::PushInstance(&ui);
        meldra::ui::flow::PushId(id);
    }
    ~IdScope()
    {
        meldra::ui::flow::PopId();
        meldra::ui::flow::PopId();
    }
    IdScope(const IdScope &) = delete;
    IdScope &operator=(const IdScope &) = delete;
};
} // namespace violet_ui::detail
