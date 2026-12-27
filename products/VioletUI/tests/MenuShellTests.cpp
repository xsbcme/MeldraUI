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
ImGuiWindow *FindWindow(const char *part)
{
    for (auto *window : ImGui::GetCurrentContext()->Windows)
        if (window->Active && window->ParentWindow &&
            (!window->ParentWindow->ParentWindow ||
             (!window->ParentWindow->ParentWindow->ParentWindow &&
              std::strstr(window->ParentWindow->Name, "##ScrollbarShell"))) &&
            std::strstr(window->Name, part))
            return window;
    return nullptr;
}
ImGuiWindow *Window(const char *part)
{
    if (auto *window = FindWindow(part))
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
void ResponsiveSidebar(violet_ui::Context &ui)
{
    using namespace violet_ui;
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        const float scale = dpi / 96;
        MenuState state;
        state.placement.size = {1000, 500};
        MenuOptions options;
        options.sidebarCollapsible = true;
        options.sidebarExpandedWidth = 240;
        options.sidebarBreakpoint = 600;
        options.footerText = "Application 0.1.0";
        bool expectedCollapsed = false;
        int brands = 0, pageCalls = 0, frames = 0, icons = 0;
        ImRect secondItem;
        float navigationIconCenter = 0;
        std::array<Page, 18> pages;
        std::array<std::string, 18> ids;
        for (size_t i = 0; i < pages.size(); ++i)
        {
            ids[i] = "custom-" + std::to_string(i);
            pages[i] = {ids[i].c_str(), "Custom navigation entry", "Description", IconName::User};
            pages[i].iconSlot = [&, i](meldra::graphics::Canvas &canvas, const auto &bounds,
                                       meldra::Color tint, bool active) {
                ++icons;
                if (i == 0)
                    navigationIconCenter = bounds.x + bounds.width / 2;
                const auto item = ImGui::GetCurrentContext()->LastItemData;
                const auto clip = ImGui::GetWindowDrawList()->GetClipRectMin();
                Require(Near(bounds.width, ui.Scale().Px(MeasureIcon(ui).preferred.width)),
                        "Custom icons receive one DPI conversion");
                Require(bounds.x >= clip.x && active == (state.selectedPage == static_cast<int>(i)),
                        "Custom icons receive clipped geometry and the current selection");
                Require(std::abs(ImGui::ColorConvertU32ToFloat4(tint).w - .5f) < .01f,
                        "Custom navigation tint inherits host alpha exactly once");
                const float markerEnd = item.Rect.Min.x + (8 + 3) * scale;
                Require(bounds.x - markerEnd >= 5 * scale - 1,
                        "The marker keeps a separate gutter before the icon in both sidebar modes");
                canvas.AddRectFilled({bounds.x, bounds.y},
                                     {bounds.x + bounds.width, bounds.y + bounds.height}, tint);
                Require(ImGui::GetCurrentContext()->LastItemData.ID == item.ID,
                        "Custom painting preserves navigation item identity for clicks and tooltips");
                if (i == 1)
                    secondItem = item.Rect;
            };
        }
        options.brandSlot = [&](Context &context, float width, float height, bool collapsed) {
            ++brands;
            Require(collapsed == expectedCollapsed && width > 0 && height > 0,
                    "The brand receives the effective mode and a positive content allocation");
            Require(Near(context.Scale().Px(width), context.Runtime().Draw().AvailablePx().x),
                    "Brand padding is part of the actual child allocation");
            Text(context, collapsed ? "D7" : "D7Lab",
                 {.layout = TextLayout::Ellipsis, .width = width, .size = TextSize::Title});
        };
        const auto draw = [&] {
            ++frames;
            ImGui::NewFrame();
            const float hostAlpha = ImGui::GetStyle().Alpha;
            ImGui::GetStyle().Alpha = .5f;
            DrawMenu(
                ui, "responsive-shell", pages, state, {dpi, {2400, 1800}, {2400, 1800}},
                [&](Context &context, int) {
                    ++pageCalls;
                    Text(context, "Body");
                },
                options);
            Require(ImGui::GetStyle().Alpha == .5f, "The menu restores the inherited style");
            ImGui::GetStyle().Alpha = hostAlpha;
            ImGui::Render();
        };
        const auto width = [&](float value, bool collapsed) {
            expectedCollapsed = collapsed;
            state.placement.size.width = value;
            draw();
            draw();
        };
        const auto rail = [&] {
            const auto *body = Window("/body_");
            return (body->Pos.x - body->ParentWindow->Pos.x) / scale;
        };
        const auto click = [&](ImVec2 point) {
            auto &io = ImGui::GetIO();
            io.AddMousePosEvent(point.x, point.y);
            draw();
            io.AddMouseButtonEvent(0, true);
            draw();
            io.AddMouseButtonEvent(0, false);
            draw();
        };
        draw();
        draw();
        Require(Near(rail(), 240), "Expanded width is the application's LU value");
        auto *navigation = Window("/area_");
        auto *footer = Window("/footer_");
        auto *toggle = Window("/sidebar-toggle_");
        const auto *root = footer->ParentWindow;
        const auto checkTogglePadding = [&] {
            const auto *button = Window("/sidebar-toggle_");
            Require(Near(button->DC.CursorPosPrevLine.y - button->Pos.y, 6 * scale) &&
                        Near(button->Pos.y + button->Size.y - button->DC.CursorMaxPos.y, 6 * scale),
                    "The compact toggle has equal themed padding above and below its hit target");
            Require(button->Size.y / scale < 48,
                    "The toggle toolbar is shorter than a navigation row plus its old outer padding");
        };
        checkTogglePadding();
        const auto *brand = Window("/brand_");
        Require(Near(navigation->Pos.y - brand->Pos.y - brand->Size.y, 24 * scale),
                "The brand has a distinct section gap before navigation rather than an item gap");
        Require(Near(navigation->WorkRect.Min.x - root->Pos.x, 12 * scale) &&
                    Near(root->Pos.x + 240 * scale - navigation->WorkRect.Max.x, 12 * scale),
                "Expanded navigation has equal outer gutters, including its reserved scrollbar rail");
        Require(navigation->Pos.y + navigation->Size.y <= toggle->Pos.y &&
                    toggle->Pos.y + toggle->Size.y <= footer->Pos.y,
                "Scrollable navigation, fixed toggle and fixed footer never overlap");
        const float toggleY = toggle->Pos.y;
        ImGui::SetScrollY(navigation, navigation->ScrollMax.y);
        draw();
        Require(Near(Window("/sidebar-toggle_")->Pos.y, toggleY),
                "Scrolling navigation leaves the toggle fixed");
        ImGui::SetScrollY(Window("/area_"), 0);
        draw();
        draw();
        click(secondItem.GetCenter());
        Require(state.selectedPage == 1, "Clicking a custom icon still selects its page");
        width(800, false);
        Require(Near(rail(), 240), "Window resizing never proportionally squeezes the expanded sidebar");
        width(500, true);
        Require(Near(rail(), 88) && !state.sidebarCollapsed,
                "Responsive collapse preserves the caller's expanded preference");
        Require(!FindWindow("/sidebar-toggle_"), "Automatic collapse hides the unavailable toggle");
        Require(Near(Window("/area_")->Pos.y + Window("/area_")->Size.y, Window("/footer_")->Pos.y),
                "Hiding the toggle returns all of its allocation to navigation");
        width(800, false);
        Require(Near(rail(), 240), "Widening restores the previous expanded preference");
        toggle = Window("/sidebar-toggle_");
        click({toggle->Pos.x + toggle->Size.x / 2, toggle->Pos.y + toggle->Size.y / 2});
        Require(state.sidebarCollapsed, "The fixed toggle writes the caller-owned manual preference");
        expectedCollapsed = true;
        draw();
        Require(Near(rail(), 88), "Manual collapse applies on the next frame without replaying slots");
        checkTogglePadding();
        width(500, true);
        Require(!FindWindow("/sidebar-toggle_"),
                "Forced collapse hides the toggle for either manual preference");
        width(800, true);
        Require(state.sidebarCollapsed && Near(rail(), 88),
                "Responsive round trips retain a manually collapsed preference");
        toggle = Window("/sidebar-toggle_");
        click({toggle->Pos.x + toggle->Size.x / 2, toggle->Pos.y + toggle->Size.y / 2});
        Require(!state.sidebarCollapsed, "The compact toggle can restore the expanded sidebar");
        expectedCollapsed = false;
        draw();
        options.sidebarBreakpoint = 0;
        width(500, true);
        Require(!state.sidebarCollapsed, "Body minimum also causes temporary collapse without a breakpoint");
        options.sidebarAutoCollapse = false;
        width(500, false);
        Require(Near(rail(), 240), "Disabling responsive collapse preserves the explicitly selected width");
        options.footerText = {};
        width(800, false);
        toggle = Window("/sidebar-toggle_");
        Require(
            Near(toggle->Pos.y + toggle->Size.y, toggle->ParentWindow->Pos.y + toggle->ParentWindow->Size.y),
            "The toggle remains usable at the bottom when the version footer is omitted");
        Require(brands == frames && pageCalls == frames && icons > 0,
                "Brand and page slots execute once per visible frame; icon slots are actually exercised");
        int logos = 0;
        options.brandSlot = {};
        options.brandText = "My application with a long brand name";
        meldra::geometry::Rect logo;
        options.brandIconSlot = [&](auto &canvas, const auto &bounds, meldra::Color tint, bool active) {
            ++logos;
            logo = bounds;
            Require(!active && Near(bounds.width, bounds.height) && bounds.width > 0,
                    "A custom logo is square and has no navigation selection state");
            Require(std::abs(ImGui::ColorConvertU32ToFloat4(tint).w - .5f) < .01f,
                    "Custom logo tint inherits host alpha exactly once");
            const auto *header = ImGui::GetCurrentWindow();
            Require(bounds.x >= header->ClipRect.Min.x && bounds.y >= header->ClipRect.Min.y &&
                        bounds.x + bounds.width <= header->ClipRect.Max.x + 1 &&
                        bounds.y + bounds.height <= header->ClipRect.Max.y + 1,
                    "Logo bounds remain inside the padded header clip");
            canvas.AddCircleFilled({bounds.x + bounds.width / 2, bounds.y + bounds.height / 2},
                                   bounds.width / 2, tint);
        };
        const int logoStart = frames;
        draw();
        draw();
        brand = Window("/brand_");
        Require(Near(logo.y + logo.height / 2, brand->Pos.y + brand->Size.y / 2),
                "The built-in brand centers its logo vertically");
        Require(Near(logo.x + logo.width / 2, navigationIconCenter),
                "The expanded logo shares the navigation icon column");
        state.sidebarCollapsed = true;
        expectedCollapsed = true;
        draw();
        draw();
        brand = Window("/brand_");
        Require(Near(logo.x + logo.width / 2, brand->Pos.x + brand->Size.x / 2),
                "The collapsed brand centers its logo in the same compact rail as navigation");
        Require(logos == frames - logoStart,
                "The built-in brand paints a custom logo exactly once per frame");
        auto theme = ui.GetTheme();
        const auto originalTheme = theme;
        theme.components.menu.navigationTop = 120.f;
        ui.SetTheme(theme);
        draw();
        Require(Near(Window("/area_")->Pos.y - Window("/body_")->ParentWindow->Pos.y, 120 * scale),
                "An explicit themed navigation start remains authoritative");
        ui.SetTheme(originalTheme);
        ImGui::GetIO().AddMousePosEvent(-1000, -1000);
    }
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
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        {
            violet_ui::Context ui(*runtime);
            auto theme = ui.GetTheme();
            theme.components.menu.width = 720.f;
            theme.components.menu.height = 360.f;
            ui.SetTheme(theme);
            MenuShell(ui);
            ResponsiveSidebar(ui);
        }
        runtime.reset();
        ImGui::DestroyContext();
        std::cout << "Menu branding, custom icon input, sidebar collapse, footer and DPI passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
