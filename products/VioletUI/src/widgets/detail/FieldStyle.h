#pragma once
#include "Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <meldra/detail/Ui.h>
namespace violet_ui::widgets
{
// Preserve native text editing while sharing the product's configurable focus drawing.
class FieldStyleScope
{
  public:
    explicit FieldStyleScope(Context &ui) : ui_(ui)
    {
        meldra::ui::appearance::PushColor(meldra::ui::ColorRole::NavCursor,
                                            meldra::ui::Vec4(0, 0, 0, 0));
    }
    ~FieldStyleScope()
    {
        meldra::ui::appearance::PopColor();
    }
    FieldStyleScope(const FieldStyleScope &) = delete;
    FieldStyleScope &operator=(const FieldStyleScope &) = delete;
    void DrawFocus() const
    {
        // Native editing remains visibly focused after a mouse click; a remembered NavId does not.
        if (meldra::ui::interaction::Visible() && meldra::ui::session::AppFocused(ui_.Runtime()) &&
            (meldra::ui::interaction::Active() || meldra::ui::interaction::FocusVisible(ui_.Runtime())))
            FocusOutline(ui_, meldra::ui::flow::ItemMin(), meldra::ui::flow::ItemMax(),
                         ui_.Scale().Px(style::Get(ui_).metrics.elementRadius));
    }

  private:
    Context &ui_;
};
} // namespace violet_ui::widgets
