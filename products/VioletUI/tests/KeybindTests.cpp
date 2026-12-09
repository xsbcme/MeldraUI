#include <iostream>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/Style.h>
#include <violet_ui/widgets/Keybind.h>

namespace
{
using namespace meldra::input;
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
struct Fixture
{
    meldra::Runtime runtime;
    std::unique_ptr<Context> ui = std::make_unique<Context>(runtime);
    MenuState menu;
    std::optional<Binding> value = Binding{MouseButton::Right};
    KeybindOptions options;
    KeybindResult result;
    std::unique_ptr<Context> second;
    std::optional<Binding> secondValue = Binding{Key::F3};
    KeybindResult secondResult;
    ImVec2 min{}, max{};
    bool show = true, clipped = false;
    bool focusNext = false;
    bool escaped = false, tabbed = false;
    meldra::input::HostEffects effects;
    Fixture()
    {
        ImGui::SetCurrentContext(meldra::engine::NativeContext(runtime));
        ImGui::GetIO().ConfigInputTrickleEventQueue = false;
        Frame();
        Frame();
    }
    void Frame()
    {
        auto frame = runtime.BeginFrame({{96, {1100, 800}, {1920, 1080}}});
        const Page pages[]{{"keys", "Keys", ""}};
        DrawMenu(*ui, "KeybindTest", pages, menu, {96, {1100, 800}, {1920, 1080}},
                 [&](Context &context, int) {
                     escaped = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
                     tabbed = ImGui::IsKeyPressed(ImGuiKey_Tab, false);
                     if (show)
                     {
                         if (clipped)
                             ImGui::SetCursorScreenPos({200, 2000});
                         if (focusNext)
                         {
                             ImGui::SetKeyboardFocusHere();
                             focusNext = false;
                         }
                         result = Keybind(context, "key", value, 260, options);
                         min = ImGui::GetItemRectMin();
                         max = ImGui::GetItemRectMax();
                     }
                     if (second)
                     {
                         StyleScope scope(*second, {96, {1100, 800}, {1920, 1080}});
                         secondResult = Keybind(*second, "key", secondValue, 260);
                     }
                 });
        effects = frame.End().hostEffects;
    }
    void Pointer(float x, float y)
    {
        runtime.Input().Pointer({x, y});
        Frame();
    }
    void Click(float x, float y)
    {
        Pointer(x, y);
        runtime.Input().Button(0, true);
        Frame();
        runtime.Input().Button(0, false);
        Frame();
    }
    void Start()
    {
        Click(min.x + 30, (min.y + max.y) / 2);
        Require(result.started, "Click starts capture, never binds the opening click");
        Frame();
        Require(result.phase == KeybindPhase::Listening, "Released activation arms capture");
    }
    void KeyEvent(Key key, bool down)
    {
        runtime.Input().Keyboard(key, down);
        Frame();
    }
    void Tap(Key key)
    {
        KeyEvent(key, true);
        KeyEvent(key, false);
    }
};
void Values()
{
    for (int i = 1; i < static_cast<int>(Key::ModCtrl); ++i)
    {
        const Binding binding{static_cast<Key>(i)};
        Require(ParseBinding(BindingIdentifier(binding)) == binding, "All named keys round trip");
    }
    Require(!ParseBinding("keyboard:unknown") && !ParseBinding("mouse:5") &&
                !ParseBinding("keyboard:K:ctrl:ctrl") && !ParseBinding("keyboard:K:") &&
                !ParseBinding("keyboard:None") && !ParseBinding("keyboard:ModCtrl"),
            "Unknown, malformed and pseudo-key identifiers are rejected");
    State input;
    input.keys[static_cast<std::size_t>(Key::K)] = true;
    Require(Matches({Key::K}, input), "Plain key matches");
    input.keys[static_cast<std::size_t>(Key::LeftCtrl)] = true;
    Require(!Matches({Key::K}, input) && Matches({Key::K, Modifiers::Ctrl}, input),
            "Modifiers match strictly");
    input.bindingInputBlocked = true;
    Require(!Matches({Key::K, Modifiers::Ctrl}, input), "Capture barrier blocks business matching");
}
void KeyboardAndSameValue()
{
    Fixture f;
    f.Start();
    f.KeyEvent(Key::K, true);
    Require(f.result.phase == KeybindPhase::WaitingRelease && f.value == Binding{MouseButton::Right},
            "Candidate does not replace the accepted value");
    f.KeyEvent(Key::K, false);
    Require(f.result.submitted && f.result.changed && f.value == Binding{Key::K}, "Release commits");
    Require(f.effects.bindingInputBlocked && !f.effects.bindingCapture, "Submit frame stays blocked");
    f.Frame();
    f.Frame();
    f.Start();
    f.Tap(Key::K);
    Require(f.result.submitted && !f.result.changed, "Same binding submits without a settings change");
}
void ChordsAndModifiers()
{
    Fixture f;
    f.Start();
    f.KeyEvent(Key::LeftCtrl, true);
    f.KeyEvent(Key::K, true);
    f.KeyEvent(Key::LeftCtrl, false);
    Require(!f.result.submitted, "Chord waits for its main key release");
    f.KeyEvent(Key::K, false);
    Require(f.value == Binding{Key::K, Modifiers::Ctrl}, "Chord retains modifiers from key down");
    f.Frame();
    f.Frame();
    f.Start();
    f.Tap(Key::RightShift);
    Require(f.value == Binding{Key::RightShift}, "Standalone modifier preserves its side");
}
void CancelClearAndLifecycle()
{
    Fixture f;
    f.Start();
    f.KeyEvent(Key::Escape, true);
    Require(f.result.cancelled && f.value == Binding{MouseButton::Right} && !f.escaped,
            "Escape cancels without leaking to menu shortcuts");
    f.KeyEvent(Key::Escape, false);
    f.Frame();
    f.Frame();
    f.Start();
    f.options.disabled = true;
    f.Frame();
    Require(f.result.cancelled && !f.effects.bindingCapture, "Disabled field releases capture");
    f.options.disabled = false;
    f.Frame();
    f.Frame();
    f.Start();
    f.show = false;
    f.Frame();
    Require(!f.effects.bindingCapture && f.value == Binding{MouseButton::Right},
            "Omitted field releases at end of frame");
    f.show = true;
    f.Frame();
    f.Frame();
    f.Click(f.max.x - 12, (f.min.y + f.max.y) / 2);
    Require(f.result.cleared && f.result.changed && !f.value, "Explicit action clears the binding");
    f.Frame();
    f.Frame();
    f.Start();
    f.runtime.Input().Focus(false);
    f.Frame();
    Require(f.result.cancelled && !f.effects.bindingCapture, "Focus loss cancels capture");
}
void MouseTabAndQuickTap()
{
    Fixture f;
    for (int button = 0; button < 5; ++button)
    {
        f.Start();
        f.runtime.Input().Button(button, true);
        f.Frame();
        f.runtime.Input().Button(button, false);
        f.Frame();
        Require(f.result.submitted && f.value == Binding{static_cast<MouseButton>(button)},
                "All five mouse buttons can be bound");
        f.Frame();
        f.Frame();
    }
    f.Start();
    f.KeyEvent(Key::Tab, true);
    Require(!f.tabbed, "Tab is owned while recording");
    f.KeyEvent(Key::Tab, false);
    Require(f.value == Binding{Key::Tab}, "Tab can be bound");
    f.Frame();
    f.Frame();
    f.Start();
    f.runtime.Input().Keyboard(Key::F2, true);
    f.runtime.Input().Keyboard(Key::F2, false);
    f.Frame();
    Require(f.result.submitted && f.value == Binding{Key::F2}, "Same-frame down/up is not lost");
}
void PoliciesAndOwnership()
{
    Fixture f;
    f.options.readOnly = true;
    f.Click(f.min.x + 30, (f.min.y + f.max.y) / 2);
    Require(!f.effects.bindingCapture, "Read-only cannot record");
    f.options.readOnly = false;
    f.options.allowMouse = false;
    f.Start();
    f.runtime.Input().Button(1, true);
    f.Frame();
    Require(f.result.rejected && f.value == Binding{MouseButton::Right}, "Keyboard-only rejects mouse");
    f.runtime.Input().Button(1, false);
    f.Frame();
    f.Frame();
    f.Tap(Key::F4);
    Require(f.result.submitted && f.value == Binding{Key::F4}, "Can retry after rejected input");
    f.Frame();
    f.Frame();
    f.options.allowMouse = true;
    f.Start();
    f.runtime.Input().Keyboard(Key::ModCtrl, true);
    f.runtime.Input().Keyboard(Key::LeftCtrl, true);
    f.Frame();
    f.KeyEvent(Key::K, true);
    f.runtime.Input().Keyboard(Key::LeftCtrl, false);
    f.runtime.Input().Keyboard(Key::ModCtrl, false);
    f.runtime.Input().Keyboard(Key::K, false);
    f.Frame();
    Require(f.result.submitted && f.value == Binding{Key::K, Modifiers::Ctrl},
            "Host aggregate modifier events preserve chord semantics");
    f.Frame();
    f.Frame();
    f.Start();
    f.runtime.Input().Keyboard(Key::ModShift, true);
    f.runtime.Input().Keyboard(Key::RightShift, true);
    f.Frame();
    f.runtime.Input().Keyboard(Key::RightShift, false);
    f.runtime.Input().Keyboard(Key::ModShift, false);
    f.Frame();
    Require(f.result.submitted && f.value == Binding{Key::RightShift},
            "Standalone modifier commits with host aggregate events");
    f.Frame();
    f.Frame();
    f.second = std::make_unique<Context>(f.runtime);
    f.Start();
    f.Tap(Key::F5);
    Require(f.result.submitted && !f.secondResult.submitted && f.secondValue == Binding{Key::F3},
            "Contexts with identical caller IDs cannot share capture or values");
    f.Frame();
    f.Frame();
    f.Start();
    f.clipped = true;
    f.Frame();
    Require(!f.effects.bindingCapture && f.result.cancelled, "Clipped field releases capture");
    f.clipped = false;
    f.Frame();
    f.Frame();
    f.Start();
    f.ui.reset();
    ImGui::SetCurrentContext(meldra::engine::NativeContext(f.runtime));
    Require(!f.runtime.InputState().bindingCapture, "Context destruction releases the owner");
    f.ui = std::make_unique<Context>(f.runtime);
}
void HeldActivationAndKeyboard()
{
    Fixture f;
    f.KeyEvent(Key::LeftAlt, true);
    f.Click(f.min.x + 30, (f.min.y + f.max.y) / 2);
    Require(f.result.phase == KeybindPhase::Arming, "Initially held keys keep capture disarmed");
    f.KeyEvent(Key::K, true);
    f.KeyEvent(Key::K, false);
    f.KeyEvent(Key::LeftAlt, false);
    f.Frame();
    Require(!f.result.submitted && f.result.phase == KeybindPhase::Listening,
            "Pre-existing input does not become a binding");
    f.Tap(Key::Enter);
    Require(f.result.submitted && f.value == Binding{Key::Enter}, "Enter is bindable while recording");
    f.Frame();
    f.Frame();
    f.Tap(Key::Tab);
    f.focusNext = true;
    f.Frame();
    f.Frame();
    f.KeyEvent(Key::Enter, true);
    Require(f.effects.bindingCapture, "Keyboard navigation activates the focused field");
    f.KeyEvent(Key::Enter, false);
    f.Frame();
    f.Tap(Key::Backspace);
    Require(f.result.submitted && f.value == Binding{Key::Backspace}, "Backspace binds instead of clearing");
}
void CancellationAtCommit()
{
    Fixture f;
    f.Start();
    f.KeyEvent(Key::F6, true);
    f.options.disabled = true;
    f.KeyEvent(Key::F6, false);
    Require(f.result.cancelled && !f.result.submitted && f.value == Binding{MouseButton::Right},
            "Disabling on the release frame cannot commit a hidden candidate");
    f.options.disabled = false;
    f.Frame();
    f.Frame();
    f.Start();
    f.Pointer(f.max.x + 50, f.max.y + 50);
    f.runtime.Input().Button(0, true);
    f.Frame();
    Require(f.result.cancelled && f.effects.bindingInputBlocked, "Outside click cancels and is blocked");
    f.runtime.Input().Button(0, false);
    f.Frame();
}
void BorrowedContext()
{
    auto *native = ImGui::CreateContext();
    {
        auto runtime = meldra::engine::BorrowContext(native);
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1100, 800};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        Context ui(*runtime);
        MenuState menu;
        std::optional<Binding> value;
        KeybindResult result;
        ImVec2 min{}, max{};
        auto frame = [&] {
            ImGui::NewFrame();
            const Page pages[]{{"key", "Key", ""}};
            DrawMenu(ui, "BorrowedKeys", pages, menu, {96, {1100, 800}, {1920, 1080}},
                     [&](Context &context, int) {
                         result = Keybind(context, "value", value, 260);
                         min = ImGui::GetItemRectMin();
                         max = ImGui::GetItemRectMax();
                     });
            ImGui::Render();
        };
        frame();
        frame();
        io.AddMousePosEvent(min.x + 25, (min.y + max.y) / 2);
        frame();
        io.AddMouseButtonEvent(0, true);
        frame();
        io.AddMouseButtonEvent(0, false);
        frame();
        frame();
        io.AddKeyEvent(ImGuiKey_F7, true);
        frame();
        io.AddKeyEvent(ImGuiKey_F7, false);
        frame();
        Require(result.submitted && value == Binding{Key::F7},
                "Borrowed contexts use the same native capture semantics");
    }
    ImGui::DestroyContext(native);
}
} // namespace
int main()
{
    try
    {
        Values();
        KeyboardAndSameValue();
        ChordsAndModifiers();
        CancelClearAndLifecycle();
        MouseTabAndQuickTap();
        PoliciesAndOwnership();
        HeldActivationAndKeyboard();
        CancellationAtCommit();
        BorrowedContext();
        std::cout << "Keybind values, native capture, ownership and lifecycle passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
