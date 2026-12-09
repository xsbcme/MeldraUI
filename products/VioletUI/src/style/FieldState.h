#include <meldra/detail/Ui.h>
#pragma once
#include "Style.h"
#include "state/ContextState.h"
#include <stdexcept>
#include <violet_ui/widgets/FieldStatus.h>
namespace violet_ui::style
{
inline meldra::Color FieldColor(Context &ui, FieldStatus status)
{
    const auto &c = Get(ui).colors;
    switch (status)
    {
    case FieldStatus::Default:
        return c.muted;
    case FieldStatus::Success:
        return c.success;
    case FieldStatus::Warning:
        return c.warning;
    case FieldStatus::Error:
        return c.error;
    }
    throw std::invalid_argument("Invalid field status");
}
// Default inherits an enclosing FormItem; explicit status overrides only this field.
class FieldStateScope
{
  public:
    FieldStateScope(Context &ui, FieldStatus status) : active_(status != FieldStatus::Default)
    {
        const auto color = FieldColor(ui, status);
        if (active_)
            meldra::ui::appearance::PushColor(meldra::ui::ColorRole::Border, meldra::ui::Unpack(color));
    }
    ~FieldStateScope()
    {
        if (active_)
            meldra::ui::appearance::PopColor();
    }
    FieldStateScope(const FieldStateScope &) = delete;
    FieldStateScope &operator=(const FieldStateScope &) = delete;

  private:
    bool active_;
};
} // namespace violet_ui::style
