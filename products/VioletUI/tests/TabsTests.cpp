#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <imgui_internal.h>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/Style.h>
#include <violet_ui/components/Tabs.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Checkbox.h>

namespace
{
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 1.1f;
}
ImGuiWindow *Find(const char *part)
{
    for (auto *w : ImGui::GetCurrentContext()->Windows)
        if (w->Active && std::strstr(w->Name, part))
            return w;
    throw std::runtime_error(std::string("Missing child: ") + part);
}
struct Fixture
{
    std::unique_ptr<meldra::Runtime> runtime;
    std::unique_ptr<Context> ui;
    float width = 260, dpi = 96;
    int selected = 0, calls = 0, changes = 0;
    bool disabled = false, checked = false, ancestor = false;
    ImVec2 field;
    float tabHeight = 0, lastStart = 0, lastEnd = 0;
    Fixture()
    {
        ImGui::CreateContext();
        runtime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1800, 1400};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*runtime);
    }
    ~Fixture()
    {
        ui.reset();
        runtime.reset();
        ImGui::DestroyContext();
    }
    void Content()
    {
        ++calls;
        Checkbox(*ui, "check", "Editable value", checked);
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        field = {(a.x + b.x) / 2, (a.y + b.y) / 2};
        for (int i = 0; i < 40; ++i)
            Text("Scrollable pane content");
    }
    void Draw()
    {
        ImGui::NewFrame();
        {
            StyleScope style(*ui, {dpi});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1600, 1200});
            ImGui::Begin("Tabs test", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
            ImGui::BeginChild("allocation", ui->Scale().Px(width, 280), 0,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            ImGui::BeginDisabled(ancestor);
            tabHeight = MeasureButton(*ui, "First long tab").preferred.height;
            lastStart = 0;
            for (const char *label : {"First long tab", "Second long tab", "Third long tab"})
                lastStart += MeasureButton(*ui, label).preferred.width + ui->GetTheme().spacing.xxs;
            lastEnd = lastStart + MeasureButton(*ui, "Last long tab").preferred.width;
            const std::array panes{TabPane{0, "first", "First long tab", [&] { Content(); }},
                                   TabPane{1, "second", "Second long tab", [&] { Content(); }},
                                   TabPane{2, "third", "Third long tab", [&] { Content(); }},
                                   TabPane{3, "last", "Last long tab", [&] { Content(); }},
                                   TabPane{4, "locked", "Locked tab", [&] { Content(); }, true}};
            if (Tabs(*ui, "tabs", panes, selected, {.disabled = disabled, .height = 0.f}))
                ++changes;
            ImGui::EndDisabled();
            ImGui::EndChild();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(int n = 3)
    {
        for (int i = 0; i < n; ++i)
            Draw();
    }
    void Click(ImVec2 point)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Draw();
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        Draw();
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        Draw();
    }
    void Key(ImGuiKey key)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Draw();
        ImGui::GetIO().AddKeyEvent(key, false);
        Draw();
    }
};
void Overflow()
{
    Fixture f;
    f.Settle();
    Require(f.calls == 3, "Only the selected pane runs once per frame");
    auto *strip = Find("/strip_");
    const float headerHeight = f.tabHeight;
    Require(Near(strip->Size.y, headerHeight), "Narrow tabs remain a single row");
    Require(strip->ScrollMax.x > 0 && Near(strip->Scroll.y, 0), "Header overflows horizontally only");
    const ImVec2 next{strip->Pos.x + strip->Size.x + headerHeight / 2, strip->Pos.y + headerHeight / 2};
    f.Click(next);
    f.Draw();
    Require(strip->Scroll.x > 0 && f.selected == 0 && f.changes == 0,
            "Arrow scrolls without changing the selected business value");
    const float offset = strip->Scroll.x;
    f.Settle();
    Require(Near(strip->Scroll.x, offset), "Manual browsing must not snap back to the active tab");
    f.selected = 3;
    f.Settle();
    const float start = f.lastStart, end = f.lastEnd;
    Require(start >= strip->Scroll.x - 1 && end <= strip->Scroll.x + strip->Size.x + 1,
            "External selection reveals the full active tab");
    f.Click({strip->Pos.x + start - strip->Scroll.x + 20, strip->Pos.y + headerHeight / 2});
    Require(f.selected == 3 && f.changes == 0, "Clicking current tab does not report a selection change");
    f.selected = 0;
    f.Settle();
    Require(Near(strip->Scroll.x, 0), "Returning to the first tab reveals the leading edge");
    f.Click({strip->Pos.x - headerHeight / 2, strip->Pos.y + headerHeight / 2});
    f.Draw();
    Require(Near(strip->Scroll.x, 0), "Leading arrow is disabled at its boundary");
    f.disabled = true;
    f.Click(next);
    f.Draw();
    Require(Near(strip->Scroll.x, 0), "Disabled tabs cannot scroll through arrows");
    f.Click(f.field);
    Require(!f.checked, "Disabled tabs disable the selected pane");
    f.disabled = false;
    f.ancestor = true;
    f.Click(next);
    f.Draw();
    Require(Near(strip->Scroll.x, 0), "Ancestor disabling takes precedence");
    f.ancestor = false;
    f.Click({strip->Pos.x + 20, strip->Pos.y + headerHeight / 2});
    for (int i = 0; i < 3; ++i)
        f.Key(ImGuiKey_RightArrow);
    f.Settle();
    Require(f.selected == 0 && strip->Scroll.x > 0,
            "Keyboard focus reveals off-screen tabs without selecting them");
    f.Key(ImGuiKey_Enter);
    Require(f.selected > 0 && f.selected < 4 && f.changes == 1,
            "Keyboard activation selects the focused tab once");
    f.changes = 0;
    f.width = 900;
    f.Settle();
    Require(Near(strip->Scroll.x, 0) && Near(strip->ScrollMax.x, 0) && Near(strip->Size.x, 900),
            "Widening removes arrows and restores the full header width");
    f.width = 260;
    f.selected = 3;
    f.Settle();
    f.Click({strip->Pos.x + 10, strip->Pos.y + headerHeight / 2});
    Require(f.selected != 3 && f.changes == 1, "Visible earlier tab can activate through the clipped strip");
    f.selected = 99;
    const int calls = f.calls;
    f.Settle();
    Require(f.calls == calls && f.selected == 99, "Unknown selection is preserved without executing content");
}
void FixedHeader()
{
    Fixture f;
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        f.selected = 3;
        f.Settle();
        auto *strip = Find("/strip_");
        auto *body = Find("/area_");
        const auto p = strip->Pos;
        const float scale = dpi / 96;
        Require(body->ScrollMax.y > 0, "Bounded pane must actually overflow");
        ImGui::SetScrollY(body, body->ScrollMax.y);
        f.Draw();
        Require(body->Scroll.y > 0 && Near(strip->Pos.y, p.y) && Near(strip->Scroll.y, 0),
                "Scrolling content leaves the header and its hit region fixed");
        Require(Near(strip->Size.y, f.tabHeight * scale),
                "Header geometry scales once and survives DPI round trips");
        Require(Near(strip->ParentWindow->Scroll.y, 0), "Parent allocation remains stationary");
    }
}
void MenuComposition()
{
    Fixture f;
    MenuState state;
    const Page pages[]{{"page", "Page", "Fixed tab header"}};
    const auto draw = [&] {
        ImGui::NewFrame();
        DrawMenu(*f.ui, "tabs-menu", pages, state, {96, {1800, 1400}, {1800, 1400}},
                 [&](Context &ui, int) {
                     const TabPane panes[]{{0, "one", "One", [&] { f.Content(); }}};
                     Tabs(ui, "tabs", panes, f.selected, {.height = 0.f});
                 },
                 {.pageScroll = false});
        ImGui::Render();
    };
    for (int i = 0; i < 3; ++i)
        draw();
    auto *header = Find("/strip_");
    ImGuiWindow *body = nullptr;
    for (auto *w : ImGui::GetCurrentContext()->Windows)
        if (w->Active && w->ParentWindow && w->ParentWindow->ParentWindow == header->ParentWindow &&
            std::strstr(w->Name, "/area_") && std::strstr(w->ParentWindow->Name, "##ScrollbarShell"))
            body = w;
    Require(body != nullptr, "Menu must contain the selected pane's scroll viewport");
    const auto p = header->Pos;
    ImGui::SetScrollY(body, body->ScrollMax.y);
    draw();
    Require(body->Scroll.y > 0 && Near(header->Pos.y, p.y) && Near(header->ParentWindow->Scroll.y, 0),
            "Menu pageScroll=false delegates scrolling to the pane below the fixed header");
}
} // namespace
int main()
{
    try
    {
        Overflow();
        FixedHeader();
        MenuComposition();
        std::cout
            << "Tabs overflow, arrows, reveal, disabled inheritance, fixed content, menu and DPI passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
