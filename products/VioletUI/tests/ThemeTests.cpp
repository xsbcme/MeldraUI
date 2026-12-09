#include "components/detail/OptionRow.h"
#include "state/ContextState.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/components/Badge.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Segmented.h>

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
    return std::abs(a - b) < 0.06f;
}
ImU32 WithAlpha(ImU32 color, float alpha)
{
    auto value = ImGui::ColorConvertU32ToFloat4(color);
    value.w *= alpha;
    return ImGui::ColorConvertFloat4ToU32(value);
}
bool HasColor(const ImDrawList &draw, int begin, ImU32 color)
{
    for (int i = begin; i < draw.VtxBuffer.Size; ++i)
        if (draw.VtxBuffer[i].col == color)
            return true;
    return false;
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
        io.DisplaySize = {1800, 1400};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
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
            StyleScope scope(*ui, {dpi, {1800, 1400}, {1800, 1400}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1700, 1300});
            ImGui::Begin("ThemeTests", nullptr, ImGuiWindowFlags_NoSavedSettings);
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    std::unique_ptr<Context> ui, other;
    float dpi = 96;
};
void ConfigurationAndDpi()
{
    Fixture f;
    Theme custom;
    custom.palette.primary = IM_COL32(29, 197, 151, 255);
    custom.palette.control = IM_COL32(31, 47, 57, 255);
    custom.palette.text = IM_COL32(243, 229, 173, 255);
    custom.palette.muted = IM_COL32(113, 183, 159, 255);
    custom.colors.primary = IM_COL32(97, 43, 171, 255);
    custom.colors.focus = IM_COL32(19, 137, 239, 255);
    custom.spacing.sm = 13;
    custom.spacing.md = 17;
    custom.typography.body = 19;
    custom.radii.xs = 9;
    custom.border.width = 2;
    custom.components.control.height = 38.f;
    custom.components.button.height = 47.f;
    custom.components.card.padding = 23.f;
    custom.components.form.itemGap = 15.f;
    custom.components.toggle.width = 56.f;
    custom.components.toggle.trackHeight = 30.f;
    custom.components.toggle.knobRadius = 9.f;
    f.ui->SetTheme(custom);
    custom.palette.primary = IM_COL32(255, 0, 0, 255);
    Require(f.ui->GetTheme().palette.primary != custom.palette.primary, "Context must own a copy of Theme");
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (int frame = 0; frame < 2; ++frame)
            f.Frame([&] {
                auto &ui = *f.ui;
                const auto &s = ui.Scale();
                const auto &theme = ui.GetTheme();
                const auto &native = ImGui::GetStyle();
                if (!Near(ImGui::GetFontSize(), std::round(s.Px(19))) || !Near(native.FrameRounding, s.Px(9)))
                    std::cerr << "dpi=" << dpi << " font=" << ImGui::GetFontSize() << " expected=" << s.Px(19)
                              << " radius=" << native.FrameRounding << " expected=" << s.Px(9) << '\n';
                Require(Near(ImGui::GetFontSize(), std::round(s.Px(19))) &&
                            Near(native.FrameRounding, s.Px(9)),
                        "Typography and radius must use system DPI exactly once");
                Require(Near(native.FrameBorderSize, s.Px(2)) && Near(native.ItemSpacing.x, s.Px(13)),
                        "Native border and spacing must use the same product tokens");
                Require(ImGui::GetColorU32(ImGuiCol_FrameBg) == theme.palette.control &&
                            ImGui::GetColorU32(ImGuiCol_Text) == theme.palette.text &&
                            ImGui::GetColorU32(ImGuiCol_CheckMark) == theme.palette.primary &&
                            ImGui::GetColorU32(ImGuiCol_NavCursor) == *theme.colors.focus,
                        "Native input, text, check and focus colors must follow the product theme");
                auto *draw = ImGui::GetWindowDrawList();
                int begin = draw->VtxBuffer.Size;
                const auto measured = MeasureButton(ui, "Primary");
                Button(ui, "primary", "Primary", 170, true);
                Require(Near(measured.preferred.height, 47) && Near(ImGui::GetItemRectSize().y, s.Px(47)),
                        "Button measurement and drawing must use component overrides in LU");
                Require(HasColor(*draw, begin, *theme.colors.primary),
                        "Custom button still uses an old palette");
                begin = draw->VtxBuffer.Size;
                bool enabled = true;
                Switch(ui, "switch", enabled);
                Require(Near(ImGui::GetItemRectSize().x, s.Px(56)) &&
                            HasColor(*draw, begin, theme.palette.primary),
                        "Switch must follow both component geometry and the common primary color");
                std::array<char, 32> text{"native input"};
                Input(ui, "input", text, 200);
                Require(Near(ImGui::GetItemRectSize().y, s.Px(38)),
                        "Native input must follow control height");
                begin = draw->VtxBuffer.Size;
                Text("Legacy muted", true);
                Require(HasColor(*draw, begin, theme.palette.muted),
                        "Legacy text must inherit scoped muted color");
                begin = draw->VtxBuffer.Size;
                Text(ui, "Semantic primary", {.tone = TextTone::Primary});
                Require(HasColor(*draw, begin, theme.palette.primary),
                        "Semantic text must follow primary color");

                const auto start = ImGui::GetCursorScreenPos();
                int calls = 0;
                Card(ui, "card", {360, 160}, CardSlots{.body = [&] {
                         ++calls;
                         Require(std::abs(ImGui::GetCursorScreenPos().x - start.x - s.Px(23)) < 1.f,
                                 "Card body must follow the configured padding");
                         Text("Body");
                     }});
                Require(calls == 1, "Theme application must not replay content slots");

                float firstEnd = 0, secondStart = 0;
                Form(ui, "inherited-form", {.labelPosition = LabelPosition::Left, .labelWidth = 100},
                     [&](FormContext &form) {
                         Require(Near(form.Options().itemGap, 15),
                                 "Form context must report effective theme defaults");
                         const float originX = ImGui::GetCursorScreenPos().x;
                         FormItem(form, "first", "First", [&](float) {
                             Require(Near(ImGui::GetCursorScreenPos().x - originX, s.Px(117)),
                                     "Form label gap must inherit the spacing scale");
                             Switch(ui, "value", enabled);
                         });
                         firstEnd = ImGui::GetItemRectMax().y;
                         FormItem(form, "second", "Second", [&](float) {
                             secondStart = ImGui::GetCursorScreenPos().y;
                             Switch(ui, "value", enabled);
                         });
                     });
                Require(std::abs(secondStart - firstEnd - s.Px(15)) < 1.f,
                        "Form item gap must inherit the theme with native cursor pixel snapping");
                Form(ui, "local-form", {.itemGap = 0}, [&](FormContext &form) {
                    Require(Near(form.Options().itemGap, 0) && Near(ImGui::GetStyle().ItemSpacing.y, 0),
                            "Explicit local zero must override the theme");
                });
            });
    }
}
void DerivedColorsAndIsolation()
{
    Fixture f;
    ImU32 originalHover = 0, greenHover = 0;
    f.Frame([&] { originalHover = ImGui::GetColorU32(ImGuiCol_ButtonHovered); });
    auto theme = f.ui->GetTheme();
    theme.palette.primary = IM_COL32(31, 209, 141, 255);
    f.ui->SetTheme(theme);
    f.Frame([&] {
        greenHover = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
        Require(greenHover != originalHover, "Primary changes must derive hover colors automatically");
        const ImGuiStyle outer = ImGui::GetStyle();
        const float outerFont = ImGui::GetFontSize();
        {
            StyleScope inner(*f.other, {144, {1800, 1400}, {1800, 1400}});
            Require(ImGui::GetColorU32(ImGuiCol_ButtonHovered) == originalHover,
                    "Another instance must keep its own default theme");
            Require(Near(ImGui::GetFontSize(), 23.f),
                    "Nested instance font must use its own DPI and native pixel rounding");
        }
        Require(ImGui::GetColorU32(ImGuiCol_ButtonHovered) == greenHover &&
                    Near(ImGui::GetFontSize(), outerFont) &&
                    Near(ImGui::GetStyle().FrameRounding, outer.FrameRounding),
                "Nested scopes must restore the preceding product style and font");
        bool rejected = false;
        try
        {
            f.ui->SetTheme(theme);
        }
        catch (const std::logic_error &)
        {
            rejected = true;
        }
        Require(rejected, "Changing a theme inside its active scope must be rejected");
    });
    theme.colors.hovered = IM_COL32(219, 181, 41, 255);
    f.ui->SetTheme(theme);
    f.Frame([&] {
        Require(ImGui::GetColorU32(ImGuiCol_ButtonHovered) == *theme.colors.hovered,
                "An explicit semantic override must win over the palette");
    });
    theme.colors.hovered.reset();
    f.ui->SetTheme(theme);
    f.Frame([&] {
        Require(ImGui::GetColorU32(ImGuiCol_ButtonHovered) == greenHover,
                "Clearing an override must restore derived inheritance");
    });
}
void SemanticCoverageAndTypography()
{
    Fixture f;
    Theme t;
    t.colors.primary = IM_COL32(85, 31, 153, 255);
    t.colors.onPrimary = IM_COL32(219, 243, 117, 255);
    t.colors.knob = IM_COL32(171, 87, 29, 255);
    t.colors.selected = IM_COL32(37, 111, 161, 255);
    t.colors.selectedHovered = IM_COL32(43, 127, 179, 255);
    t.colors.selectedPressed = IM_COL32(19, 91, 139, 255);
    t.colors.textSelection = IM_COL32(91, 45, 127, 255);
    t.colors.status.success.surface = IM_COL32(23, 81, 67, 255);
    t.colors.status.success.border = IM_COL32(51, 191, 127, 255);
    t.colors.avatarSurface = IM_COL32(101, 41, 79, 255);
    t.colors.avatarBorder = IM_COL32(237, 119, 177, 255);
    t.typography = {.body = 16, .small = 11, .title = 27, .brand = 35};
    f.ui->SetTheme(t);
    f.ui->Messages().Success("Themed message", {.duration = 0});
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (int frame = 0; frame < 2; ++frame)
        {
            f.Frame([&] {
                auto &ui = *f.ui;
                auto &draw = *ImGui::GetWindowDrawList();
                Require(ImGui::GetColorU32(ImGuiCol_Header) == *t.colors.selected &&
                            ImGui::GetColorU32(ImGuiCol_TextSelectedBg) == *t.colors.textSelection,
                        "Native selection colors must have independent semantics");
                int begin = draw.VtxBuffer.Size;
                Button(ui, "primary-semantic", "Primary", 140, true);
                Require(HasColor(draw, begin, *t.colors.primary) &&
                            HasColor(draw, begin, *t.colors.onPrimary),
                        "Primary button surface and foreground must use separate roles");
                bool checked = true;
                begin = draw.VtxBuffer.Size;
                Checkbox(ui, "selected-semantic", "Selection", checked);
                Require(HasColor(draw, begin, *t.colors.selected) &&
                            !HasColor(draw, begin, *t.colors.primary),
                        "Selection must not reuse a primary button surface override");
                int selected = 1;
                constexpr SegmentedItem items[]{{1, "a", "A"}, {2, "b", "B"}};
                begin = draw.VtxBuffer.Size;
                Segmented(ui, "segmented-semantic", items, selected, 180);
                Require(HasColor(draw, begin, *t.colors.selected), "Segmented must use selection semantics");
                begin = draw.VtxBuffer.Size;
                Badge(ui, "badge-semantic", 3, [&] { Text(ui, "Badge"); });
                Require(HasColor(draw, begin, *t.colors.onPrimary) && !HasColor(draw, begin, *t.colors.knob),
                        "Badge foreground must not depend on switch knob color");
                begin = draw.VtxBuffer.Size;
                Tag(ui, "tag-semantic", "Success", {.tone = TagTone::Success});
                Require(HasColor(draw, begin, *t.colors.status.success.surface) &&
                            HasColor(draw, begin, *t.colors.status.success.border),
                        "Tag must consume shared status surface and border overrides");
                begin = draw.VtxBuffer.Size;
                Alert(ui, "alert-semantic", "Success", "Description",
                      {.tone = TextTone::Success, .width = 240});
                Require(HasColor(draw, begin, *t.colors.status.success.surface),
                        "Alert must consume the same status surface as Tag");
                begin = draw.VtxBuffer.Size;
                Avatar(ui, "avatar-semantic", "A");
                Require(HasColor(draw, begin, *t.colors.avatarSurface) &&
                            HasColor(draw, begin, *t.colors.avatarBorder),
                        "Avatar colors must be overridable");
                const float surroundingFont = ImGui::GetFontSize();
                for (auto size : {TextSize::Small, TextSize::Body, TextSize::Title, TextSize::Brand})
                {
                    const TextOptions o{.width = 180, .widthMode = TextWidthMode::Fixed, .size = size};
                    const auto measured = MeasureText(ui, "Text role", o);
                    Text(ui, "Text role", o);
                    Require(Near(ImGui::GetItemRectSize().y, ui.Scale().Px(measured.preferred.height)),
                            "Text role measurement and drawing must agree at each system DPI");
                    const float lu = size == TextSize::Small   ? 11.f
                                     : size == TextSize::Body  ? 16.f
                                     : size == TextSize::Title ? 27.f
                                                               : 35.f;
                    Require(Near(ImGui::GetItemRectSize().y, std::round(ui.Scale().Px(lu))),
                            "Text size must resolve the selected theme typography role");
                    Require(Near(ImGui::GetFontSize(), surroundingFont), "Text must restore the font scope");
                }
                DrawMessages(ui, {700, 100, 600, 400});
            });
            bool messageSurface = false, messageBorder = false;
            const auto *data = ImGui::GetDrawData();
            for (const auto *draw : data->CmdLists)
            {
                if (!draw->_OwnerName ||
                    std::string_view(draw->_OwnerName).find("##VioletMessage_") == std::string_view::npos)
                    continue;
                messageSurface |= HasColor(*draw, 0, *t.colors.status.success.surface);
                messageBorder |= HasColor(*draw, 0, *t.colors.status.success.border);
            }
            Require(messageSurface && messageBorder, "Message must consume shared success appearance");
        }
    }
    // A subsequent palette edit must retain explicit overrides and reset must restore inheritance.
    const auto initialSelected = *t.colors.selected;
    t.palette.primary = IM_COL32(211, 89, 137, 255);
    f.ui->SetTheme(t);
    f.Frame([&] {
        Require(ImGui::GetColorU32(ImGuiCol_Header) == initialSelected,
                "Explicit selected override must survive palette changes");
    });
    t.colors.selected.reset();
    f.ui->SetTheme(t);
    f.Frame([&] {
        Require(ImGui::GetColorU32(ImGuiCol_Header) != initialSelected,
                "Clearing selected override must restore palette inheritance");
    });
}
void NativeOptionFocusStyle()
{
    Fixture f;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    Theme theme;
    theme.colors.focus = IM_COL32(239, 79, 181, 255);
    theme.border.focusWidth = 0;
    f.ui->SetTheme(theme);
    bool focused = false, outline = false;
    const auto draw = [&] {
        auto &list = *ImGui::GetWindowDrawList();
        const int begin = list.VtxBuffer.Size;
        violet_ui::detail::OptionRow(*f.ui, "native-row", "Native option", true, false, {}, TextTone::Normal);
        focused = ImGui::IsItemFocused();
        outline = HasColor(list, begin, *theme.colors.focus);
    };
    f.Frame(draw);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
    f.Frame(draw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
    f.Frame(draw);
    Require(focused && !outline, "Zero focus width must also suppress a native option outline");
    theme.border.focusWidth = 3;
    f.ui->SetTheme(theme);
    f.Frame(draw);
    Require(focused && outline, "Native options must use the product focus drawing and color");
}
void SameInstanceNestedDpi()
{
    Fixture f;
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        f.Frame([&] {
            const float scale = f.ui->Scale().Factor(), font = ImGui::GetFontSize();
            const float rounding = ImGui::GetStyle().FrameRounding;
            try
            {
                StyleScope inner(*f.ui, {240});
                Require(Near(f.ui->Scale().Factor(), 2.5f), "Inner scope must use its supplied DPI");
                {
                    StyleScope third(*f.ui, {96});
                }
                Require(Near(f.ui->Scale().Factor(), 2.5f), "Third scope must restore the inner DPI");
                throw 37; // Exercise scope unwinding independently of assertion exceptions.
            }
            catch (int)
            {
            }
            Require(Near(f.ui->Scale().Factor(), scale) && Near(ImGui::GetFontSize(), font) &&
                        Near(ImGui::GetStyle().FrameRounding, rounding),
                    "Nested scope must restore scale, font and native style together on unwind");
            const auto measured = MeasureButton(*f.ui, "After inner").preferred;
            Button(*f.ui, "after-inner", "After inner");
            Require(Near(ImGui::GetItemRectSize().y, f.ui->Scale().Px(measured.height)),
                    "Widgets after the nested scope must use the restored geometry");
        });
        Require(Near(f.ui->Scale().Factor(), dpi / 96.f),
                "Outermost scope must retain the latest frame display snapshot");
    }
}
void AlphaAndHostRestoration()
{
    Fixture f;
    auto theme = f.ui->GetTheme();
    theme.colors.primary = IM_COL32(171, 91, 29, 220);
    theme.state.disabledAlpha = 0.35f;
    f.ui->SetTheme(theme);
    ImGui::GetStyle().Alpha = 0.8f;
    ImGui::GetStyle().FrameRounding = 23;
    ImGui::GetStyle().FramePadding = {13, 17};
    const ImGuiStyle host = ImGui::GetStyle();
    f.Frame([&] {
        ImGui::BeginDisabled();
        auto *draw = ImGui::GetWindowDrawList();
        const int begin = draw->VtxBuffer.Size;
        Button(*f.ui, "disabled", "Disabled", 160, true);
        Require(HasColor(*draw, begin, WithAlpha(*theme.colors.primary, 0.8f * 0.35f)),
                "Host, theme color and disabled alpha must each be applied once");
        ImGui::EndDisabled();
    });
    const auto &restored = ImGui::GetStyle();
    Require(Near(restored.Alpha, host.Alpha) && Near(restored.DisabledAlpha, host.DisabledAlpha) &&
                Near(restored.FrameRounding, host.FrameRounding) &&
                Near(restored.FramePadding.x, host.FramePadding.x) &&
                Near(restored.FramePadding.y, host.FramePadding.y),
            "Product scope must restore all modified host metrics");
    for (int i = 0; i < ImGuiCol_COUNT; ++i)
        Require(ImGui::ColorConvertFloat4ToU32(restored.Colors[i]) ==
                    ImGui::ColorConvertFloat4ToU32(host.Colors[i]),
                "Product scope leaked a native color into the host");
}
void ScrollbarColors()
{
    Fixture f;
    auto theme = f.ui->GetTheme();
    constexpr ImU32 inherited = IM_COL32(27, 201, 117, 255);
    constexpr ImU32 local = IM_COL32(219, 51, 137, 255);
    theme.colors.scrollbarThumb = inherited;
    f.ui->SetTheme(theme);
    ScrollbarOptions options;
    options.visibility = ScrollbarVisibility::Always;
    const auto draw = [&] {
        Scrollbar(*f.ui, "scroll", {300, 160}, [] { ImGui::Dummy({200, 800}); }, options);
    };
    const auto contains = [](ImU32 color) {
        const auto *data = ImGui::GetDrawData();
        for (const auto *list : data->CmdLists)
            if (HasColor(*list, 0, color))
                return true;
        return false;
    };
    for (int frame = 0; frame < 3; ++frame)
        f.Frame(draw);
    Require(contains(inherited), "Shared scrollbar drawing must receive the product's resolved thumb color");
    options.thumbColor = local;
    f.Frame(draw);
    Require(contains(local) && !contains(inherited), "Explicit scrollbar color must override the theme");
}
void Validation()
{
    Fixture f;
    const auto original = f.ui->GetTheme();
    const auto reject = [&](const std::function<void(Theme &)> &mutate) {
        auto invalid = original;
        invalid.palette.primary = IM_COL32(255, 0, 0, 255);
        mutate(invalid);
        bool rejected = false;
        try
        {
            f.ui->SetTheme(invalid);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected && f.ui->GetTheme().palette.primary == original.palette.primary,
                "Invalid configuration must not partially replace the current theme");
    };
    reject([](Theme &t) { t.spacing.sm = std::numeric_limits<float>::quiet_NaN(); });
    reject([](Theme &t) { t.radii.md = -1; });
    reject([](Theme &t) { t.typography.body = 0; });
    reject([](Theme &t) { t.components.colorPicker.checkerSize = 0.f; });
    reject([](Theme &t) { t.components.button.minimumWidth = 200.f; });
    reject([](Theme &t) { t.components.closeButton.size = 0.f; });
    reject([](Theme &t) { t.components.closeButton.glyphSize = 100.f; });
    reject([](Theme &t) { t.components.dialog.sectionGap = -1.f; });
    reject([](Theme &t) { t.components.toggle.knobRadius = 100.f; });
    reject([](Theme &t) { t.state.disabledAlpha = 1.5f; });
    reject([](Theme &t) { t.border.width = std::numeric_limits<float>::infinity(); });
    auto valid = original;
    valid.radii.xs = 0;
    valid.border.width = 0;
    valid.border.focusWidth = 0;
    valid.motion.response = 0;
    valid.colors.border = IM_COL32(199, 54, 62, 255);
    f.ui->SetTheme(valid);
    f.Frame([&] {
        Require(Near(ImGui::GetStyle().FrameRounding, 0) && Near(ImGui::GetStyle().FrameBorderSize, 0),
                "Zero radius/border are valid explicit configurations");
        Require(Near(violet_ui::detail::UiAccess::Animate(*f.ui, 901, 0), 0) &&
                    Near(violet_ui::detail::UiAccess::Animate(*f.ui, 901, 1), 1),
                "Zero animation response must give immediate feedback");
        auto *draw = ImGui::GetWindowDrawList();
        const int begin = draw->VtxBuffer.Size;
        Button(*f.ui, "borderless", "Borderless", 160);
        Require(!HasColor(*draw, begin, *valid.colors.border),
                "Zero border must omit drawing rather than becoming ImGui's minimum one-pixel stroke");
    });
}
} // namespace
int main()
{
    try
    {
        ConfigurationAndDpi();
        DerivedColorsAndIsolation();
        SemanticCoverageAndTypography();
        NativeOptionFocusStyle();
        SameInstanceNestedDpi();
        AlphaAndHostRestoration();
        ScrollbarColors();
        Validation();
        std::cout << "Theme configuration, inheritance, DPI, isolation and host restoration passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
