#pragma once
#include "Input.h"
#include <array>
#include <optional>
#include <variant>

namespace meldra::input
{
enum class MouseButton
{
    Left,
    Right,
    Middle,
    X1,
    X2
};
enum class Modifiers : unsigned
{
    None = 0,
    Ctrl = 1,
    Shift = 2,
    Alt = 4,
    Super = 8
};
constexpr Modifiers operator|(Modifiers a, Modifiers b)
{
    return static_cast<Modifiers>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}
constexpr bool Contains(Modifiers value, Modifiers flag)
{
    return (static_cast<unsigned>(value) & static_cast<unsigned>(flag)) != 0;
}
struct Binding
{
    std::variant<Key, MouseButton> trigger = Key::None;
    Modifiers modifiers = Modifiers::None;
    auto operator<=>(const Binding &) const = default;
};
// Snapshot of the engine's processed input, not the host queue. Never use Text events as keys.
struct State
{
    std::array<bool, static_cast<std::size_t>(Key::ModSuper) + 1> keys{};
    std::array<bool, 5> mouse{};
    bool focused = true;
    bool textEditing = false;
    bool bindingCapture = false;
    bool bindingInputBlocked = false; // Includes the release barrier after capture/clear/cancel.
    bool Down(Key key) const;
    bool Down(MouseButton button) const;
    bool AnyDown() const;
    Modifiers HeldModifiers() const;
};
Modifiers Modifier(Key key);
bool Valid(const Binding &binding);
// Strict modifier matching. Returns false while unfocused or capture input is being drained.
bool Matches(const Binding &binding, const State &state);
// Stable, locale-independent configuration identifiers; invalid/unknown input is rejected.
std::string_view KeyIdentifier(Key key);
std::string BindingIdentifier(const Binding &binding);
std::optional<Binding> ParseBinding(std::string_view identifier);
} // namespace meldra::input
