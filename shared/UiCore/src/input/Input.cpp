#include <meldra/input/Input.h>
#include <stdexcept>
#include <utility>
namespace meldra::input
{
void InputQueue::Button(int index, bool down)
{
    if (index < 0 || index >= 5)
        throw std::invalid_argument("Pointer button must be 0..4");
    Event e;
    e.type = EventType::Button;
    e.button = index;
    e.down = down;
    events_.push_back(e);
}
void InputQueue::Keyboard(Key key, bool down)
{
    if (key == Key::None || key > Key::ModSuper)
        throw std::invalid_argument("Invalid keyboard key");
    Event e;
    e.type = EventType::Keyboard;
    e.key = key;
    e.down = down;
    events_.push_back(e);
}
void InputQueue::Text(std::string_view utf8)
{
    Event e;
    e.type = EventType::Text;
    e.text = utf8;
    events_.push_back(std::move(e));
}
std::vector<Event> InputQueue::Take()
{
    return std::exchange(events_, {});
}
void InputQueue::Take(std::vector<Event> &destination)
{
    destination.clear();
    events_.swap(destination);
}
} // namespace meldra::input
