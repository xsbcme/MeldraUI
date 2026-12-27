#pragma once
#include <meldra/core/Types.h>
#include <string>
#include <string_view>
#include <vector>
namespace meldra::input
{
enum class Key
{
    None,
    Tab,
    Left,
    Right,
    Up,
    Down,
    PageUp,
    PageDown,
    Home,
    End,
    Insert,
    Delete,
    Backspace,
    Space,
    Enter,
    Escape,
    Apostrophe,
    Comma,
    Minus,
    Period,
    Slash,
    Semicolon,
    Equal,
    LeftBracket,
    Backslash,
    RightBracket,
    GraveAccent,
    CapsLock,
    ScrollLock,
    NumLock,
    PrintScreen,
    Pause,
    Keypad0,
    Keypad1,
    Keypad2,
    Keypad3,
    Keypad4,
    Keypad5,
    Keypad6,
    Keypad7,
    Keypad8,
    Keypad9,
    KeypadDecimal,
    KeypadDivide,
    KeypadMultiply,
    KeypadSubtract,
    KeypadAdd,
    KeypadEnter,
    LeftShift,
    RightShift,
    LeftCtrl,
    RightCtrl,
    LeftAlt,
    RightAlt,
    LeftSuper,
    RightSuper,
    Menu,
    D0,
    D1,
    D2,
    D3,
    D4,
    D5,
    D6,
    D7,
    D8,
    D9,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    ModCtrl,
    ModShift,
    ModAlt,
    ModSuper
};
enum class EventType
{
    Pointer,
    Button,
    Wheel,
    Keyboard,
    Text,
    Focus
};
struct Event
{
    EventType type{};
    Vec2 vector{};
    Key key = Key::None;
    int button = 0;
    bool down = false;
    std::string text;
};
// UI-thread queue. All events, including text, own their payload until the frame consumes it.
class InputQueue
{
  public:
    void Pointer(Vec2 pixels)
    {
        events_.push_back({EventType::Pointer, pixels});
    }
    void Button(int index, bool down);
    void Wheel(Vec2 delta)
    {
        events_.push_back({EventType::Wheel, delta});
    }
    void Keyboard(Key key, bool down);
    void Text(std::string_view utf8);
    // Focus loss cancels held input and pending engine events preceding it, including trickled text/clicks.
    void Focus(bool focused)
    {
        Event e;
        e.type = EventType::Focus;
        e.down = focused;
        events_.push_back(e);
    }
    std::vector<Event> Take();
    // Consume in order, exchanging storage with a caller-owned reusable buffer.
    // Previous destination events are discarded; their capacity returns to this queue.
    void Take(std::vector<Event> &destination);

  private:
    std::vector<Event> events_;
};
enum class Cursor
{
    Arrow,
    Text,
    ResizeAll,
    ResizeVertical,
    ResizeHorizontal,
    ResizeDiagonal1,
    ResizeDiagonal2,
    Hand,
    Forbidden,
    Hidden
};
struct HostEffects
{
    bool wantsPointer = false, wantsKeyboard = false, wantsText = false;
    bool bindingCapture = false, bindingInputBlocked = false;
    Cursor cursor = Cursor::Arrow;
    bool imeVisible = false;
    Vec2 imePositionPx{};
    float imeLineHeightPx = 0;
};
} // namespace meldra::input
