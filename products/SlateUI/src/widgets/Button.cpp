#include "style/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <slate_ui/widgets/Button.h>
namespace slate_ui
{
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options)
{
    if (!std::isfinite(options.width) || options.width < 0 || options.width > 100000)
        throw std::invalid_argument("Invalid SlateUI button width");
    detail::IdScope key(ui, id);
    const auto &t = ui.GetTheme();
    const auto &s = ui.Scale();
    const auto measured = meldra::ui::flow::MeasureText(text.data(), text.data() + text.size());
    const float height = std::max(s.Px(t.controlHeight), meldra::ui::flow::FieldHeight());
    const float width = options.width == 0 ? measured.x + s.Px(t.gap * 2) : s.Px(options.width);
    meldra::ui::appearance::PushColor(meldra::ui::ColorRole::Button,
                                      options.selected
                                          ? meldra::ui::appearance::GetColor(meldra::ui::ColorRole::Header)
                                          : meldra::ui::appearance::GetColor(meldra::ui::ColorRole::Button));
    const bool activated = meldra::ui::interaction::Activate("##button", {width, height});
    meldra::ui::appearance::PopColor();
    if (meldra::ui::interaction::Visible())
    {
        const auto p = meldra::ui::flow::ItemMin(), end = meldra::ui::flow::ItemMax();
        auto draw = ui.Runtime().Painter();
        draw->PushClipRect(p, end, true);
        draw->AddText(
            {p.x + std::max(s.Px(t.gap), (width - measured.x) / 2), p.y + (height - measured.y) / 2},
            detail::Color(t.palette.text), text.data(), text.data() + text.size());
        draw->PopClipRect();
    }
    return activated;
}
} // namespace slate_ui
