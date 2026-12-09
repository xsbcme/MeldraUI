#include <array>
#include <cmath>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>
namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
struct HitRect
{
    ImVec2 min, max;
    ImVec2 Center() const
    {
        return {(min.x + max.x) / 2, (min.y + max.y) / 2};
    }
};
HitRect LastRect()
{
    return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
}
class Fixture
{
  public:
    std::unique_ptr<meldra::Runtime> nativeRuntime;
    Fixture()
    {
        ImGui::CreateContext();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1000, 700};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        // Geometry/input harness: no GPU work is submitted; this flag permits dynamic font measurements.
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<violet_ui::Context>(*nativeRuntime);
        Frame();
        Frame();
    }
    ~Fixture()
    {
        ui.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame()
    {
        ImGui::NewFrame();
        constexpr violet_ui::Page pages[]{{"page", "Test", ""}};
        violet_ui::DrawMenu(*ui, "InteractionTest", pages, menu, {96, {1000, 700}, {1920, 1080}},
                            [&](violet_ui::Context &context, int) {
                                violet_ui::Text("Ordinary page text");
                                pageText = LastRect();
                                if (focusFirst)
                                {
                                    ImGui::SetKeyboardFocusHere();
                                    focusFirst = false;
                                }
                                if (violet_ui::Button(context, "first", "Same caption"))
                                    ++first;
                                button = LastRect();
                                if (violet_ui::Button(context, "second", "Same caption"))
                                    ++second;
                                duplicate = LastRect();
                                violet_ui::Switch(context, "toggle", enabled);
                                toggle = LastRect();
                                violet_ui::Input(context, "text", buffer, 160);
                                input = LastRect();
                                violet_ui::Slider(context, "slider", value, 0, 1, 160);
                                slider = LastRect();
                                ImGui::BeginDisabled();
                                violet_ui::Switch(context, "disabled", disabled);
                                disabledRect = LastRect();
                                ImGui::EndDisabled();
                                // Outside the child clip: visual and native hit testing both exclude this
                                // button.
                                ImGui::SetCursorScreenPos({180, 2000});
                                if (violet_ui::Button(context, "clipped", "Clipped"))
                                    ++clipped;
                            });
        ImGui::Render();
    }
    void Click(HitRect rect)
    {
        auto p = rect.Center();
        auto &io = ImGui::GetIO();
        io.AddMousePosEvent(p.x, p.y);
        Frame();
        io.AddMouseButtonEvent(0, true);
        Frame();
        io.AddMouseButtonEvent(0, false);
        Frame();
    }
    std::unique_ptr<violet_ui::Context> ui;
    violet_ui::MenuState menu;
    int first = 0, second = 0, clipped = 0;
    bool enabled = false, disabled = false, focusFirst = false;
    float value = 0.2f;
    std::array<char, 64> buffer{"Original"};
    HitRect button, duplicate, toggle, input, slider, disabledRect, pageText;
};
void OverflowAndResizeTests()
{
    Fixture f;
    violet_ui::MenuState state;
    violet_ui::MenuOptions options;
    float contentHeight = 100, contentWidth = 0, scrollMax = 0;
    bool reflow = false;
    int draws = 0;
    auto frame = [&] {
        ImGui::GetIO().DisplaySize = {1280, 900};
        ImGui::NewFrame();
        constexpr violet_ui::Page pages[]{{"overflow", "Overflow", ""}};
        violet_ui::DrawMenu(
            *f.ui, "OverflowTest", pages, state, {96, {1280, 900}, {1920, 1080}},
            [&](violet_ui::Context &, int) {
                ++draws;
                contentWidth = ImGui::GetContentRegionAvail().x;
                scrollMax = ImGui::GetScrollMaxY();
                ImGui::Dummy({1, reflow && contentWidth < 616 ? 850 : contentHeight});
            },
            options);
        ImGui::Render();
    };
    auto settle = [&] {
        const auto previousDraws = draws;
        for (int i = 0; i < 4; ++i)
            frame();
        Require(draws - previousDraws == 4, "Overflow measurement never repeats page drawing");
    };
    settle();
    Require(scrollMax == 0, "Fitting content has no vertical overflow");
    const auto fullWidth = contentWidth;
    contentHeight = 900;
    settle();
    Require(scrollMax > 0 && contentWidth == fullWidth,
            "Overlay scrollbar keeps full width on real overflow");
    contentHeight = 100;
    settle();
    Require(scrollMax == 0 && contentWidth == fullWidth, "Shrinking content removes overflow without reflow");
    contentHeight = 320;
    state.placement.size = {600, 320};
    settle();
    Require(scrollMax > 0, "Reducing menu size enables scrolling");
    state.placement.size = {600, 720};
    settle();
    Require(scrollMax == 0, "Growing menu removes overflow");
    reflow = true;
    state.placement.size = {700, 656};
    settle();
    Require(scrollMax > 0 && contentWidth < 616, "Narrow layout scrolls after reflow");
    state.placement.size = {980, 656};
    settle();
    Require(scrollMax == 0 && contentWidth >= 616, "Wide layout returns to fitting rows");
    const auto p = state.placement.position;
    const auto size = state.placement.size;
    const ImVec2 grip{p.x + size.width - 3, p.y + size.height - 3};
    ImGui::GetIO().AddMousePosEvent(grip.x, grip.y);
    frame();
    ImGui::GetIO().AddMouseButtonEvent(0, true);
    frame();
    ImGui::GetIO().AddMousePosEvent(grip.x - 100, grip.y - 60);
    frame();
    ImGui::GetIO().AddMouseButtonEvent(0, false);
    frame();
    Require(std::abs(state.placement.size.width - (size.width - 100)) < 1 &&
                std::abs(state.placement.size.height - (size.height - 60)) < 1,
            "Actual product root resizes through body/scroll descendants");
}
} // namespace
int main()
{
    try
    {
        OverflowAndResizeTests();
        Fixture f;
        const auto initialPosition = f.menu.placement.position;
        auto before = ImGui::GetStyle().WindowPadding;
        f.Click(f.button);
        Require(f.first == 1 && f.second == 0, "Release activation and distinct IDs");
        f.Click(f.duplicate);
        Require(f.first == 1 && f.second == 1, "Repeated captions do not alias state");
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
        f.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
        f.Frame();
        f.focusFirst = true;
        f.Frame();
        f.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, true);
        f.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, false);
        f.Frame();
        Require(f.first == 2, "Keyboard activation preserves button semantics");
        f.Click(f.toggle);
        Require(f.enabled, "Toggle changes caller-owned value");
        f.Click(f.disabledRect);
        Require(!f.disabled, "Disabled widget rejects clicks");
        f.Click(f.input);
        auto &io = ImGui::GetIO();
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(ImGuiKey_A, true);
        f.Frame();
        io.AddKeyEvent(ImGuiKey_A, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        f.Frame();
        io.AddInputCharactersUTF8("Edited");
        f.Frame();
        Require(std::string_view(f.buffer.data()) == "Edited", "Native text selection and input");
        auto p = f.slider.Center();
        // Start on the operable track, to the left of its new read-only numeric badge.
        io.AddMousePosEvent(p.x, p.y);
        f.Frame();
        io.AddMouseButtonEvent(0, true);
        f.Frame();
        io.AddMousePosEvent(f.slider.min.x + 5, p.y);
        f.Frame();
        io.AddMouseButtonEvent(0, false);
        f.Frame();
        Require(f.value < 0.1f, "Continuous slider drag updates value");
        f.Click({{180, 2000}, {280, 2030}});
        Require(f.clipped == 0, "Clipped widgets reject input");
        Require(ImGui::GetStyle().WindowPadding.x == before.x, "Menu restores caller style");
        Require(f.menu.placement.position.x == initialPosition.x &&
                    f.menu.placement.position.y == initialPosition.y,
                "Product controls never move the menu shell");
        const auto text = f.pageText.Center();
        io.AddMousePosEvent(text.x, text.y);
        f.Frame();
        io.AddMouseButtonEvent(0, true);
        f.Frame();
        io.AddMousePosEvent(text.x + 5, text.y + 8);
        f.Frame();
        io.AddMouseButtonEvent(0, false);
        f.Frame();
        Require(f.menu.placement.position.x == initialPosition.x + 5 &&
                    f.menu.placement.position.y == initialPosition.y + 8,
                "Ordinary page content moves the entire product container");
        f.Click(f.button);
        Require(f.first == 3, "Product buttons remain aligned and clickable after the root moves");
        f.menu.placement.Reset();
        f.Frame();
        Require(f.menu.placement.position.x == initialPosition.x &&
                    f.menu.placement.position.y == initialPosition.y,
                "Caller can explicitly reset menu placement");
        std::cout << "Input, IDs, disabled state, clipping and style isolation passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
