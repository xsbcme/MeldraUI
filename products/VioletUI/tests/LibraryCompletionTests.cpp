#include "detail/PopupSurface.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <violet_ui/Style.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/components/Dropdown.h>
#include <violet_ui/components/Empty.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/Loading.h>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/components/Select.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/IconButton.h>
#include <violet_ui/widgets/Input.h>
#include <violet_ui/widgets/InputNumber.h>
#include <violet_ui/widgets/Textarea.h>
namespace
{
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
void Reject(const std::function<void()> &call)
{
    bool rejected = false;
    try
    {
        call();
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Invalid component configuration must be rejected");
}
bool Near(float a, float b)
{
    return std::abs(a - b) <= 1.1f;
}
struct Fixture
{
    std::unique_ptr<meldra::Runtime> nativeRuntime;
    std::unique_ptr<Context> ui, other;
    float dpi = 96;
    Fixture()
    {
        ImGui::CreateContext();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1600, 1200};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigInputTrickleEventQueue = false;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*nativeRuntime);
        other = std::make_unique<Context>(*nativeRuntime);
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
            StyleScope style(*ui, {dpi, {1600, 1200}, {1600, 1200}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1400, 1100});
            ImGui::Begin("LibraryCompletionTests", nullptr,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoTitleBar);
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
    void Click(ImVec2 p, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(p.x, p.y);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        Frame(draw);
        Settle(draw);
    }
    void Key(ImGuiKey key, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame(draw);
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame(draw);
    }
    void ReplaceText(const char *text, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
        Key(ImGuiKey_A, draw);
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
        Frame(draw);
        ImGui::GetIO().AddInputCharactersUTF8(text);
        Frame(draw);
    }
};
void Inputs()
{
    Fixture f;
    std::array<char, 128> buffer{"initial"};
    InputOptions options{.placeholder = "name", .clearable = true};
    ImVec2 origin;
    InputResult result;
    int changes = 0, submissions = 0, clears = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        result = Input(*f.ui, "text", buffer, 240, options);
        changes += result.changed;
        submissions += result.submitted;
        clears += result.cleared;
    };
    f.Settle(draw);
    f.Click({origin.x + 20, origin.y + 13}, draw);
    f.ReplaceText("updated", draw);
    Require(std::string_view(buffer.data()) == "updated" && changes > 0 && submissions == 0,
            "Input edits without submitting");
    f.Key(ImGuiKey_Enter, draw);
    Require(submissions == 1, "Enter submits once independently of buffer changes");
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(buffer[0] == '\0' && clears == 1, "Composed clear button clears once");
    buffer[0] = 'x';
    buffer[1] = '\0';
    options.readOnly = true;
    f.Settle(draw);
    f.Click({origin.x + 20, origin.y + 13}, draw);
    f.ReplaceText("cannot-edit", draw);
    f.Key(ImGuiKey_Enter, draw);
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(std::string_view(buffer.data()) == "x" && submissions == 1 && clears == 1,
            "Read-only permits neither editing, submission nor clear");
    options.readOnly = false;
    options.disabled = true;
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(buffer[0] == 'x', "Disabled clear respects native ownership");
    std::array<char, 256> multiline{};
    const auto area = [&] {
        origin = ImGui::GetCursorScreenPos();
        Textarea(*f.ui, "area", multiline, 300, {.height = 120});
    };
    f.Settle(area);
    f.Click({origin.x + 25, origin.y + 15}, area);
    f.ReplaceText("first", area);
    f.Key(ImGuiKey_Enter, area);
    ImGui::GetIO().AddInputCharactersUTF8("second");
    f.Frame(area);
    Require(std::string_view(multiline.data()) == "first\nsecond", "Textarea retains native newline editing");
    f.Frame([&] {
        std::array<char, 4> unterminated{'x', 'x', 'x', 'x'};
        Reject([&] { Input(*f.ui, "invalid", unterminated, 100); });
        Reject([&] { Textarea(*f.ui, "invalid", buffer, 100, {.height = 0}); });
    });
}
void Numbers()
{
    Fixture f;
    ImVec2 origin;
    int count = 3, changes = 0;
    InputNumberOptions options{.minimum = 0, .maximum = 4, .step = 1};
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        changes += InputNumber(*f.ui, "count", count, 240, options);
    };
    f.Settle(draw);
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(count == 4 && changes == 1, "Step buttons change the caller value once");
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(count == 4 && changes == 1, "Maximum disables increment");
    options.readOnly = true;
    f.Click({origin.x + 189, origin.y + 15}, draw);
    Require(count == 4, "Read-only prevents decrement");
    float amount = 1.25f;
    InputNumberOptions floats{.commitOnEnter = true, .minimum = 0, .maximum = 100, .precision = 2};
    const auto edit = [&] {
        origin = ImGui::GetCursorScreenPos();
        InputNumber(*f.ui, "amount", amount, 240, floats);
    };
    f.Settle(edit);
    f.Click({origin.x + 25, origin.y + 13}, edit);
    f.ReplaceText("4.126", edit);
    Require(amount == 1.25f, "Float draft does not leak before Enter");
    f.Key(ImGuiKey_Enter, edit);
    Require(std::abs(amount - 4.13f) < .0001f, "Float Enter commits with requested precision");
    f.Click({origin.x + 25, origin.y + 13}, edit);
    f.ReplaceText("50", edit);
    f.Key(ImGuiKey_Escape, edit);
    Require(std::abs(amount - 4.13f) < .0001f, "Escape leaves the caller float unchanged");
    f.Click({origin.x + 25, origin.y + 13}, edit);
    f.ReplaceText("200", edit);
    f.Key(ImGuiKey_Enter, edit);
    Require(amount == 100, "Committed values clamp to explicit bounds");
    f.Click({origin.x + 25, origin.y + 13}, edit);
    f.ReplaceText("1e1000", edit);
    f.Key(ImGuiKey_Enter, edit);
    Require(amount == 100, "Nonrepresentable float drafts cannot corrupt values");
    f.Frame([&] {
        Reject([&] { InputNumber(*f.ui, "bad", count, 200, {.minimum = 5, .maximum = 1}); });
        Reject([&] { InputNumber(*f.ui, "bad", count, 200, {.step = .5}); });
        Reject([&] { InputNumber(*f.ui, "bad", amount, 200, {.precision = 10}); });
    });
}
void Choices()
{
    Fixture f;
    constexpr SelectOption items[]{{1, "one", "One"}, {2, "two", "Two"}, {3, "disabled", "Locked", true}};
    std::optional<int> selected;
    SelectOptions options{.clearable = true};
    ImVec2 origin;
    int changes = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        changes += Select(*f.ui, "select", items, selected, 240, options);
    };
    f.Settle(draw);
    f.Click({origin.x + 30, origin.y + 13}, draw);
    f.Click({origin.x + 40, origin.y + 91}, draw);
    Require(selected == 2 && changes == 1, "Select chooses a real native popup option");
    f.Click({origin.x + 30, origin.y + 13}, draw);
    f.Click({origin.x + 40, origin.y + 123}, draw);
    Require(selected == 2 && changes == 1, "Disabled option cannot replace selection");
    f.Key(ImGuiKey_Escape, draw);
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(!selected && changes == 2, "Select clear returns to the explicit empty state");
    for (float dpi : {144.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle(draw);
        const float scale = dpi / 96;
        f.Click({origin.x + 30 * scale, origin.y + 13 * scale}, draw);
        f.Click({origin.x + 40 * scale, origin.y + 91 * scale}, draw);
        Require(selected == 2, "Select popup hit areas follow DPI");
        selected.reset();
    }
    options.readOnly = true;
    selected = 1;
    f.Settle(draw);
    f.Click({origin.x + 225, origin.y + 15}, draw);
    Require(selected == 1, "Read-only select preserves its value");
    options.readOnly = false;
    const auto ancestor = [&] {
        ImGui::BeginDisabled();
        draw();
        ImGui::EndDisabled();
    };
    f.Click({origin.x + 225, origin.y + 15}, ancestor);
    Require(selected == 1, "Select cannot override ancestor disabled");
    constexpr DropdownItem actions[]{{10, "locked", "Locked", true},
                                     {20, "run", "Run", false, false, IconName::Check}};
    std::optional<int> action;
    int activations = 0;
    const auto menu = [&] {
        origin = ImGui::GetCursorScreenPos();
        action =
            Dropdown(*f.ui, "actions", actions, [&] { return Button(*f.ui, "trigger", "Actions", 140); });
        if (action)
        {
            Require(*action == 20, "Dropdown returns the command value");
            ++activations;
        }
    };
    f.Settle(menu);
    f.Click({origin.x + 30, origin.y + 15}, menu);
    f.Click({origin.x + 40, origin.y + 95}, menu);
    Require(activations == 1 && !action, "Dropdown action is emitted once, not retained as selected state");
    f.Frame([&] {
        constexpr SelectOption bad[]{{1, "same", "A"}, {2, "same", "B"}};
        Reject([&] { Select(*f.ui, "bad", bad, selected, 200); });
        Require(selected == 1, "Invalid options are rejected before caller data changes");
    });
}
void LargeSelectionValidation()
{
    Fixture f;
    for (const int count : {16, 17, 10000})
    {
        std::vector<std::string> ids;
        ids.reserve(count);
        for (int i = 0; i < count; ++i)
            ids.push_back("option-" + std::to_string(count - i));
        std::vector<SelectOption> items;
        for (int i = 0; i < count; ++i)
            items.push_back({count - i, ids[i].c_str(), "Choice"});
        std::optional<int> selected = 7;
        f.Frame([&] {
            Select(*f.ui, "large", items, selected, 200);
            const auto original = items.back();
            items.back().value = items.front().value;
            Reject([&] { Select(*f.ui, "bad-value", items, selected, 200); });
            items.back() = original;
            // Equal contents at different addresses must still be rejected.
            auto duplicate = ids.front();
            items.back().id = duplicate.c_str();
            Reject([&] { Select(*f.ui, "bad-id", items, selected, 200); });
            items.back().id = "";
            Reject([&] { Select(*f.ui, "empty-id", items, selected, 200); });
            items.back().id = nullptr;
            Reject([&] { Select(*f.ui, "null-id", items, selected, 200); });
            items.back() = original;
            Select(*f.ui, "restored", items, selected, 200);
            Require(selected == 7, "Large-list validation preserves caller values");
        });
    }
}
void SelectPopupWidth()
{
    Fixture f;
    constexpr ImU32 surface = IM_COL32(17, 221, 133, 255);
    constexpr SelectOption items[]{{1, "one", "One"},   {2, "two", "Two"},   {3, "three", "Three"},
                                   {4, "four", "Four"}, {5, "five", "Five"}, {6, "six", "Six"}};
    std::optional<int> selected;
    for (float padding : {0.f, 12.f, 32.f})
        for (bool clearable : {false, true})
            for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
                for (float width : {1.f, 240.f})
                {
                    auto theme = f.ui->GetTheme();
                    theme.colors.popoverSurface = surface;
                    theme.components.popover.padding = padding;
                    f.ui->SetTheme(theme);
                    f.dpi = dpi;
                    ImVec2 origin;
                    float triggerWidth = 0;
                    const auto draw = [&] {
                        origin = ImGui::GetCursorScreenPos();
                        const auto measured = MeasureSelect(*f.ui, width, {.clearable = clearable});
                        Select(*f.ui, "width", items, selected, width,
                               {.maxHeight = 120, .clearable = clearable});
                        Require(Near(ImGui::GetItemRectSize().x, f.ui->Scale().Px(measured.preferred.width)),
                                "Narrow Select allocation agrees with pure measurement");
                        triggerWidth = f.ui->Scale().Px(measured.preferred.width);
                        if (clearable && width == 240)
                            triggerWidth -=
                                MeasureIconButton(*f.ui).preferred.width * f.ui->Scale().Factor() +
                                ImGui::GetStyle().ItemSpacing.y;
                    };
                    f.Settle(draw);
                    f.Click({origin.x + 15, origin.y + 10}, draw);
                    f.Settle(draw);
                    const auto popup = test_detail::PopupBounds(surface);
                    Require(Near(popup.x, origin.x) && Near(popup.z, origin.x + triggerWidth),
                            "Select popup outer frame matches its trigger with DPI, padding and scrolling");
                    f.Key(ImGuiKey_Escape, draw);
                    Require(!selected, "Opening and dismissing a select does not change its value");
                }
}
void Keyboard()
{
    Fixture f;
    std::optional<int> selected;
    constexpr SelectOption items[]{{1, "one", "One"}, {2, "two", "Two"}};
    const auto draw = [&] { Select(*f.ui, "keys", items, selected, 240); };
    f.Settle(draw);
    f.Key(ImGuiKey_Tab, draw);
    f.Key(ImGuiKey_Space, draw);
    f.Settle(draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(selected == 1, "Select opens and selects with native keyboard navigation");
    f.Key(ImGuiKey_Space, draw);
    f.Settle(draw);
    f.Key(ImGuiKey_Escape, draw);
    Require(selected == 1, "Escape closes the popup without changing selection");
}
void FeedbackAndComposition()
{
    Fixture f;
    int actions = 0, calls = 0;
    bool active = true, blocking = true;
    ImVec2 origin, button;
    const auto loading = [&] {
        origin = ImGui::GetCursorScreenPos();
        const float alpha = ImGui::GetStyle().Alpha;
        Loading(*f.ui, "loading", {300, 140}, active,
                [&] {
                    ++calls;
                    const auto p = ImGui::GetCursorScreenPos();
                    button = {p.x + 50, p.y + 15};
                    if (Button(*f.ui, "content", "Action", 100))
                        ++actions;
                },
                {.blocking = blocking});
        Require(ImGui::GetStyle().Alpha == alpha, "Loading restores disabled alpha after content");
    };
    f.Settle(loading);
    Require(calls == 3, "Loading calls content once per visible frame");
    f.Click(button, loading);
    Require(actions == 0, "Blocking loading disables content interaction");
    blocking = false;
    f.Settle(loading);
    f.Click(button, loading);
    Require(actions == 1, "Nonblocking loading keeps overlay input-transparent");
    active = false;
    f.Settle(loading);
    f.Click(button, loading);
    Require(actions == 2, "Removing loading restores normal interaction");
    int slotCalls = 0;
    f.Frame([&] {
        const auto before = ImGui::GetCursorScreenPos();
        const auto measured =
            MeasureAlert(*f.ui, "Warning", "A long description that wraps inside a narrow panel.", 220,
                         {.closable = true});
        Require(ImGui::GetCursorScreenPos().y == before.y, "Alert measurement has no cursor side effects");
        Alert(*f.ui, "alert", "Warning", "A long description that wraps inside a narrow panel.",
              {.tone = TextTone::Warning, .width = 220, .closable = true});
        Require(Near(ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y, measured.preferred.height),
                "Alert measure and draw use the same wrapping geometry");
        const auto empty = MeasureEmpty(*f.ui, 220);
        Empty(*f.ui, "empty", {.width = 220});
        Require(Near(ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y, empty.preferred.height),
                "Default Empty measurement matches drawing");
        Empty(*f.ui, "custom", {.width = 220},
              {.illustration =
                   [&](float) {
                       ++slotCalls;
                       Icon(*f.ui, IconName::Search);
                   },
               .actions =
                   [&](float) {
                       ++slotCalls;
                       Button(*f.ui, "retry", "Retry");
                   }});
        Require(slotCalls == 2, "Empty does not replay borrowed slots to measure");
        int contentCalls = 0;
        float normalHeight = 0, errorHeight = 0;
        Form(*f.ui, "form", {}, [&](FormContext &form) {
            FormItem(form, "normal", "Name", [&](float) {
                ++contentCalls;
                ImGui::Dummy({100, 26});
            });
            normalHeight = ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y;
            const auto border = ImGui::GetStyleColorVec4(ImGuiCol_Border);
            FormItem(form, "error", "Name",
                     [&](float w) {
                         ++contentCalls;
                         Require(ImGui::GetStyleColorVec4(ImGuiCol_Border).x != border.x,
                                 "FormItem status scopes native field appearance");
                         std::array<char, 16> data{};
                         Input(*f.ui, "value", data, std::max(1.f, w));
                     },
                     {.required = true, .status = FieldStatus::Error, .message = "Name is required"});
            errorHeight = ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y;
            Require(ImGui::GetStyleColorVec4(ImGuiCol_Border).x == border.x,
                    "Field status restores the enclosing appearance");
        });
        Require(contentCalls == 2 && errorHeight > normalHeight,
                "FormItem reserves message height without replaying fields");
    });
    int selected = 1;
    const NavigationItem items[]{{1, "one", "Overview", IconName::Grid},
                                 {2, "two", "Settings", IconName::Settings},
                                 {3, "lock", "Locked", IconName::Folder, true}};
    const auto nav = [&] {
        origin = ImGui::GetCursorScreenPos();
        NavigationMenu(*f.ui, "navigation", items, selected, 300);
    };
    f.Settle(nav);
    f.Click({origin.x + 50, origin.y + 48 + 10 + 24}, nav);
    Require(selected == 2, "Public navigation operates outside the menu shell");
    f.Click({origin.x + 50, origin.y + 2 * (48 + 10) + 24}, nav);
    Require(selected == 2, "Navigation item disabled is respected");
    auto theme = f.ui->GetTheme();
    theme.components.icon.size = 0.f;
    Reject([&] { f.ui->SetTheme(theme); });
    f.Frame([&] {
        Reject([&] { Icon(*f.ui, static_cast<IconName>(100)); });
        Reject([&] { MeasureSpinner(*f.ui, {.speed = -1}); });
    });
}
} // namespace
int main()
{
    try
    {
        Inputs();
        Numbers();
        Choices();
        LargeSelectionValidation();
        SelectPopupWidth();
        Keyboard();
        FeedbackAndComposition();
        std::cout << "Library completion checks passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
