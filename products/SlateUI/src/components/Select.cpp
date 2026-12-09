#include "style/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <slate_ui/components/Select.h>
#include <slate_ui/widgets/Button.h>
#include <string>
namespace slate_ui
{
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width)
{
    if (!std::isfinite(width) || width < 0 || width > 100000)
        throw std::invalid_argument("Invalid SlateUI select width");
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (!items[i].id || !*items[i].id)
            throw std::invalid_argument("Select needs stable IDs");
        for (size_t j = 0; j < i; ++j)
            if (items[i].value == items[j].value || std::string_view(items[i].id) == items[j].id)
                throw std::invalid_argument("Duplicate select item");
    }
    const auto before = selected;
    detail::IdScope key(ui, id);
    if (width == 0)
        width = std::max(1.f, ui.Scale().Lu(meldra::ui::flow::Available().x));
    auto current = std::find_if(items.begin(), items.end(),
                                [&](const auto &item) { return selected && item.value == *selected; });
    const bool activated =
        Button(ui, "trigger", current == items.end() ? "Select..." : current->label, {.width = width});
    const auto anchor = meldra::overlays::CaptureAnchor();
    meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding,
                                   ui.Scale().Px(ui.GetTheme().gap, ui.GetTheme().gap));
    struct Restore
    {
        ~Restore()
        {
            meldra::ui::appearance::Pop();
        }
    } restore;
    meldra::overlays::FloatingContainer popup(detail::UiAccess::Floating(ui), "options", anchor, activated,
                                                ui.Scale(), {.width = width, .maxHeight = 280});
    if (popup)
    {
        const auto p = meldra::ui::flow::SurfaceOrigin(), size = meldra::ui::flow::SurfaceSize();
        meldra::ui::paint::Current()->AddRectFilled(p, {p.x + size.x, p.y + size.y},
                                                      detail::Color(ui.GetTheme().palette.surface),
                                                      ui.Scale().Px(ui.GetTheme().radius));
        if (ui.GetTheme().borderWidth > 0)
            meldra::ui::paint::Current()->AddRect(
                p, {p.x + size.x, p.y + size.y}, detail::Color(ui.GetTheme().palette.border),
                ui.Scale().Px(ui.GetTheme().radius), ui.Scale().Px(ui.GetTheme().borderWidth));
        for (const auto &item : items)
        {
            detail::IdScope option(ui, item.id);
            const std::string text = std::string(item.label) + "###option";
            meldra::ui::flow::BeginDisabled(item.disabled);
            if (meldra::ui::interaction::Select(text.c_str(), selected && *selected == item.value, {}))
            {
                selected = item.value;
                popup.Close();
            }
            if (selected && *selected == item.value)
                meldra::ui::interaction::DefaultFocus();
            meldra::ui::flow::EndDisabled();
        }
    }
    return selected != before;
}
} // namespace slate_ui
