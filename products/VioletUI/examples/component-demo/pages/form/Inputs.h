#pragma once
#include <array>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/Keybind.h>

namespace violet_ui::example
{
struct InputsState
{
    std::array<char, 128> text{"Violet UI"}, disabledText{"Disabled input"};
    std::array<char, 128> name{}, secret{"example-password"}, readOnly{"可选择和复制，不能修改"};
    std::array<char, 512> notes{"多行文本\n原生选择、剪贴板和输入法编辑。"};
    int integer = 64, disabledInteger = 32, integerSlider = 40, disabledIntegerSlider = 75;
    int quantity = 3, changes = 0, submissions = 0, edits = 0;
    float decimal = 1.25f, disabledDecimal = .5f, decimalSlider = .65f, disabledDecimalSlider = .35f;
    float amount = 1.25f;
    bool disabled = false, showPassword = false;
    std::optional<meldra::input::Binding> binding = meldra::input::Binding{meldra::input::MouseButton::Right};
    std::optional<meldra::input::Binding> shortcut =
        meldra::input::Binding{meldra::input::Key::K, meldra::input::Modifiers::Ctrl};
    int bindingChanges = 0, bindingSubmissions = 0;
};
void DrawInputs(Context &ui, InputsState &state);
} // namespace violet_ui::example
