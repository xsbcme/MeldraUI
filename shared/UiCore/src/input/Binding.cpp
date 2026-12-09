#include <algorithm>
#include <meldra/input/Binding.h>
#include <stdexcept>
namespace meldra::input
{
namespace
{
constexpr std::string_view names[]{
    "None",
    "Tab",
    "Left",
    "Right",
    "Up",
    "Down",
    "PageUp",
    "PageDown",
    "Home",
    "End",
    "Insert",
    "Delete",
    "Backspace",
    "Space",
    "Enter",
    "Escape",
    "Apostrophe",
    "Comma",
    "Minus",
    "Period",
    "Slash",
    "Semicolon",
    "Equal",
    "LeftBracket",
    "Backslash",
    "RightBracket",
    "GraveAccent",
    "CapsLock",
    "ScrollLock",
    "NumLock",
    "PrintScreen",
    "Pause",
    "Keypad0",
    "Keypad1",
    "Keypad2",
    "Keypad3",
    "Keypad4",
    "Keypad5",
    "Keypad6",
    "Keypad7",
    "Keypad8",
    "Keypad9",
    "KeypadDecimal",
    "KeypadDivide",
    "KeypadMultiply",
    "KeypadSubtract",
    "KeypadAdd",
    "KeypadEnter",
    "LeftShift",
    "RightShift",
    "LeftCtrl",
    "RightCtrl",
    "LeftAlt",
    "RightAlt",
    "LeftSuper",
    "RightSuper",
    "Menu",
    "D0",
    "D1",
    "D2",
    "D3",
    "D4",
    "D5",
    "D6",
    "D7",
    "D8",
    "D9",
    "A",
    "B",
    "C",
    "D",
    "E",
    "F",
    "G",
    "H",
    "I",
    "J",
    "K",
    "L",
    "M",
    "N",
    "O",
    "P",
    "Q",
    "R",
    "S",
    "T",
    "U",
    "V",
    "W",
    "X",
    "Y",
    "Z",
    "F1",
    "F2",
    "F3",
    "F4",
    "F5",
    "F6",
    "F7",
    "F8",
    "F9",
    "F10",
    "F11",
    "F12",
    "ModCtrl",
    "ModShift",
    "ModAlt",
    "ModSuper",
};
constexpr std::string_view mouseNames[]{"Left", "Right", "Middle", "X1", "X2"};
static_assert(std::size(names) == static_cast<std::size_t>(Key::ModSuper) + 1);
constexpr std::string_view modifierNames[]{"ctrl", "shift", "alt", "super"};
} // namespace
bool State::Down(Key key) const
{
    const auto index = static_cast<std::size_t>(key);
    return index < keys.size() && keys[index];
}
bool State::Down(MouseButton button) const
{
    const auto index = static_cast<std::size_t>(button);
    return index < mouse.size() && mouse[index];
}
bool State::AnyDown() const
{
    return std::any_of(keys.begin(), keys.end(), [](bool down) { return down; }) ||
           std::any_of(mouse.begin(), mouse.end(), [](bool down) { return down; });
}
Modifiers Modifier(Key key)
{
    switch (key)
    {
    case Key::LeftCtrl:
    case Key::RightCtrl:
        return Modifiers::Ctrl;
    case Key::LeftShift:
    case Key::RightShift:
        return Modifiers::Shift;
    case Key::LeftAlt:
    case Key::RightAlt:
        return Modifiers::Alt;
    case Key::LeftSuper:
    case Key::RightSuper:
        return Modifiers::Super;
    default:
        return Modifiers::None;
    }
}
Modifiers State::HeldModifiers() const
{
    Modifiers result{};
    for (int i = static_cast<int>(Key::LeftShift); i <= static_cast<int>(Key::RightSuper); ++i)
        if (Down(static_cast<Key>(i)))
            result = result | Modifier(static_cast<Key>(i));
    if (Down(Key::ModCtrl))
        result = result | Modifiers::Ctrl;
    if (Down(Key::ModShift))
        result = result | Modifiers::Shift;
    if (Down(Key::ModAlt))
        result = result | Modifiers::Alt;
    if (Down(Key::ModSuper))
        result = result | Modifiers::Super;
    return result;
}
bool Valid(const Binding &binding)
{
    if (static_cast<unsigned>(binding.modifiers) > 15)
        return false;
    if (const auto *key = std::get_if<Key>(&binding.trigger))
        return *key > Key::None && *key < Key::ModCtrl &&
               (Modifier(*key) == Modifiers::None || binding.modifiers == Modifiers::None);
    const auto button = std::get<MouseButton>(binding.trigger);
    return button >= MouseButton::Left && button <= MouseButton::X2;
}
bool Matches(const Binding &binding, const State &state)
{
    if (!Valid(binding) || !state.focused || state.bindingInputBlocked)
        return false;
    const bool down = std::visit([&](auto key) { return state.Down(key); }, binding.trigger);
    auto modifiers = state.HeldModifiers();
    if (const auto *key = std::get_if<Key>(&binding.trigger))
        modifiers =
            static_cast<Modifiers>(static_cast<unsigned>(modifiers) & ~static_cast<unsigned>(Modifier(*key)));
    return down && modifiers == binding.modifiers;
}
std::string_view KeyIdentifier(Key key)
{
    const auto index = static_cast<std::size_t>(key);
    return index < std::size(names) ? names[index] : std::string_view{};
}
std::string BindingIdentifier(const Binding &binding)
{
    if (!Valid(binding))
        throw std::invalid_argument("Invalid input binding");
    std::string result;
    if (const auto *key = std::get_if<Key>(&binding.trigger))
        result = "keyboard:" + std::string(KeyIdentifier(*key));
    else
        result =
            "mouse:" + std::string(mouseNames[static_cast<unsigned>(std::get<MouseButton>(binding.trigger))]);
    for (unsigned i = 0; i < 4; ++i)
        if (Contains(binding.modifiers, static_cast<Modifiers>(1u << i)))
            result += ":" + std::string(modifierNames[i]);
    return result;
}
std::optional<Binding> ParseBinding(std::string_view identifier)
{
    const auto split = identifier.find(':');
    if (split == std::string_view::npos)
        return {};
    const auto device = identifier.substr(0, split);
    identifier.remove_prefix(split + 1);
    const auto end = identifier.find(':');
    const auto trigger = identifier.substr(0, end);
    Binding result;
    if (device == "keyboard")
    {
        const auto found = std::find(std::begin(names), std::end(names), trigger);
        if (found == std::end(names))
            return {};
        result.trigger = static_cast<Key>(found - std::begin(names));
    }
    else if (device == "mouse")
    {
        const auto found = std::find(std::begin(mouseNames), std::end(mouseNames), trigger);
        if (found == std::end(mouseNames))
            return {};
        result.trigger = static_cast<MouseButton>(found - std::begin(mouseNames));
    }
    else
        return {};
    if (end != std::string_view::npos)
    {
        identifier.remove_prefix(end + 1);
        do
        {
            const auto next = identifier.find(':');
            const auto token = identifier.substr(0, next);
            const auto found = std::find(std::begin(modifierNames), std::end(modifierNames), token);
            if (found == std::end(modifierNames))
                return {};
            const auto flag = static_cast<Modifiers>(1u << (found - std::begin(modifierNames)));
            if (Contains(result.modifiers, flag))
                return {};
            result.modifiers = result.modifiers | flag;
            if (next == std::string_view::npos)
                break;
            identifier.remove_prefix(next + 1);
        } while (true);
    }
    return Valid(result) ? std::optional(result) : std::nullopt;
}
} // namespace meldra::input
