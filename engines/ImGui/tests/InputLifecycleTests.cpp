#include <cstdio>
#include <imgui_internal.h>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>

namespace
{
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
void QueueStorage()
{
    meldra::input::InputQueue queue;
    std::vector<meldra::input::Event> destination;
    for (int frame = 0; frame < 8; ++frame)
    {
        queue.Pointer({float(frame), 2});
        queue.Text("owned payload");
        queue.Focus(frame % 2 == 0);
        queue.Take(destination);
        Require(destination.size() == 3 && destination[0].vector.x == frame &&
                    destination[1].text == "owned payload" && destination[2].down == (frame % 2 == 0),
                "Reused input buffers preserve event order and owned text");
    }
    queue.Take(destination);
    Require(destination.empty(), "A drain never replays the old destination");
    queue.Text("independent");
    auto taken = queue.Take();
    queue.Text("next");
    queue.Take(destination);
    Require(taken[0].text == "independent" && destination[0].text == "next",
            "Owning Take retains its independent lifetime with the reusable overload");
}
void Tests()
{
    meldra::Runtime runtime;
    const meldra::FrameInfo info{{96, {640, 480}, {640, 480}}};
    auto *context = meldra::engine::NativeContext(runtime);
    auto &input = runtime.Input();
    input.Focus(true);
    input.Pointer({40, 40});
    input.Button(0, true);
    input.Button(0, false);
    input.Keyboard(meldra::input::Key::A, true);
    input.Keyboard(meldra::input::Key::A, false);
    input.Text("stale");
    input.Wheel({0, 3});
    {
        auto frame = runtime.BeginFrame(info);
        Require(context->InputEventsQueue.Size > 0, "Fixture did not leave native trickled input");
        frame.End();
    }
    // Both an older native backlog and newly queued host input must be cancelled by focus loss.
    input.Text("also stale");
    input.Button(1, true);
    input.Focus(false);
    {
        auto frame = runtime.BeginFrame(info);
        Require(context->InputEventsQueue.empty(), "Focus loss retained a native input backlog");
        Require(!runtime.InputState().focused && !runtime.InputState().AnyDown(),
                "Focus loss retained held input");
        Require(ImGui::GetIO().InputQueueCharacters.empty() && ImGui::GetIO().MouseWheel == 0,
                "Focus loss retained text or wheel input");
        frame.End();
    }
    input.Focus(true);
    for (int i = 0; i < 4; ++i)
    {
        auto frame = runtime.BeginFrame(info);
        Require(runtime.InputState().focused && !runtime.InputState().AnyDown(),
                "Restoration replayed held input");
        Require(!ImGui::IsMouseClicked(0) && !ImGui::IsMouseClicked(1) && !ImGui::IsKeyPressed(ImGuiKey_A) &&
                    ImGui::GetIO().InputQueueCharacters.empty() && ImGui::GetIO().MouseWheel == 0,
                "Restoration replayed a click, key, text or wheel event");
        frame.End();
    }
    // A real event after reactivation must still work, including same-batch focus transitions.
    input.Focus(false);
    input.Focus(true);
    input.Keyboard(meldra::input::Key::B, true);
    input.Text("fresh");
    {
        auto frame = runtime.BeginFrame(info);
        Require(runtime.InputState().focused && ImGui::IsKeyPressed(ImGuiKey_B),
                "Fresh input after focus restoration was lost");
        Require(ImGui::GetIO().InputQueueCharacters.Size == 5, "Fresh text after restoration was lost");
        frame.End();
    }
}
} // namespace
int main()
{
    try
    {
        QueueStorage();
        Tests();
        std::puts("Input lifecycle tests passed");
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Input lifecycle test failed: %s\n", error.what());
        return 1;
    }
}
