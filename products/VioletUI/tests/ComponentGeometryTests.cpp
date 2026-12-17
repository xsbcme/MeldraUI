#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>
#include <string>
#include <violet_ui/Style.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/components/Collapse.h>
#include <violet_ui/components/Empty.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/components/Select.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Textarea.h>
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
    return std::abs(a - b) <= 1.1f;
}
void Inside(const ImDrawList &draw, int begin, ImVec2 origin, ImVec2 extent)
{
    for (int i = begin; i < draw.VtxBuffer.Size; ++i)
    {
        const auto p = draw.VtxBuffer[i].pos;
        Require(p.x >= origin.x - 2 && p.x <= origin.x + extent.x + 2 && p.y >= origin.y - 2 &&
                    p.y <= origin.y + extent.y + 2,
                "Component paints outside its measured bounds");
    }
}
void Feedback(Context &ui)
{
    auto *draw = ImGui::GetWindowDrawList();
    for (bool icon : {false, true})
        for (bool close : {false, true})
            for (float width : {1.f, 60.f, 80.f, 140.f, 260.f})
            {
                ImGui::SetCursorScreenPos({70, 100});
                const auto p = ImGui::GetCursorScreenPos();
                const int begin = draw->VtxBuffer.Size;
                const AlertOptions options{.width = width, .showIcon = icon, .closable = close};
                const auto measured = MeasureAlert(ui, "Long title long title long title",
                                                   "Long description long description", width, options);
                Alert(ui, "alert", "Long title long title long title", "Long description long description",
                      options);
                const auto actual = ImGui::GetItemRectSize();
                Require(Near(actual.x, ui.Scale().Px(measured.preferred.width)) &&
                            Near(actual.y, ui.Scale().Px(measured.preferred.height)),
                        "Narrow Alert must reserve exactly its measured extent");
                Require(measured.preferred.width >= measured.minimum.width,
                        "Alert must preserve the fixed affordance minimum");
                Inside(*draw, begin, p, actual);
            }
    for (float width : {1.f, 60.f, 260.f})
    {
        ImGui::SetCursorScreenPos({70, 100});
        const EmptyOptions options{.width = width};
        const auto measured = MeasureEmpty(ui, width, options).preferred;
        Empty(ui, "empty", options);
        Require(Near(ImGui::GetItemRectSize().x, ui.Scale().Px(measured.width)) &&
                    Near(ImGui::GetItemRectSize().y, ui.Scale().Px(measured.height)),
                "Narrow Empty must preserve and measure its default illustration minimum");
    }
    for (const char *description : {"", "No records\nTry again"})
    {
        ImGui::SetCursorScreenPos({70, 100});
        const auto origin = ImGui::GetCursorScreenPos();
        const auto spacing = ImGui::GetStyle().ItemSpacing;
        int illustrationCalls = 0, actionCalls = 0;
        float actionY = 0;
        Empty(ui, "custom-sections", {.description = description, .width = 220},
              {.illustration =
                   [&](float width) {
                       Require(Near(width, 220), "Empty slot receives its complete section width");
                       ++illustrationCalls;
                       ImGui::Dummy(ui.Scale().Px(width, 40));
                   },
               .actions =
                   [&](float) {
                       ++actionCalls;
                       actionY = ImGui::GetCursorScreenPos().y;
                       ImGui::Dummy(ui.Scale().Px(100, 22));
                   }});
        const float gap =
            ui.Scale().Px(ui.GetTheme().components.feedback.gap.value_or(ui.GetTheme().spacing.sm));
        const bool hasText = *description != 0;
        const float descriptionHeight = hasText ? ImGui::CalcTextSize(description).y : 0;
        Require(Near(actionY, origin.y + ui.Scale().Px(40) + descriptionHeight + gap * (hasText ? 2 : 1)),
                "Empty sections must use exactly one feedback gap and omit absent sections");
        Require(illustrationCalls == 1 && actionCalls == 1 &&
                    Near(ImGui::GetItemRectMax().y, actionY + ui.Scale().Px(22)),
                "Empty must reserve natural slot height without replaying callbacks or trailing gaps");
        Require(ImGui::GetStyle().ItemSpacing.x == spacing.x && ImGui::GetStyle().ItemSpacing.y == spacing.y,
                "Empty must restore surrounding flow spacing");
    }
    ImGui::SetCursorScreenPos({70, 100});
    const int first = draw->VtxBuffer.Size;
    Empty(ui, "centered-description", {.description = "WWWW\ni", .width = 220});
    const int last = draw->VtxBuffer.Size;
    float y = ImGui::GetItemRectMin().y +
              ui.Scale().Px(*ui.GetTheme().components.icon.size * 2 +
                            ui.GetTheme().components.feedback.gap.value_or(ui.GetTheme().spacing.sm));
    for (const char *line : {"WWWW", "i"})
    {
        const float x = 70 + (ImGui::GetItemRectSize().x - ImGui::CalcTextSize(line).x) / 2;
        draw->AddText({x, y}, ImGui::GetColorU32(ImGuiCol_TextDisabled), line);
        y += ImGui::GetTextLineHeight();
    }
    const int glyphVertices = draw->VtxBuffer.Size - last;
    Require(last - first >= glyphVertices, "Empty must draw its description");
    for (int i = 0; i < glyphVertices; ++i)
    {
        const auto a = draw->VtxBuffer[last - glyphVertices + i].pos;
        const auto b = draw->VtxBuffer[last + i].pos;
        Require(Near(a.x, b.x) && Near(a.y, b.y),
                "Empty must center every description line below the illustration");
    }
}
void SectionSpacing(Context &ui)
{
    const auto &scale = ui.Scale();
    const float itemGap = ImGui::GetStyle().ItemSpacing.y;
    const auto pair = [&](float) {
        ImGui::Dummy(scale.Px(40, 12));
        const float bottom = ImGui::GetItemRectMax().y;
        ImGui::Dummy(scale.Px(40, 12));
        Require(Near(ImGui::GetItemRectMin().y - bottom, itemGap),
                "Section spacing must not leak into the slot's own flow");
    };
    ImGui::SetCursorScreenPos({70, 100});
    Empty(ui, "empty-pairs", {.description = "", .width = 220}, {.illustration = pair, .actions = pair});
    const float feedbackGap = ui.GetTheme().components.feedback.gap.value_or(ui.GetTheme().spacing.sm);
    Require(Near(ImGui::GetItemRectSize().y, scale.Px(48 + feedbackGap) + 2 * itemGap),
            "Empty inserts one section gap between two multi-item slots");
    ImGui::SetCursorScreenPos({70, 100});
    float top = 0, bottom = 0;
    const CollapseItem items[]{{1, "expanded", "Header", [&] {
                                    top = ImGui::GetCursorScreenPos().y;
                                    pair(0);
                                    bottom = ImGui::GetItemRectMax().y;
                                }}};
    std::vector<int> expanded{1};
    Collapse(ui, "collapse-pair", items, expanded);
    const float gap = scale.Px(ui.GetTheme().components.collapse.gap.value_or(ui.GetTheme().spacing.sm));
    const float headerBottom =
        ImGui::GetItemRectMin().y + scale.Px(MeasureButton(ui, "Header").preferred.height);
    Require(Near(top - headerBottom, gap) && Near(ImGui::GetItemRectMax().y - bottom, gap),
            "Collapse reserves its content gap once on each side, independent of item spacing");
}
void Icons(Context &ui)
{
    const NavigationItem items[]{{1, "one", "Overview", IconName::Info}};
    auto *draw = ImGui::GetWindowDrawList();
    int selected = 1;
    for (bool horizontal : {false, true})
        for (bool iconOnly : {false, true})
            for (float width : {1.f, 60.f, 420.f})
            {
                ImGui::SetCursorScreenPos({70, 100});
                const NavigationMenuOptions options{.horizontal = horizontal, .iconOnly = iconOnly};
                const auto measured = MeasureNavigationMenu(ui, items, width, options).preferred;
                Require(measured.height >= *ui.GetTheme().components.icon.size,
                        "Navigation height must include its icon");
                const auto p = ImGui::GetCursorScreenPos();
                const int begin = draw->VtxBuffer.Size;
                const std::string id = std::string(horizontal ? "horizontal" : "vertical") +
                                       (iconOnly ? "-icons-" : "-text-") +
                                       std::to_string(static_cast<int>(width));
                NavigationMenu(ui, id.c_str(), items, selected, width, options);
                const auto actual = ImGui::GetItemRectSize();
                Require(
                    Near(actual.y, ui.Scale().Px(measured.height)) &&
                        Near(actual.x, ui.Scale().Px(measured.width)),
                    "Navigation hit/flow extent must match pure measurement, including narrow allocations");
                Inside(*draw, begin, p, actual);
            }
    std::optional<int> value;
    for (bool clear : {false, true})
    {
        ImGui::SetCursorScreenPos({70, 100});
        const SelectOptions options{.clearable = clear};
        const auto measured = MeasureSelect(ui, 420, options).preferred;
        Require(measured.height >= *ui.GetTheme().components.icon.size,
                "Select height must include its chevron even without the clear button");
        const auto p = ImGui::GetCursorScreenPos();
        const int begin = draw->VtxBuffer.Size;
        Select(ui, clear ? "select-clear" : "select", {}, value, 420, options);
        const auto actual = ImGui::GetItemRectSize();
        Require(Near(actual.y, ui.Scale().Px(measured.height)), "Select geometry must match measurement");
        Inside(*draw, begin, p, actual);
    }
}
void Forms(Context &ui)
{
    for (auto position : {LabelPosition::Left, LabelPosition::Top, LabelPosition::Auto})
    {
        ImGui::SetCursorScreenPos({70, 100});
        Form(ui,
             position == LabelPosition::Left  ? "left"
             : position == LabelPosition::Top ? "top"
                                              : "auto",
             {.labelPosition = position}, [&](FormContext &form) {
                 std::array<char, 64> text{};
                 int measurements = 0, drawings = 0;
                 float measuredWidth = -1, drawnWidth = -2, end = 0;
                 const auto before = ImGui::GetCursorScreenPos();
                 FormItem(form, "notes", "Description",
                          {.content =
                               [&](float width) {
                                   ++drawings;
                                   drawnWidth = width;
                                   Require(measurements == 1,
                                           "Measurement must precede the single content call");
                                   Textarea(ui, "text", text, width, {.height = 96});
                                   end = ImGui::GetItemRectMax().y;
                               },
                           .measure =
                               [&](float width) {
                                   ++measurements;
                                   measuredWidth = width;
                                   return MeasureTextarea(ui, width, {.height = 96});
                               }},
                          {.help = "Help follows the measured multiline field."});
                 Require(measurements == 1 && drawings == 1 && Near(measuredWidth, drawnWidth),
                         "Form must use the same allocation for measurement and drawing exactly once");
                 Require(ImGui::GetItemRectMax().y > end && ImGui::GetItemRectMin().y == before.y,
                         "Form help must follow the full composed field height");
                 FormItem(form, "explicit", "Explicit",
                          {.content = [&](float) { ImGui::Dummy(ui.Scale().Px(20, 40)); },
                           .measure = [&](float) -> ControlSize {
                               throw std::runtime_error(
                                   "Explicit height must override the optional measure slot");
                           }},
                          {.contentHeight = 40});
                 for (float invalid : {-1.f, std::numeric_limits<float>::quiet_NaN(), 100001.f})
                 {
                     bool rejected = false;
                     const auto cursor = ImGui::GetCursorScreenPos();
                     try
                     {
                         FormItem(form, "invalid", "Invalid",
                                  {.content = [&](float) { ++drawings; },
                                   .measure = [&](float) { return ControlSize{{}, {20, invalid}}; }});
                     }
                     catch (const std::invalid_argument &)
                     {
                         rejected = true;
                     }
                     Require(rejected && drawings == 1 && ImGui::GetCursorScreenPos().y == cursor.y,
                             "Invalid measurement must fail before content or label is submitted");
                 }
             });
    }
    ImGui::SetCursorScreenPos({70, 100});
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - ui.Scale().Px(40));
    const auto narrowOrigin = ImGui::GetCursorScreenPos();
    const int begin = ImGui::GetWindowDrawList()->VtxBuffer.Size;
    Form(ui, "zero-field", {.labelPosition = LabelPosition::Left, .labelWidth = 200}, [&](FormContext &form) {
        FormItem(form, "field", "Label",
                 {.content =
                      [&](float width) {
                          Require(Near(width, 0),
                                  "A constrained explicit left label may allocate zero to its field");
                          ImGui::Dummy(ui.Scale().Px(width, 40));
                      },
                  .measure = [&](float width) { return ControlSize{{}, {width, 40}}; }},
                 {.help = "This help must not escape a zero-width field."});
    });
    Inside(*ImGui::GetWindowDrawList(), begin, narrowOrigin, ImGui::GetItemRectSize());
    float narrowHeight = 0;
    for (float allocation : {140.f, 400.f})
    {
        ImGui::SetCursorScreenPos({70, 100});
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                             ui.Scale().Px(allocation));
        Form(ui, allocation < 200 ? "narrow-wrap" : "wide-wrap", {}, [&](FormContext &form) {
            const char *text = "A responsive field with several words that wrap at its actual allocation.";
            float contentBottom = 0;
            FormItem(
                form, "wrapped", "",
                {.content =
                     [&](float width) {
                         Text(
                             ui, text,
                             {.layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed});
                         contentBottom = ImGui::GetItemRectMax().y;
                     },
                 .measure =
                     [&](float width) {
                         Require(Near(width, allocation),
                                 "Measure slot must receive the actual form allocation");
                         return MeasureText(
                             ui, text,
                             {.layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed});
                     }});
            Require(Near(ImGui::GetItemRectMax().y, contentBottom),
                    "Form must reserve the responsive measured height without replaying its content");
            const float height = ImGui::GetItemRectSize().y;
            if (allocation < 200)
                narrowHeight = height;
            else
                Require(narrowHeight > height, "Form measurement must adapt to the assigned wrap width");
        });
    }
}
} // namespace
int main()
{
    try
    {
        ImGui::CreateContext();
        auto nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {2200, 1800};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        {
            Context ui(*nativeRuntime);
            for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
                for (bool largeIcon : {false, true})
                {
                    auto theme = ui.GetTheme();
                    theme.components.icon.size = largeIcon ? 128.f : 18.f;
                    ui.SetTheme(theme);
                    ImGui::NewFrame();
                    {
                        StyleScope scope(ui, {dpi});
                        ImGui::SetNextWindowPos({20, 20});
                        ImGui::SetNextWindowSize({2100, 1700});
                        ImGui::Begin("Component geometry", nullptr,
                                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);
                        Feedback(ui);
                        SectionSpacing(ui);
                        Icons(ui);
                        Forms(ui);
                        ImGui::End();
                    }
                    ImGui::Render();
                }
        }
        nativeRuntime.reset();
        ImGui::DestroyContext();
        std::cout << "Component geometry and single-pass form measurement passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
