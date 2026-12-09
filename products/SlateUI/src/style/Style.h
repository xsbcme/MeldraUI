#include <meldra/detail/Ui.h>
#pragma once
#include "ContextState.h"
#include <slate_ui/Context.h>
#include <stdexcept>
namespace slate_ui::detail
{
class IdScope
{
  public:
    IdScope(Context &ui, const char *id)
    {
        if (!id || !*id)
            throw std::invalid_argument("SlateUI requires stable IDs");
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
inline meldra::Color Color(meldra::Color color)
{
    return meldra::ui::appearance::ColorWithAlpha(meldra::ui::Unpack(color));
}
} // namespace slate_ui::detail
