#pragma once
#include <array>
#include <optional>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/Select.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Input.h>
#include <violet_ui/widgets/InputNumber.h>
#include <violet_ui/widgets/Keybind.h>
#include <violet_ui/widgets/Slider.h>
#include <violet_ui/widgets/Switch.h>

namespace violet_ui_examples
{
struct SettingsState
{
    std::array<char, 64> name{"Player"};
    bool enabled = true;
    float strength = 0.5f;
    int limit = 20;
    std::optional<int> mode = 1;
    bool saveRequested = false;
    std::optional<meldra::input::Binding> binding = meldra::input::Binding{meldra::input::Key::F2};
};

// Call inside DrawMenu or an active StyleScope and container. State outlives each frame.
inline void DrawSettings(violet_ui::Context &ui, SettingsState &state)
{
    namespace v = violet_ui;
    constexpr v::SelectOption modes[]{{1, "balanced", "Balanced"}, {2, "fast", "Fast"}};
    v::Form(ui, "settings", {}, [&](v::FormContext &form) {
        v::FormItem(form, "name-row", "Name",
                    v::FormItemSlots{.content =
                                         [&](float width) {
                                             v::Input(ui, "name", state.name, width,
                                                      {.placeholder = "Name", .clearable = true});
                                         },
                                     .measure = [&](float width) { return v::MeasureInput(ui, width); }});
        v::FormItem(form, "enabled-row", "Enabled", [&](float) { v::Switch(ui, "enabled", state.enabled); });
        v::FormItem(form, "binding-row", "Activation key",
                    v::FormItemSlots{.content =
                                         [&](float width) {
                                             v::Keybind(ui, "binding", state.binding, width,
                                                        {.language = v::KeybindLanguage::English});
                                         },
                                     .measure = [&](float width) { return v::MeasureKeybind(ui, width); }});
        v::FormItem(
            form, "strength-row", "Strength",
            v::FormItemSlots{
                .content = [&](float width) { v::Slider(ui, "strength", state.strength, 0.f, 1.f, width); },
                .measure = [&](float) { return v::MeasureSlider(ui); }});
        v::FormItem(
            form, "limit-row", "Limit",
            v::FormItemSlots{.content =
                                 [&](float width) {
                                     v::InputNumber(ui, "limit", state.limit, width,
                                                    {.minimum = 1, .maximum = 100, .step = 1});
                                 },
                             .measure = [&](float width) { return v::MeasureInputNumber(ui, width); }});
        v::FormItem(form, "mode-row", "Mode",
                    v::FormItemSlots{.content =
                                         [&](float width) {
                                             v::Select(ui, "mode", modes, state.mode, width,
                                                       {.placeholder = "Choose mode"});
                                         },
                                     .measure = [&](float width) { return v::MeasureSelect(ui, width); }});
    });
    if (v::Button(ui, "save", "Save", {.width = 120, .variant = v::ButtonVariant::Primary}))
        state.saveRequested = true; // The application consumes/resets this request after drawing.
}
} // namespace violet_ui_examples
