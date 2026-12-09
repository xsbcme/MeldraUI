#pragma once
#include "state/ContextState.h"
#include <meldra/detail/Ui.h>
namespace violet_ui::detail
{
class GroupScope
{
  public:
    GroupScope()
    {
        meldra::ui::flow::BeginGroup();
    }
    ~GroupScope()
    {
        meldra::ui::flow::EndGroup();
    }
    GroupScope(const GroupScope &) = delete;
    GroupScope &operator=(const GroupScope &) = delete;
};
} // namespace violet_ui::detail
