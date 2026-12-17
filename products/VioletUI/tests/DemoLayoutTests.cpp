#include "../examples/component-demo/DemoMenu.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <imgui_internal.h>
#include <iostream>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using namespace violet_ui;
using namespace violet_ui::example;
void Require(bool value, const std::string &message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool IsCard(const ImGuiWindow &window)
{
    const auto *name = std::strrchr(window.Name, '/');
    return name && std::strncmp(name + 1, "card_", 5) == 0;
}
std::vector<ImGuiWindow *> PageCards()
{
    std::vector<ImGuiWindow *> cards;
    for (auto *window : ImGui::GetCurrentContext()->Windows)
    {
        if (!window->Active || !IsCard(*window))
            continue;
        bool nested = false;
        for (auto *parent = window->ParentWindow; parent; parent = parent->ParentWindow)
            nested |= IsCard(*parent);
        if (!nested)
            cards.push_back(window);
    }
    std::sort(cards.begin(), cards.end(), [](const auto *a, const auto *b) {
        return a->Pos.y != b->Pos.y ? a->Pos.y < b->Pos.y : a->Pos.x < b->Pos.x;
    });
    return cards;
}
void CheckGrid(Context &ui, const std::vector<ImGuiWindow *> &cards, const std::string &label)
{
    if (cards.empty())
        return;
    const float scale = ui.Scale().Factor();
    const auto *parent = cards.front()->ParentWindow;
    const float available = parent->WorkRect.GetWidth() / scale;
    const float gap = ui.GetTheme().spacing.lg;
    const size_t columns = available >= 600 + gap ? 2 : 1;
    const float cardWidth = columns == 2 ? (available - gap) / 2 : available;
    const float left = parent->WorkRect.Min.x;
    for (size_t i = 0; i < cards.size(); ++i)
    {
        const auto &card = *cards[i];
        const float expectedX = left + static_cast<float>(i % columns) * (cardWidth + gap) * scale;
        Require(card.ParentWindow == parent, label + "cards share their page layout parent");
        Require(std::abs(card.Pos.x - expectedX) <= 1.1f,
                label + "card " + std::to_string(i) + " must occupy its expected column");
        Require(std::abs(card.Size.x - cardWidth * scale) <= 1.1f,
                label + "card width must match the available columns");
        Require(card.Pos.x + card.Size.x <= parent->WorkRect.Max.x + 1.1f,
                label + "cards must stay inside the available width");
        if (i % columns)
            Require(std::abs(card.Pos.y - cards[i - 1]->Pos.y) <= 1.1f,
                    label + "paired cards must share a row");
        else if (i >= columns)
        {
            float bottom = cards[i - columns]->Pos.y + cards[i - columns]->Size.y;
            for (size_t j = i - columns + 1; j < i; ++j)
                bottom = std::max(bottom, cards[j]->Pos.y + cards[j]->Size.y);
            Require(std::abs(card.Pos.y - bottom - gap * scale) <= 2.1f,
                    label + "card " + std::to_string(i) + ", width " + std::to_string(available) +
                        ", actual gap " + std::to_string(card.Pos.y - bottom) + ", expected " +
                        std::to_string(gap * scale) + ": rows use maximum height and one gap");
        }
    }
}
void CheckCards(Context &ui, int page, size_t expected)
{
    if (page == static_cast<int>(DemoPage::Table))
        for (const auto *window : ImGui::GetCurrentContext()->Windows)
            if (window->Active && std::strstr(window->Name, "/toolbar_"))
                Require(
                    std::abs(window->Size.y - (window->DC.CursorMaxPos.y - window->DC.CursorStartPos.y)) <=
                        1.1f,
                    "Table demo toolbar measurement matches actual content: DPI " +
                        std::to_string(ui.Scale().Factor()) + ", width " + std::to_string(window->Size.x) +
                        ", allocation " + std::to_string(window->Size.y) + ", content " +
                        std::to_string(window->DC.CursorMaxPos.y - window->DC.CursorStartPos.y));
    auto cards = PageCards();
    const std::string label =
        "Page " + std::to_string(page) + ", DPI " + std::to_string(ui.Scale().Factor() * 96) + ": ";
    Require(cards.size() == expected,
            label + "expected " + std::to_string(expected) + " cards, got " + std::to_string(cards.size()));
    if (page == static_cast<int>(DemoPage::Pagination))
    {
        // Its complete pagination composition deliberately spans the page above the grid.
        Require(std::abs(cards.front()->Size.x - cards.front()->ParentWindow->WorkRect.GetWidth()) <= 1.1f,
                label + "full pagination composition must span the available width");
        cards.erase(cards.begin());
    }
    if (page == static_cast<int>(DemoPage::Workspace))
    {
        // The parameter section has its own divider and controls above its two cards.
        CheckGrid(ui, {cards.begin(), cards.end() - 2}, label + "workspace: ");
        CheckGrid(ui, {cards.end() - 2, cards.end()}, label + "parameters: ");
    }
    else
        CheckGrid(ui, cards, label);
}
void Pages(Context &ui)
{
    constexpr std::array<size_t, DemoPageCount> counts{8, 0, 6, 3, 7, 7, 8, 5, 4, 3, 4, 5, 5, 2, 6, 0};
    DemoState state;
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
        for (float width : {980.f, 980.13f, 752.f, 753.f, 480.f, 980.f})
        {
            auto theme = ui.GetTheme();
            theme.components.menu.width = width;
            theme.components.menu.height = 656.f;
            theme.spacing.lg = width == 980.13f ? 16.1f : 16.f;
            ui.SetTheme(theme);
            state.menu.placement.Reset();
            for (int page = 0; page < DemoPageCount; ++page)
            {
                state.menu.selectedPage = page;
                for (int frame = 0; frame < 3; ++frame)
                {
                    ImGui::NewFrame();
                    DrawDemo(ui, state, {dpi, {3200, 2400}, {3200, 2400}}, frame == 0 ? 0.f : 100000.f);
                    CheckCards(ui, page, counts[page]);
                    ImGui::Render();
                }
            }
        }
    for (int variant : {0, 1, 2})
    {
        auto theme = ui.GetTheme();
        theme.components.menu.width = 980.f;
        ui.SetTheme(theme);
        state.menu.placement.Reset();
        state.menu.selectedPage = static_cast<int>(DemoPage::Workspace);
        state.workspace.preview = variant == 0;
        state.workspace.tab = variant == 2 ? 1 : 0;
        for (int frame = 0; frame < 3; ++frame)
        {
            ImGui::NewFrame();
            DrawDemo(ui, state, {96, {3200, 2400}, {3200, 2400}}, 0.f);
            CheckCards(ui, state.menu.selectedPage, variant == 0 ? 6 : 5);
            ImGui::Render();
        }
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
        io.DisplaySize = {3200, 2400};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        {
            Context ui(*runtime);
            Pages(ui);
        }
        runtime.reset();
        ImGui::DestroyContext();
        std::cout
            << "All 15 demo pages: columns, gaps, fractional widths, scroll, hidden cards and DPI passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
