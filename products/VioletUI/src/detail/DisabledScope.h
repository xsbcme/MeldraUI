#pragma once
#include "state/ContextState.h"
#include <meldra/detail/Ui.h>
namespace violet_ui::detail
{
class DisabledScope
{
  public:
    explicit DisabledScope(bool disabled)
    {
        meldra::ui::flow::BeginDisabled(disabled);
    }
    ~DisabledScope()
    {
        meldra::ui::flow::EndDisabled();
    }
    DisabledScope(const DisabledScope &) = delete;
    DisabledScope &operator=(const DisabledScope &) = delete;
};
} // namespace violet_ui::detail
