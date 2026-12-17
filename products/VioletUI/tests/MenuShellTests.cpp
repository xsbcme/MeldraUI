#include <array>
#include <cmath>
#include <cstring>
#include <imgui_internal.h>
#include <iostream>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/widgets/Text.h>
namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 1.1f;
}
ImGuiWindow *Window(const char *part)
{
    for (auto *window : ImGui::GetCurrentContext()->Windows)
        if (window->Active && window->ParentWindow &&
            (!window->ParentWindow->ParentWindow ||
             (!window->ParentWindow->ParentWindow->ParentWindow &&
              std::strstr(window->ParentWindow->Name, "##ScrollbarShell"))) &&
            std::strstr(window->Name, part))
            return window;
    throw std::runtime_error("Expected active menu child not found");
}
void MenuShell(violet_ui::Context &ui)
{
    using namespace violet_ui;
    std::array<Page, 30> pages;
    std::array<std::string, 30> ids;
    for (size_t i = 0; i < pages.size(); ++i)
    {
        ids[i] = "page-" + std::to_string(i);
        pages[i] = {ids[i].c_str(), "Page", "Description"};
    }
    MenuState state;
    std::string_view footer = "v0.12.0\nBuild 123";
    int calls = 0;
    std::size_t pageCount = pages.size();
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        state.placement.Reset();
        const auto draw = [&] {
            ImGui::NewFrame();
            DrawMenu(ui, "shell-test", std::span(pages).first(pageCount), state,
                     {dpi, {2400, 1800}, {2400, 1800}},
                     [&](Context &context, int) {
                         ++calls;
                         Text(context, "Menu body");
                     },
                     {.footerText = footer});
            ImGui::Render();
        };
        for (int i = 0; i < 3; ++i)
            draw();
        auto *fixed = Window("/footer_");
        auto *navigation = Window("/area_");
        const auto position = fixed->Pos, extent = fixed->Size;
        const float scale = dpi / 96;
        Require(Near(extent.x, 88 * scale) && Near(extent.y, 40 * scale),
                "Two-line footer uses themed text and padding with a single DPI conversion");
        Require(Near(position.y + extent.y, fixed->ParentWindow->Pos.y + fixed->ParentWindow->Size.y),
                "Version footer stays attached to the menu bottom");
        Require(navigation->Pos.y + navigation->Size.y <= position.y && navigation->ScrollMax.y > 0,
                "Overflowing navigation reserves the fixed footer area");
        Require(
            Near(navigation->WorkRect.Min.x + navigation->WorkRect.GetWidth() / 2, position.x + extent.x / 2),
            "Navigation content stays on the full sidebar centerline outside its scrollbar rail");
        Require(
            Near(navigation->WorkRect.Min.x - position.x, position.x + extent.x - navigation->WorkRect.Max.x),
            "Navigation has balanced left and right gutters while preserving its safe rail");
        const float navHeight = navigation->Size.y;
        ImGui::SetScrollY(navigation, navigation->ScrollMax.y);
        draw();
        fixed = Window("/footer_");
        Require(Window("/area_")->Scroll.y > 0, "Navigation must actually scroll during this check");
        Require(Near(fixed->Pos.y, position.y) && Near(fixed->Size.y, extent.y) && Near(fixed->Scroll.y, 0),
                "Scrolling navigation must not move or scroll the footer");
        footer = {};
        draw();
        Require(Near(Window("/area_")->Size.y, navHeight + extent.y),
                "An omitted footer returns its full allocation to navigation");
        footer = "v0.12.0\nBuild 123";
        pageCount = 3;
        for (int i = 0; i < 3; ++i)
            draw();
        navigation = Window("/area_");
        Require(Near(navigation->ScrollMax.y, 0) &&
                    Near(navigation->WorkRect.Min.x + navigation->WorkRect.GetWidth() / 2,
                         position.x + extent.x / 2),
                "Non-overflowing navigation keeps the same sidebar centerline as overflowing navigation");
        pageCount = pages.size();
    }
    Require(calls == 32, "Menu composition submits its page once per frame");
}
} // namespace
int main()
{
    try
    {
        ImGui::CreateContext();
        auto runtime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {2400, 1800};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        {
            violet_ui::Context ui(*runtime);
            auto theme = ui.GetTheme();
            theme.components.menu.width = 720.f;
            theme.components.menu.height = 360.f;
            ui.SetTheme(theme);
            MenuShell(ui);
        }
        runtime.reset();
        ImGui::DestroyContext();
        std::cout << "Menu footer placement, navigation overflow and DPI passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
