#include <algorithm>
#include <array>
#include <cmath>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <slate_ui/Style.h>
#include <slate_ui/components/Select.h>
#include <slate_ui/widgets/Button.h>
#include <slate_ui/widgets/Input.h>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/widgets/Button.h>
namespace
{
void Require(bool ok, const char *message)
{
    if (!ok)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < .01f;
}
} // namespace
int main()
{
    try
    {
        ImGui::CreateContext();
        auto nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1200, 900};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        {
            slate_ui::Context slate(*nativeRuntime);
            violet_ui::Context violet(*nativeRuntime);
            const auto host = ImGui::GetStyle();
            std::array<char, 32> value{"caller data"};
            std::optional<int> choice = 1;
            constexpr std::array items{slate_ui::SelectOption{1, "one", "Same"},
                                       slate_ui::SelectOption{2, "two", "Same"}};
            for (float dpi : {96.f, 144.f, 96.f})
            {
                ImGui::NewFrame();
                ImGui::SetNextWindowPos({20, 20});
                ImGui::SetNextWindowSize({1000, 800});
                ImGui::Begin("isolation", nullptr, ImGuiWindowFlags_NoSavedSettings);
                {
                    slate_ui::StyleScope light(slate, {dpi, {1200, 900}, {1200, 900}});
                    const auto lightColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);
                    const float lightScale = slate.Scale().Factor(), lightFont = ImGui::GetFontSize();
                    try
                    {
                        slate_ui::StyleScope nested(slate, {240});
                        Require(Near(slate.Scale().Factor(), 2.5f), "Nested Slate DPI was not applied");
                        throw 37;
                    }
                    catch (int)
                    {
                    }
                    Require(Near(slate.Scale().Factor(), lightScale) && Near(ImGui::GetFontSize(), lightFont),
                            "Nested Slate scope must restore scale with the font on unwind");
                    slate_ui::Button(slate, "action", "Same");
                    const auto id = ImGui::GetItemID();
                    slate_ui::Button(slate, "action", "Changed label");
                    Require(id == ImGui::GetItemID(), "Label changed Slate identity");
                    Require(Near(ImGui::GetItemRectSize().y,
                                 std::max(slate.Scale().Px(slate.GetTheme().controlHeight),
                                          ImGui::GetFrameHeight())),
                            "Slate DPI drift");
                    slate_ui::Input(slate, "input", value, 220);
                    slate_ui::Select(slate, "select", items, choice, 220);
                    {
                        violet_ui::StyleScope dark(violet, {dpi, {1200, 900}, {1200, 900}});
                        violet_ui::Button(violet, "action", "Other product");
                        Require(ImGui::GetItemID() != id, "Products share widget IDs");
                    }
                    Require(ImGui::GetStyleColorVec4(ImGuiCol_Text).x == lightColor.x,
                            "Nested product failed to restore style");
                    bool rejected = false;
                    try
                    {
                        slate.SetTheme(slate.GetTheme());
                    }
                    catch (const std::logic_error &)
                    {
                        rejected = true;
                    }
                    Require(rejected, "Theme mutation allowed during drawing");
                }
                ImGui::End();
                ImGui::Render();
                Require(Near(slate.Scale().Factor(), dpi / 96.f),
                        "Slate must retain the outermost frame DPI snapshot");
                Require(Near(ImGui::GetStyle().FramePadding.y, host.FramePadding.y), "Host metrics leaked");
                Require(ImGui::GetStyleColorVec4(ImGuiCol_Text).x == host.Colors[ImGuiCol_Text].x,
                        "Host palette leaked");
                Require(choice == 1 && std::string_view(value.data()) == "caller data",
                        "Passive drawing changed business state");
            }
            auto invalid = slate.GetTheme();
            invalid.gap = -1;
            bool rejected = false;
            try
            {
                slate.SetTheme(invalid);
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            Require(rejected && slate.GetTheme().gap >= 0, "Invalid theme partially applied");
            auto theme = slate.GetTheme();
            theme.palette.accent = IM_COL32(220, 40, 80, 255);
            slate.SetTheme(theme);
            ImGui::NewFrame();
            {
                slate_ui::StyleScope style(slate, {96, {1200, 900}, {1200, 900}});
                const auto hover = ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered);
                Require(hover.x > hover.y, "Hover color failed to inherit new accent");
            }
            ImGui::EndFrame();
        }
        nativeRuntime.reset();
        ImGui::DestroyContext();
        std::cout << "Product isolation checks passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
