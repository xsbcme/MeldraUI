#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Badge.h>
#include <violet_ui/components/CheckboxGroup.h>
#include <violet_ui/components/Collapse.h>
#include <violet_ui/components/RadioGroup.h>
#include <violet_ui/components/Tabs.h>
#include <violet_ui/containers/Card.h>

namespace
{
using namespace violet_ui;
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.1f;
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
        io.DisplaySize = {1600, 1200};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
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
            StyleScope scope(*ui, {dpi, {1600, 1200}, {1920, 1200}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1200, 1000});
            ImGui::Begin("Standalone", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int count = 3)
    {
        for (int i = 0; i < count; ++i)
            Frame(draw);
    }
    void Move(ImVec2 point, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame(draw);
    }
    void Mouse(bool down, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMouseButtonEvent(0, down);
        Frame(draw);
    }
    void Click(ImVec2 point, const std::function<void()> &draw)
    {
        Move(point, draw);
        Mouse(true, draw);
        Mouse(false, draw);
    }
    void Key(ImGuiKey key, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame(draw);
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame(draw);
    }
    std::unique_ptr<Context> ui, other;
    float dpi = 96;
};
void Choices()
{
    Fixture f;
    bool value = false, isolated = false, disabled = false, half = true, focus = false;
    int changes = 0, radioChanges = 0;
    bool radio = false;
    Rect a, b, r;
    const auto draw = [&] {
        if (focus)
        {
            ImGui::SetKeyboardFocusHere();
            focus = false;
        }
        changes +=
            Checkbox(*f.ui, "same", "Repeated label", value, {.disabled = disabled, .indeterminate = half});
        a = LastRect();
        {
            StyleScope scope(*f.other, {f.dpi, {1600, 1200}, {1920, 1200}});
            Checkbox(*f.other, "same", "Repeated label", isolated);
            b = LastRect();
        }
        if (Radio(*f.ui, "radio", "Repeated label", radio))
        {
            radio = true;
            ++radioChanges;
        }
        r = LastRect();
    };
    f.Settle(draw);
    f.Move(a.Center(), draw);
    f.Mouse(true, draw);
    Require(!value && changes == 0, "Checkbox waits for release");
    f.Move({a.max.x + 50, a.Center().y}, draw);
    f.Mouse(false, draw);
    Require(!value, "Checkbox cancels release outside");
    f.Click(a.Center(), draw);
    Require(value && !isolated && changes == 1, "Indeterminate checkbox toggles only its caller value");
    half = false;
    f.Click(b.Center(), draw);
    Require(value && isolated, "Separate Context instances isolate repeated choice IDs");
    disabled = true;
    f.Frame(draw);
    f.Click(a.Center(), draw);
    Require(value && changes == 1, "Disabled checkbox ignores clicks");
    disabled = false;
    f.Key(ImGuiKey_Tab, draw);
    focus = true;
    f.Settle(draw);
    f.Key(ImGuiKey_Space, draw);
    Require(!value && changes == 2, "Checkbox supports native keyboard activation");
    f.Click(r.Center(), draw);
    f.Click(r.Center(), draw);
    Require(radio && radioChanges == 1, "Radio reports only transitions to selected");
}
void Groups()
{
    Fixture f;
    std::vector<int> values{99};
    int selected = 99;
    bool disabled = false, narrow = false;
    const std::array checks{CheckboxOption{1, "first", "First choice"},
                            CheckboxOption{2, "second", "Second choice"},
                            CheckboxOption{3, "locked", "Locked choice", true}};
    const std::array radios{RadioOption{1, "first", "First choice"},
                            RadioOption{2, "second", "Second choice"}};
    ImVec2 checkOrigin, radioOrigin;
    float checkHeight = 0, radioHeight = 0, actual = 0, measured = 0;
    const auto draw = [&] {
        ImGui::BeginChild("choices", {narrow ? 90.f : 500.f, 600});
        const float width = f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x);
        const auto previous = ImGui::GetItemID();
        const auto vertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        measured = MeasureCheckboxGroup(*f.ui, checks, width, {.vertical = true}).preferred.height;
        Require(previous == ImGui::GetItemID() && vertices == ImGui::GetWindowDrawList()->VtxBuffer.Size,
                "Group measurement does not submit an item or vertices");
        checkOrigin = ImGui::GetCursorScreenPos();
        checkHeight = f.ui->Scale().Px(MeasureCheckbox(*f.ui, "First choice").preferred.height);
        ImGui::BeginDisabled(disabled);
        CheckboxGroup(*f.ui, "checks", checks, values, {.vertical = true});
        actual = f.ui->Scale().Lu(ImGui::GetItemRectSize().y);
        radioOrigin = ImGui::GetCursorScreenPos();
        radioHeight = f.ui->Scale().Px(MeasureRadio(*f.ui, "First choice").preferred.height);
        RadioGroup(*f.ui, "radios", radios, selected, {.vertical = true});
        ImGui::EndDisabled();
        ImGui::EndChild();
    };
    f.Settle(draw);
    Require(values == std::vector<int>{99} && selected == 99, "Groups preserve unknown caller values");
    Require(Near(actual, measured), "Group measurement matches actual vertical geometry");
    f.Click({checkOrigin.x + 9, checkOrigin.y + checkHeight / 2}, draw);
    Require(values == std::vector<int>({99, 1}), "CheckboxGroup appends without losing filtered values");
    f.Click({checkOrigin.x + 9, checkOrigin.y + 2 * (checkHeight + 12) + checkHeight / 2}, draw);
    Require(values.size() == 2, "Disabled group option cannot be selected");
    f.Click({radioOrigin.x + 9, radioOrigin.y + radioHeight + 12 + radioHeight / 2}, draw);
    Require(selected == 2, "RadioGroup stores an exclusive selection");
    disabled = true;
    f.Frame(draw);
    f.Click({checkOrigin.x + 9, checkOrigin.y + checkHeight / 2}, draw);
    Require(values.size() == 2, "Ancestor disabled scope dominates group options");
    disabled = false;
    narrow = true;
    f.Settle(draw);
    Require(Near(actual, measured), "Narrow groups retain measured height and operable choices");
    f.Click({checkOrigin.x + 9, checkOrigin.y + checkHeight / 2}, draw);
    Require(values == std::vector<int>{99}, "CheckboxGroup deselection preserves unknown values");
    f.dpi = 144;
    f.Settle(draw);
    Require(Near(actual, measured), "Group geometry agrees at 144 DPI");
}
void Segments()
{
    Fixture f;
    const std::array items{SegmentedItem{1, "a", "One"}, SegmentedItem{2, "b", "Two"},
                           SegmentedItem{3, "c", "Locked", true}};
    int selected = 99;
    float width = 320, measured = 0;
    bool disabled = false;
    Rect rect;
    const auto draw = [&] {
        measured = MeasureSegmented(*f.ui, items, width).preferred.height;
        Segmented(*f.ui, "segments", items, selected, width, {.disabled = disabled});
        rect = LastRect();
        Require(Near(f.ui->Scale().Lu(rect.max.y - rect.min.y), measured),
                "Segmented measurement matches drawing");
    };
    f.Settle(draw);
    Require(selected == 99, "Segmented does not invent an initial selection");
    f.Click(rect.Center(), draw);
    Require(selected == 2, "Horizontal segment changes selection");
    f.Click({rect.max.x - 20, rect.Center().y}, draw);
    Require(selected == 2, "Disabled segment ignores click");
    disabled = true;
    f.Frame(draw);
    f.Click({rect.min.x + 20, rect.Center().y}, draw);
    Require(selected == 2, "Segmented supports whole-control disabled");
    disabled = false;
    width = 80;
    f.Settle(draw);
    Require(measured > 80, "Narrow segmented control reflows vertically");
    f.Click({rect.Center().x, rect.min.y + 16}, draw);
    Require(selected == 1, "Reflowed segment retains input alignment");
    const float baseline = measured;
    f.dpi = 144;
    f.Settle(draw);
    Require(Near(measured, baseline), "Segmented scales once in physical coordinates");
    f.dpi = 96;
    f.Settle(draw);
    Require(Near(measured, baseline), "Segmented DPI roundtrip has no accumulation");
}
void ContentComponents()
{
    Fixture f;
    int selected = 1, callsA = 0, callsB = 0;
    bool disabled = false, checked = false, showTabs = true;
    bool accordion = false;
    std::vector<int> expanded{99}, nested{1};
    ImVec2 origin, second;
    Rect field;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        const float height = MeasureButton(*f.ui, "First").preferred.height;
        second = {origin.x + f.ui->Scale().Px(MeasureButton(*f.ui, "First").preferred.width + 4 + 12),
                  origin.y + f.ui->Scale().Px(height / 2)};
        if (showTabs)
        {
            const std::array panes{TabPane{1, "a", "First",
                                           [&] {
                                               ++callsA;
                                               Checkbox(*f.ui, "field", "Value", checked);
                                               field = LastRect();
                                           }},
                                   TabPane{2, "b", "Second",
                                           [&] {
                                               ++callsB;
                                               Checkbox(*f.ui, "field", "Value", checked);
                                               field = LastRect();
                                           }},
                                   TabPane{3, "locked", "Locked",
                                           [&] {
                                               Checkbox(*f.ui, "field", "Value", checked);
                                               field = LastRect();
                                           },
                                           true}};
            Tabs(*f.ui, "tabs", panes, selected, {.disabled = disabled});
        }
        else
        {
            const std::array items{
                CollapseItem{1, "a", "First",
                             [&] {
                                 ++callsA;
                                 Checkbox(*f.ui, "field", "Value", checked);
                                 field = LastRect();
                             }},
                CollapseItem{2, "b", "Second",
                             [&] {
                                 ++callsB;
                                 const std::array inner{
                                     CollapseItem{1, "inner", "Inner", [&] { Text("Nested content"); }}};
                                 Collapse(*f.ui, "nested", inner, nested);
                             }},
                CollapseItem{3, "locked", "Locked", [] { Text("Locked"); }, true}};
            Collapse(*f.ui, "collapse", items, expanded, {.disabled = disabled, .accordion = accordion});
        }
    };
    f.Settle(draw);
    Require(callsA == 3 && callsB == 0, "Tabs executes only selected pane exactly once per frame");
    callsA = callsB = 0;
    f.Click(second, draw);
    Require(selected == 2 && callsA == 2 && callsB == 1, "Tab switch invokes new content once on release");
    disabled = true;
    f.Frame(draw);
    f.Click(field.Center(), draw);
    Require(!checked, "Disabled Tabs also disables its content slot");
    selected = 3;
    disabled = false;
    f.Frame(draw);
    f.Click(field.Center(), draw);
    Require(!checked, "Externally selected disabled pane retains disabled content");
    selected = 99;
    callsA = callsB = 0;
    f.Frame(draw);
    Require(selected == 99 && callsA == 0 && callsB == 0,
            "Unknown tab value draws no content and is preserved");
    showTabs = false;
    f.Settle(draw);
    f.Click({origin.x + 60, origin.y + 13}, draw);
    Require(expanded == std::vector<int>({99, 1}), "Collapse opens while retaining unknown expanded values");
    f.Click(field.Center(), draw);
    Require(checked, "Expanded content preserves normal input ownership");
    disabled = true;
    f.Frame(draw);
    f.Click({origin.x + 60, origin.y + 13}, draw);
    Require(expanded.size() == 2, "Disabled Collapse cannot change expansion");
    disabled = false;
    accordion = true;
    expanded = {1};
    // Header + vertical spacing + content spacer + checkbox + spacer + spacing.
    // Capture the second header by first drawing a closed group, avoiding private state inspection.
    expanded.clear();
    f.Frame(draw);
    const float header = f.ui->Scale().Px(MeasureButton(*f.ui, "First").preferred.height);
    const float spacing = f.ui->Scale().Px(8);
    f.Click({origin.x + 60, origin.y + header + spacing + header / 2}, draw);
    Require(expanded == std::vector<int>{2}, "Accordion expands second item and draws nested content");
    f.Click({origin.x + 60, origin.y + header / 2}, draw);
    Require(expanded == std::vector<int>{1}, "Accordion replaces previous expanded item");
    f.Frame([&] {
        const auto alpha = ImGui::GetStyle().Alpha;
        const auto cursor = ImGui::GetCursorScreenPos();
        std::vector<int> open{1};
        const std::array items{CollapseItem{1, "throw", "Throw", [] { throw std::runtime_error("slot"); }}};
        try
        {
            Collapse(*f.ui, "throw-collapse", items, open, {.disabled = true});
        }
        catch (const std::runtime_error &)
        {
        }
        Require(Near(ImGui::GetStyle().Alpha, alpha) && Near(ImGui::GetCursorScreenPos().x, cursor.x),
                "Interrupted Collapse restores disabled, identity, group and indent scopes");
        Button(*f.ui, "after", "After exception");
    });
}
void TooltipAndProgress()
{
    Fixture f;
    Rect trigger;
    bool shown = false, disabled = false, suppress = false, clipped = false;
    int actions = 0;
    const auto draw = [&] {
        if (clipped)
            ImGui::SetCursorScreenPos({100, 1800});
        ImGui::BeginDisabled(disabled);
        actions += Button(*f.ui, "trigger", "Help");
        trigger = LastRect();
        ImGui::EndDisabled();
        const auto padding = ImGui::GetStyle().WindowPadding;
        const auto color = ImGui::GetStyle().Colors[ImGuiCol_PopupBg];
        shown =
            Tooltip(*f.ui, "help", "Long tooltip content wraps within the viewport and never captures input.",
                    {.disabled = suppress, .maxWidth = 100});
        Require(ImGui::GetStyle().WindowPadding.x == padding.x &&
                    ImGui::GetStyle().Colors[ImGuiCol_PopupBg].x == color.x,
                "Tooltip restores caller padding and popup color");
    };
    f.Settle(draw);
    Require(!shown, "Tooltip is absent before hover");
    f.Move(trigger.Center(), draw);
    Require(!shown, "Tooltip respects hover delay");
    f.Settle(draw, 45);
    Require(shown, "Tooltip appears after stationary native hover");
    f.Click(trigger.Center(), draw);
    Require(actions == 1, "Tooltip does not steal trigger activation");
    f.Move({1000, 900}, draw);
    Require(!shown, "Tooltip disappears when pointer leaves");
    disabled = true;
    f.Frame(draw);
    f.Move(trigger.Center(), draw);
    f.Settle(draw, 45);
    Require(shown, "Disabled trigger can explain why it is unavailable");
    suppress = true;
    f.Frame(draw);
    Require(!shown, "Tooltip can be disabled independently");
    suppress = false;
    clipped = true;
    f.Move({110, 1810}, draw);
    f.Settle(draw, 45);
    Require(!shown, "Clipped trigger cannot show a tooltip outside the input region");
    f.Frame([&] {
        Progress(*f.ui, "low", -2);
        Require(!ImGui::IsItemActive(), "Progress does not capture input");
        Progress(*f.ui, "high", 4, 80, {.status = ProgressStatus::Success});
        for (const auto &vertex : ImGui::GetWindowDrawList()->VtxBuffer)
            Require(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y),
                    "Progress clamping keeps geometry finite");
        bool rejected = false;
        try
        {
            Progress(*f.ui, "bad", std::numeric_limits<float>::quiet_NaN());
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Progress rejects nonfinite values");
    });
}
void Sliders()
{
    Fixture f;
    int integer = 0;
    float decimal = 0.5f;
    Rect rect, floatRect;
    bool disabled = false, focusFloat = false;
    const auto draw = [&] {
        ImGui::BeginDisabled(disabled);
        Slider(*f.ui, "int", integer, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), 240);
        rect = LastRect();
        const float before = decimal;
        if (focusFloat)
        {
            ImGui::SetKeyboardFocusHere();
            focusFloat = false;
        }
        const bool changed = Slider(*f.ui, "float", decimal, 0, 1, 240);
        Require(changed == (decimal != before), "Float slider change result matches its public value");
        floatRect = LastRect();
        ImGui::EndDisabled();
        float extreme = 0;
        Slider(*f.ui, "full-float", extreme, -std::numeric_limits<float>::max(),
               std::numeric_limits<float>::max(), 240);
        int small = 2;
        Slider(*f.ui, "small", small, 0, 3, 40);
    };
    f.Settle(draw);
    f.Move(rect.Center(), draw);
    f.Mouse(true, draw);
    f.Move({rect.min.x - 50, rect.Center().y}, draw);
    f.Mouse(false, draw);
    Require(integer == std::numeric_limits<int>::min(), "Slider reaches full int minimum without overflow");
    f.Move(rect.Center(), draw);
    f.Mouse(true, draw);
    f.Move({rect.max.x + 50, rect.Center().y}, draw);
    f.Mouse(false, draw);
    Require(integer == std::numeric_limits<int>::max(), "Slider reaches full int maximum without overflow");
    f.Move(floatRect.Center(), draw);
    f.Mouse(true, draw);
    f.Move({floatRect.min.x - 50, floatRect.Center().y}, draw);
    f.Mouse(false, draw);
    Require(decimal == 0, "Float slider reaches minimum");
    f.Key(ImGuiKey_Tab, draw);
    focusFloat = true;
    f.Settle(draw);
    f.Key(ImGuiKey_Space, draw);
    f.Key(ImGuiKey_RightArrow, draw);
    Require(decimal > 0, "Slider retains native keyboard adjustment");
    f.Key(ImGuiKey_Space, draw);
    const float old = decimal;
    disabled = true;
    f.Frame(draw);
    f.Click({floatRect.min.x + 100, floatRect.Center().y}, draw);
    Require(decimal == old, "Disabled slider ignores pointer changes");
    disabled = false;
    f.dpi = 144;
    f.Settle(draw);
    Require(Near(floatRect.max.x - floatRect.min.x, 360), "Slider physical geometry scales exactly once");
    f.Move(floatRect.Center(), draw);
    f.Mouse(true, draw);
    f.Move({floatRect.min.x - 50, floatRect.Center().y}, draw);
    f.Mouse(false, draw);
    Require(decimal == 0, "Scaled slider input reaches visual endpoint");
    f.dpi = 96;
    f.Settle(draw);
    Require(Near(floatRect.max.x - floatRect.min.x, 240), "Slider DPI roundtrip restores original width");
}
void TagsAndBadges()
{
    Fixture f;
    int count = 120, calls = 0, actions = 0;
    bool disabled = false;
    Rect badge, button;
    const auto draw = [&] {
        Tag(*f.ui, "tag", "Completed", {.tone = TagTone::Success});
        Require(!ImGui::IsItemActive(), "Tag is read-only");
        ImGui::BeginDisabled(disabled);
        Badge(*f.ui, "badge", count, [&] {
            ++calls;
            actions += Button(*f.ui, "button", "Inbox", 100);
            button = LastRect();
        });
        badge = LastRect();
        ImGui::EndDisabled();
    };
    f.Settle(draw);
    Require(calls == 3 && badge.max.x > button.max.x && badge.min.y < button.min.y,
            "Badge calls content once and reserves overhang for the attached count");
    f.Click(button.Center(), draw);
    Require(actions == 1, "Badge preserves its content's native interaction");
    disabled = true;
    f.Frame(draw);
    f.Click(button.Center(), draw);
    Require(actions == 1, "Badge content inherits ancestor disabled scope");
    count = 0;
    f.Frame(draw);
    Require(Near(badge.max.x, button.max.x) && Near(badge.min.y, button.min.y),
            "Zero badge hides without retaining empty overhang");
}
void CardWheelOwnership()
{
    Fixture f;
    ImVec2 hover;
    float parentScroll = 0, innerScroll = 0;
    const auto draw = [&] {
        ImGui::BeginChild("scroll-owner", {400, 240});
        parentScroll = ImGui::GetScrollY();
        Card(*f.ui, "clipped-card", "", {360, 180},
             [&] {
                 const auto p = ImGui::GetCursorScreenPos();
                 hover = {p.x + 100, p.y + 40};
                 innerScroll = ImGui::GetScrollY();
                 ImGui::Dummy({200, 500});
             },
             {.bodyScroll = false});
        ImGui::Dummy({200, 500});
        ImGui::EndChild();
    };
    f.Settle(draw);
    f.Move(hover, draw);
    ImGui::GetIO().AddMouseWheelEvent(0, -3);
    f.Settle(draw);
    Require(parentScroll > 0 && innerScroll == 0,
            "Card bodyScroll=false clips overflow and forwards wheel to the explicit ancestor");
}
void Colors()
{
    Fixture f;
    ColorRgba color{0.35f, 0.65f, 0.9f, 0.7f}, isolated{0.8f, 0.3f, 0.5f, 0.4f};
    ColorPickerOptions options;
    Rect panel, other;
    float width = 300;
    int changes = 0;
    bool ancestorDisabled = false, focusRed = false;
    const auto draw = [&] {
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto lastId = ImGui::GetItemID();
        const auto vertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        const auto measured = MeasureColorPicker(*f.ui, width, options);
        Require(ImGui::GetCursorScreenPos().x == cursor.x && ImGui::GetCursorScreenPos().y == cursor.y &&
                    ImGui::GetItemID() == lastId && ImGui::GetWindowDrawList()->VtxBuffer.Size == vertices,
                "ColorPicker measurement does not submit items, vertices or change the cursor");
        const auto style = ImGui::GetStyle();
        ImGui::BeginDisabled(ancestorDisabled);
        if (focusRed)
        {
            ImGui::SetKeyboardFocusHere(1); // HEX is first; red is the next keyboard editor.
            focusRed = false;
        }
        changes += ColorPicker(*f.ui, "same-color", color, width, options);
        panel = LastRect();
        ImGui::EndDisabled();
        Require(Near(panel.max.x - panel.min.x, f.ui->Scale().Px(measured.preferred.width)) &&
                    Near(panel.max.y - panel.min.y, f.ui->Scale().Px(measured.preferred.height)),
                "ColorPicker actual size matches pure measurement at each width and DPI");
        Require(Near(ImGui::GetStyle().FramePadding.y, style.FramePadding.y) &&
                    Near(ImGui::GetStyle().ItemInnerSpacing.x, style.ItemInnerSpacing.x) &&
                    Near(ImGui::GetStyle().Alpha, style.Alpha),
                "ColorPicker restores picker style and disabled opacity");
        ImGui::SameLine(0, f.ui->Scale().Px(30));
        {
            StyleScope scope(*f.other, {f.dpi, {1600, 1200}, {1920, 1200}});
            ColorPicker(*f.other, "same-color", isolated, width);
            other = LastRect();
        }
    };
    // Explicit picker flags must remain stable even if a customer's previous color editor used HSV/wheel.
    ImGui::SetColorEditOptions(ImGuiColorEditFlags_InputHSV | ImGuiColorEditFlags_PickerHueWheel |
                               ImGuiColorEditFlags_Float | ImGuiColorEditFlags_DisplayHSV);
    f.Settle(draw);
    Require(changes == 0 && color == ColorRgba{0.35f, 0.65f, 0.9f, 0.7f},
            "Idle color drawing does not quantize normalized components or report changes");
    const auto initialOther = isolated;
    f.Click({panel.min.x + 70, panel.min.y + 60}, draw);
    Require(changes > 0 && isolated == initialOther && color.a == 0.7f,
            "SV square edits only its caller's RGB and preserves alpha across repeated Context IDs");
    const auto beforeHue = color;
    f.Click({panel.max.x - 40, panel.min.y + 140}, draw);
    Require(color != beforeHue && color.a == beforeHue.a, "Hue bar edits RGB without changing alpha");
    const ImVec2 alpha{panel.max.x - 8, panel.min.y + 80};
    f.Move(alpha, draw);
    f.Mouse(true, draw);
    f.Move({alpha.x, panel.max.y + 50}, draw);
    f.Mouse(false, draw);
    Require(color.a == 0, "Alpha dragging remains captured outside the bar and reaches zero");

    const auto type = [&](const char *text) {
        focusRed = true;
        f.Settle(draw);
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
        f.Key(ImGuiKey_A, draw);
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
        f.Frame(draw);
        ImGui::GetIO().AddInputCharactersUTF8(text);
        f.Frame(draw);
        f.Key(ImGuiKey_Enter, draw);
    };
    const auto beforeInvalid = color;
    type("999");
    Require(color == beforeInvalid, "RGBA numeric input rejects values above 255");
    type("-20");
    Require(color == beforeInvalid, "RGBA numeric input rejects negative values");
    type("255");
    Require(color.r == 1, "RGBA numeric input accepts the upper endpoint");
    type("0");
    Require(color.r == 0, "RGBA numeric input accepts the lower endpoint");
    options.disabled = true;
    f.Settle(draw);
    const auto disabledColor = color;
    f.Click({panel.min.x + 120, panel.min.y + 100}, draw);
    type("50");
    Require(color == disabledColor, "Disabled ColorPicker rejects both mouse and numeric editing");
    options.disabled = false;
    ancestorDisabled = true;
    f.Frame(draw);
    f.Click({panel.min.x + 90, panel.min.y + 100}, draw);
    Require(color == disabledColor, "A local enabled option cannot override ancestor disabled scope");
    ancestorDisabled = false;
    f.Click({other.min.x + 60, other.min.y + 80}, draw);
    Require(isolated != initialOther && color == disabledColor,
            "The next independent color control remains usable after disabled scopes");

    options.alpha = false;
    color.a = 0.35f;
    f.Settle(draw);
    f.Click({panel.min.x + 100, panel.min.y + 80}, draw);
    Require(color.a == 0.35f, "RGB-only mode preserves the caller's existing opacity");
    options.alpha = true;
    for (float dpi : {96.f, 144.f, 96.f})
    {
        f.dpi = dpi;
        for (float available : {300.f, 180.f, 80.f})
        {
            width = available;
            f.Settle(draw);
            Require(std::isfinite(panel.max.x) && panel.max.x > panel.min.x && panel.max.y > panel.min.y,
                    "Narrow panels preserve finite readable geometry at each DPI");
        }
    }
    f.Frame([&] {
        const auto before = color;
        for (float invalid : {-1.f, std::numeric_limits<float>::infinity()})
        {
            bool rejected = false;
            try
            {
                ColorPicker(*f.ui, "invalid", color, invalid);
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            Require(rejected && color == before, "Invalid color geometry is rejected before mutation");
        }
        auto invalid = color;
        invalid.g = std::numeric_limits<float>::quiet_NaN();
        bool rejected = false;
        try
        {
            ColorPicker(*f.ui, "invalid-value", invalid);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Nonfinite color components are rejected before native conversion");
        ColorPicker(*f.ui, "valid-after-errors", color, 200);
        Require(color == before, "Valid color drawing remains usable after rejected input");
    });
}
void ColorKeyboard()
{
    Fixture f;
    ColorRgba color{0.2f, 0.4f, 0.6f, 0.8f};
    const auto draw = [&] { ColorPicker(*f.ui, "keyboard-color", color, 300); };
    f.Settle(draw);
    f.Key(ImGuiKey_Tab, draw);
    f.Key(ImGuiKey_Tab, draw); // Skip HEX and edit red through keyboard navigation.
    f.Settle(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    f.Key(ImGuiKey_A, draw);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
    f.Frame(draw);
    ImGui::GetIO().AddInputCharactersUTF8("128");
    f.Frame(draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(std::abs(color.r - 128.f / 255) < 0.0001f && color.g == 0.4f,
            "Color channels are reachable by keyboard without first clicking the panel");
}
void ColorsInContainers()
{
    Fixture f;
    ColorRgba first{0.4f, 0.6f, 0.8f, 0.7f}, second{0.8f, 0.3f, 0.2f, 0.6f};
    const auto initialSecond = second;
    ImVec2 target;
    float parentScroll = 0, cardScroll = 0;
    const auto draw = [&] {
        ImGui::BeginChild("color-scroll-owner", {400, 300});
        parentScroll = ImGui::GetScrollY();
        Card(*f.ui, "first-card", "", {360, 560}, [&] {
            const auto p = ImGui::GetCursorScreenPos();
            target = {p.x + 70, p.y + 60};
            cardScroll = ImGui::GetScrollY();
            ColorPicker(*f.ui, "repeated", first, 280);
        });
        Card(*f.ui, "second-card", "", {360, 560}, [&] { ColorPicker(*f.ui, "repeated", second, 280); });
        ImGui::EndChild();
        Require(!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
                "Inline color picking never opens options or picker popups");
    };
    f.Settle(draw);
    const auto initialFirst = first;
    f.Click(target, draw);
    Require(first != initialFirst && second == initialSecond && parentScroll == 0,
            "Nested cards isolate repeated color IDs without moving the outer viewport on selection");
    ImGui::GetIO().AddMouseButtonEvent(1, true);
    f.Frame(draw);
    ImGui::GetIO().AddMouseButtonEvent(1, false);
    f.Frame(draw);
    ImGui::GetIO().AddMouseWheelEvent(0, -3);
    f.Settle(draw);
    Require(parentScroll > 0 && cardScroll == 0,
            "Wheel over a color panel scrolls the explicit parent without hidden Card scrolling");
}
} // namespace
int main()
{
    try
    {
        Choices();
        Groups();
        Segments();
        ContentComponents();
        TooltipAndProgress();
        Sliders();
        TagsAndBadges();
        CardWheelOwnership();
        Colors();
        ColorKeyboard();
        ColorsInContainers();
        std::cout << "Extended selection, content, tooltip, progress, slider and color interaction passed\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
