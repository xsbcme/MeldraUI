#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Checkbox.h>
#include <violet_ui/widgets/Input.h>
#include <violet_ui/widgets/Radio.h>
#include <violet_ui/widgets/Slider.h>
#include <violet_ui/widgets/Switch.h>
#include <violet_ui/widgets/Text.h>
namespace
{
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.05f;
}
struct Rect
{
    ImVec2 min, max;
    ImVec2 Center() const
    {
        return {(min.x + max.x) / 2, (min.y + max.y) / 2};
    }
};
Rect LastRect()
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
        io.DisplaySize = {1200, 900};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<violet_ui::Context>(*nativeRuntime);
        other = std::make_unique<violet_ui::Context>(*nativeRuntime);
    }
    ~Fixture()
    {
        other.reset();
        ui.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame(const std::function<void()> &draw)
    {
        ImGui::NewFrame();
        {
            violet_ui::StyleScope style(*ui, {dpi, {1200, 900}, {1920, 1080}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1100, 800});
            ImGui::Begin("CustomerWindow", nullptr,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
            // Standalone controls do not require DrawMenu, Violet navigation, or a product card.
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int frames = 3)
    {
        for (int i = 0; i < frames; ++i)
            Frame(draw);
    }
    void Move(ImVec2 p, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(p.x, p.y);
        Frame(draw);
    }
    void Mouse(bool down, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMouseButtonEvent(0, down);
        Frame(draw);
    }
    std::unique_ptr<violet_ui::Context> ui, other;
    float dpi = 96;
};
void CompositionTests()
{
    Fixture f;
    auto &ui = *f.ui;
    float measuredHeight = 0, actualHeight = 0, rowHeight = 0;
    int fields = 0, innerContent = 0;
    const auto draw = [&] {
        violet_ui::Form(ui, "composition", {}, [&](violet_ui::FormContext &form) {
            const auto beforeId = ImGui::GetItemID();
            const auto beforeVertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
            const auto measured = violet_ui::MeasureButton(ui, "Apply");
            violet_ui::MeasureSwitch(ui);
            Require(ImGui::GetItemID() == beforeId &&
                        ImGui::GetWindowDrawList()->VtxBuffer.Size == beforeVertices,
                    "Measurement does not submit items or drawing");
            measuredHeight = measured.preferred.height;
            violet_ui::FormItem(form, "row", "A field composed from two independent controls",
                                [&](float width) {
                                    ++fields;
                                    violet_ui::Button(ui, "apply", "Apply", width - 50);
                                    actualHeight = ui.Scale().Lu(ImGui::GetItemRectSize().y);
                                    ImGui::SameLine();
                                    bool enabled = true;
                                    violet_ui::Switch(ui, "toggle", enabled);
                                },
                                {measuredHeight});
            rowHeight = ui.Scale().Lu(ImGui::GetItemRectSize().y);
            violet_ui::Card(ui, "outer", "Container composition", {420, 180}, [&] {
                violet_ui::Card(ui, "inner", "", {300, 100}, [&] {
                    ++innerContent;
                    violet_ui::Text("Content is supplied by the caller");
                    bool enabled = false;
                    violet_ui::Switch(ui, "toggle", enabled);
                });
            });
        });
    };
    f.Settle(draw);
    Require(fields == 3 && innerContent == 3, "Row fields and nested card slots draw exactly once per frame");
    Require(Near(actualHeight, measuredHeight) && rowHeight >= actualHeight,
            "Explicit field measurement reserves the full button height");
    const float initial = measuredHeight;
    f.dpi = 144;
    f.Settle(draw);
    Require(Near(measuredHeight, initial) && Near(actualHeight, initial),
            "DPI changes pixels once, not logical sizing");
    f.dpi = 96;
    f.Settle(draw);
    Require(Near(actualHeight, initial), "Returning to baseline does not accumulate scaling");
    f.Frame([&] {
        ImGui::BeginChild("narrow", {180, 220});
        Rect field;
        const auto origin = ImGui::GetCursorScreenPos();
        violet_ui::Form(ui, "narrow-form", {}, [&](violet_ui::FormContext &form) {
            violet_ui::FormItem(form, "stacked", "A long label that must wrap before the field",
                                [&](float w) {
                                    violet_ui::Button(ui, "field", "A deliberately long button caption", w);
                                    field = LastRect();
                                },
                                {violet_ui::MeasureButton(ui, "").preferred.height});
        });
        const auto row = LastRect();
        Require(field.min.y > origin.y && field.max.y <= row.max.y + 0.1f,
                "Narrow setting rows stack wrapped text and fully contain the field");
        ImGui::EndChild();
    });
}
void StateTests()
{
    Fixture f;
    int first = 0, second = 0;
    bool value = false, disabled = false, focusToggle = false;
    Rect a, b, toggle, disabledToggle;
    const auto draw = [&] {
        if (violet_ui::Button(*f.ui, "same-id", "Same caption"))
            ++first;
        a = LastRect();
        {
            violet_ui::StyleScope scope(*f.other, {f.dpi, {1200, 900}, {1920, 1080}});
            if (violet_ui::Button(*f.other, "same-id", "Same caption"))
                ++second;
            b = LastRect();
        }
        if (focusToggle)
        {
            ImGui::SetKeyboardFocusHere();
            focusToggle = false;
        }
        violet_ui::Switch(*f.ui, "toggle", value);
        toggle = LastRect();
        ImGui::BeginDisabled();
        violet_ui::Switch(*f.ui, "disabled", disabled);
        disabledToggle = LastRect();
        ImGui::EndDisabled();
    };
    f.Settle(draw);
    f.Move(a.Center(), draw);
    f.Mouse(true, draw);
    Require(first == 0, "Press alone does not fire the button");
    f.Move({a.max.x + 60, a.Center().y}, draw);
    f.Mouse(false, draw);
    Require(first == 0, "Release outside cancels activation");
    f.Move(a.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    f.Move(b.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(first == 1 && second == 1, "Contexts isolate identical IDs in the same native window");
    f.Move(toggle.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(value, "Standalone toggle changes only caller data");
    f.Move(disabledToggle.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(!disabled, "Disabled standalone toggle ignores activation");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
    f.Frame(draw);
    focusToggle = true;
    f.Frame(draw);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, true);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, false);
    f.Frame(draw);
    Require(!value, "Toggle preserves native keyboard activation");
}
void StyleAndCaptionTests()
{
    Fixture f;
    ImGui::GetStyle().Alpha = 0.8f;
    ImGui::GetStyle().FramePadding = {17, 19};
    const auto previous = ImGui::GetStyle();
    ImU32 fill = 0;
    Rect button;
    bool disabled = false;
    int alpha = 0;
    const auto draw = [&] {
        ImGui::BeginDisabled(disabled);
        auto *list = ImGui::GetWindowDrawList();
        const int start = list->VtxBuffer.Size;
        violet_ui::Button(*f.ui, "caption", "Very long UTF-8 caption: \xe4\xb8\xad\xe6\x96\x87 ### literal",
                          68);
        button = LastRect();
        fill = 0;
        alpha = 0;
        for (int i = start; i < list->VtxBuffer.Size; ++i)
        {
            const auto color = list->VtxBuffer[i].col;
            const int a = (color >> IM_COL32_A_SHIFT) & 0xff;
            if (!fill && a)
                fill = color;
            alpha = std::max(alpha, a);
        }
        bool captionClip = false;
        for (const auto &command : list->CmdBuffer)
            if (command.ElemCount && command.ClipRect.x >= button.min.x + f.ui->Scale().Px(8) - 0.1f &&
                command.ClipRect.z <= button.max.x - f.ui->Scale().Px(8) + 0.1f)
                captionClip = true;
        Require(captionClip, "Long captions have an independent clip inside button padding");
        ImGui::EndDisabled();
    };
    f.Settle(draw);
    const auto normal = fill;
    const auto normalAlpha = alpha;
    f.Move(button.Center(), draw);
    f.Settle(draw, 12);
    Require(fill != normal, "Hover visibly changes custom button surface");
    const auto hover = fill;
    f.Mouse(true, draw);
    Require(fill != hover, "Holding visibly changes the pressed surface");
    f.Mouse(false, draw);
    disabled = true;
    f.Settle(draw);
    Require(alpha < normalAlpha, "Disabled alpha reaches custom surface and caption");
    Require(Near(ImGui::GetStyle().Alpha, previous.Alpha) &&
                ImGui::GetStyle().FramePadding.x == previous.FramePadding.x,
            "Standalone style scope restores caller alpha and spacing");
    f.Frame([&] {
        ImGui::BeginDisabled();
        const float alphaBefore = ImGui::GetStyle().Alpha;
        {
            violet_ui::StyleScope nested(*f.ui, {96, {1200, 900}, {1920, 1080}});
            Require(Near(ImGui::GetStyle().Alpha, alphaBefore),
                    "Nested scope preserves inherited disabled alpha");
            violet_ui::Button(*f.ui, "nested", "Disabled");
        }
        Require(Near(ImGui::GetStyle().Alpha, alphaBefore), "Nested scope balances disabled state");
        ImGui::EndDisabled();
        const auto empty = violet_ui::MeasureButton(*f.ui, {});
        violet_ui::Button(*f.ui, "tiny", {}, 1);
        Require(Near(ImGui::GetItemRectSize().x, empty.minimum.width), "Minimum width is respected");
        const auto automatic = violet_ui::MeasureButton(*f.ui, "Automatic width measures the full caption");
        violet_ui::Button(*f.ui, "auto", "Automatic width measures the full caption",
                          violet_ui::ButtonOptions{0});
        Require(Near(ImGui::GetItemRectSize().x, automatic.preferred.width),
                "Automatic width matches pure measurement");
    });
}
void FocusFeedbackTests()
{
    Fixture f;
    constexpr ImU32 focusColor = IM_COL32(231, 17, 109, 255);
    constexpr ImU32 selectedColor = IM_COL32(13, 211, 157, 255);
    auto theme = f.ui->GetTheme();
    theme.colors.focus = focusColor;
    theme.colors.accent = selectedColor;
    theme.motion.response = 0;
    f.ui->SetTheme(theme);
    std::array<Rect, 6> bounds;
    std::array<bool, 6> outlined{};
    std::array<char, 32> text{};
    bool toggled = false, checked = false, buttonFocused = false, selectedBorder = false;
    float value = .5f;
    const auto draw = [&] {
        auto *list = ImGui::GetWindowDrawList();
        const auto hasColor = [&](int begin, ImU32 color) {
            for (int i = begin; i < list->VtxBuffer.Size; ++i)
                if (list->VtxBuffer[i].col == color)
                    return true;
            return false;
        };
        for (size_t i = 0; i < bounds.size(); ++i)
        {
            const int begin = list->VtxBuffer.Size;
            switch (i)
            {
            case 0:
                violet_ui::Button(*f.ui, "button", "Action");
                buttonFocused = ImGui::IsItemFocused();
                break;
            case 1:
                violet_ui::Switch(*f.ui, "switch", toggled);
                break;
            case 2:
                violet_ui::Checkbox(*f.ui, "check", "Check", checked);
                break;
            case 3:
                violet_ui::Radio(*f.ui, "radio", "Selected", true);
                break;
            case 4:
                violet_ui::Slider(*f.ui, "slider", value, 0.f, 1.f, 180);
                break;
            case 5:
                violet_ui::Input(*f.ui, "input", text, 180);
                break;
            }
            bounds[i] = LastRect();
            outlined[i] = hasColor(begin, focusColor);
        }
        const int begin = list->VtxBuffer.Size;
        violet_ui::Button(*f.ui, "selected", "Selected", {.selected = true});
        selectedBorder = hasColor(begin, selectedColor);
    };
    const auto noneOutlined = [&] {
        return std::none_of(outlined.begin(), outlined.end(), [](bool visible) { return visible; });
    };
    for (float dpi : {96.f, 144.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle(draw);
        for (size_t i = 0; i < 5; ++i)
        {
            // Hit the slider track rather than its value badge.
            f.Move({bounds[i].min.x + 10, bounds[i].Center().y}, draw);
            f.Mouse(true, draw);
            f.Mouse(false, draw);
            f.Move({1000, 750}, draw);
            f.Settle(draw);
            if (i == 0)
                Require(buttonFocused, "Mouse activation retains the native navigation destination");
            Require(noneOutlined(), "Mouse-operated controls do not retain keyboard focus outlines");
            Require(selectedBorder, "A selected border remains distinct from the keyboard focus outline");
        }
    }
    f.Move(bounds[0].Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
    f.Settle(draw);
    Require(std::count(outlined.begin(), outlined.end(), true) == 1,
            "Tab displays exactly one keyboard focus outline");
    // The first Tab can reveal the remembered mouse destination before advancing it.
    if (outlined[0])
    {
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
        f.Frame(draw);
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
        f.Settle(draw);
    }
    Require(outlined[1], "Subsequent Tab navigation advances to the switch");
    const bool previous = toggled;
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, true);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Space, false);
    f.Frame(draw);
    Require(toggled != previous, "Keyboard activation remains functional with visible focus");
    ImGui::GetIO().AddFocusEvent(false);
    f.Frame(draw);
    Require(noneOutlined(), "Application focus loss hides all product focus outlines");
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    f.Move(bounds[0].Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    f.Move({1000, 750}, draw);
    f.Settle(draw);
    Require(noneOutlined(), "Returning to mouse activation hides the navigation outline");
    f.Move(bounds[5].Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(outlined[5], "Mouse-focused text editing retains its field feedback");
    ImGui::GetIO().AddInputCharactersUTF8("edit");
    f.Frame(draw);
    Require(std::string_view(text.data()) == "edit", "Focused fields still accept text input");
    ImGui::GetIO().AddFocusEvent(false);
    f.Frame(draw);
    Require(noneOutlined(), "An editing field hides its focus feedback when the application loses focus");
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    f.Move({1000, 750}, draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    f.Settle(draw);
    Require(noneOutlined(), "Clicking the background ends editing feedback without leaving an outline");
}
void FormTests()
{
    Fixture f;
    violet_ui::FormOptions options;
    options.labelPosition = violet_ui::LabelPosition::Left;
    options.labelWidth = 120;
    options.itemGap = 18;
    int actions = 0, outsideActions = 0;
    Rect first, second, outside;
    ImVec2 origin;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        violet_ui::Form(*f.ui, "form", options, [&](violet_ui::FormContext &form) {
            violet_ui::FormItem(form, "one", "First",
                                [&](float) {
                                    if (violet_ui::Button(form.Ui(), "action", "Apply"))
                                        ++actions;
                                    first = LastRect();
                                },
                                {violet_ui::MeasureButton(form.Ui(), "Apply").preferred.height});
            violet_ui::FormItem(form, "two", "Second",
                                [&](float) {
                                    violet_ui::Button(form.Ui(), "action", "Apply");
                                    second = LastRect();
                                },
                                {violet_ui::MeasureButton(form.Ui(), "Apply").preferred.height});
            // Explicit child options change presentation but cannot escape an ancestor's disabled scope.
            violet_ui::FormItemOptions top;
            top.labelPosition = violet_ui::LabelPosition::Top;
            Rect overridden;
            const auto itemOrigin = ImGui::GetCursorScreenPos();
            violet_ui::FormItem(
                form, "override", "Top label",
                [&](float) {
                    bool value = false;
                    violet_ui::Switch(form.Ui(), "value", value);
                    overridden = LastRect();
                },
                top);
            Require(Near(overridden.min.x, itemOrigin.x) && overridden.min.y > itemOrigin.y,
                    "Item label options override Form presentation defaults");
        });
        if (violet_ui::Button(*f.ui, "outside", "Outside"))
            ++outsideActions;
        outside = LastRect();
    };
    f.Settle(draw);
    Require(Near(first.min.x - origin.x, 132), "Form label width aligns all child content slots");
    Require(Near(second.min.x, first.min.x) && Near(second.min.y - first.max.y, options.itemGap),
            "Form spacing and shared alignment reach multiple items");
    options.disabled = true;
    f.Frame(draw);
    f.Move(first.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(actions == 0, "Form disabled state prevents descendant actions");
    f.Move(outside.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(outsideActions == 1, "Form disabled state does not leak outside the scope");
    options.disabled = false;
    f.Frame(draw);
    f.Move(first.Center(), draw);
    f.Mouse(true, draw);
    f.Mouse(false, draw);
    Require(actions == 1, "Updating controlled Form options restores interaction");
    options.labelPosition = violet_ui::LabelPosition::Top;
    f.Frame(draw);
    Require(Near(first.min.x, origin.x) && first.min.y > origin.y,
            "Changing parent label position reflows descendants without recreating their IDs");
    f.Frame([&] {
        const float alpha = ImGui::GetStyle().Alpha;
        const auto spacing = ImGui::GetStyle().ItemSpacing;
        try
        {
            violet_ui::Form(*f.ui, "throwing", {true}, [&](violet_ui::FormContext &form) {
                violet_ui::FormItem(form, "field", "Field", [&](float) { throw std::runtime_error("stop"); });
            });
        }
        catch (const std::runtime_error &)
        {
        }
        Require(Near(ImGui::GetStyle().Alpha, alpha) && ImGui::GetStyle().ItemSpacing.y == spacing.y,
                "Interrupted Form callbacks balance their style, identity and disabled scopes");
        int next = 0;
        violet_ui::Card(*f.ui, "slots", {320, 180},
                        {[&] {
                             Require(next++ == 0, "Card header runs first");
                             violet_ui::Text("Header");
                         },
                         [&] {
                             Require(next++ == 1, "Card body runs second");
                             violet_ui::Button(*f.ui, "body", "Body");
                         },
                         [&] {
                             Require(next++ == 2, "Card footer runs last");
                             violet_ui::Text("Footer");
                         }});
        Require(next == 3, "Every provided Card slot runs once");
    });
}
} // namespace
int main()
{
    try
    {
        CompositionTests();
        StateTests();
        StyleAndCaptionTests();
        FocusFeedbackTests();
        FormTests();
        std::cout << "Standalone controls, composition, states, sizing and style isolation passed\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
