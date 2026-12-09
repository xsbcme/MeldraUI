#pragma once
#include <array>
#include <optional>
#include <slate_ui/components/Select.h>
#include <slate_ui/widgets/Button.h>
#include <slate_ui/widgets/Input.h>

namespace slate_ui_examples
{
struct SettingsState
{
    std::array<char, 64> name{"Player"};
    std::optional<int> mode = 1;
    bool saveRequested = false;
};

inline void DrawSettings(slate_ui::Context &ui, SettingsState &state)
{
    auto drawing = ui.Runtime().Draw();
    const float width = ui.Scale().Lu(drawing.AvailablePx().x);
    drawing.Text("Name"); // SlateUI has no standalone Text or FormItem component.
    slate_ui::Input(ui, "name", state.name, width);
    drawing.Gap();
    drawing.Text("Mode");
    constexpr slate_ui::SelectOption modes[]{{1, "balanced", "Balanced"}, {2, "fast", "Fast"}};
    slate_ui::Select(ui, "mode", modes, state.mode, width);
    drawing.Gap();
    if (slate_ui::Button(ui, "save", "Save", {.width = 120}))
        state.saveRequested = true; // Consume/reset in the application after drawing.
}
} // namespace slate_ui_examples
