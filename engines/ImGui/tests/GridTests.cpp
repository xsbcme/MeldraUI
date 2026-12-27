#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <imgui.h>
#include <imgui_internal.h>
#include <iostream>
#include <limits>
#include <meldra/containers/ScrollArea.h>
#include <meldra/detail/Grid.h>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <type_traits>

namespace grid = meldra::ui::grid;
using namespace meldra;
using namespace meldra::containers;
void Require(bool ok, const char *message)
{
    if (!ok)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < .05f;
}
struct ExpectedException
{
};
struct Fixture
{
    std::unique_ptr<Runtime> runtime;
    std::unique_ptr<ContainerRuntime> containers;
    std::array<float, 3> widths{100, 140, 220};
    std::array<geometry::Rect, 4> rows{};
    ScrollMetrics metrics;
    Vec2 origin;
    int rowClicks = 0, buttonClicks = 0, wideClicks = 0;
    bool disabled = false, paint = true, requestScroll = false;
    geometry::Point target;
    const Color background = Rgba8(11, 27, 43);
    const Color overlay = Rgba8(211, 39, 173);
    std::function<void()> extra;
    Fixture()
    {
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.DisplaySize = {900, 700};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        runtime = engine::BorrowContext(ImGui::GetCurrentContext());
        containers = std::make_unique<ContainerRuntime>(*runtime);
    }
    ~Fixture()
    {
        containers.reset();
        runtime.reset();
        ImGui::DestroyContext();
    }
    void Frame()
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({20, 20});
        ImGui::SetNextWindowSize({600, 500});
        ImGui::Begin("host", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoSavedSettings);
        const display::ScaleContext scale(96);
        ImGui::BeginDisabled(disabled);
        {
            ScrollArea area(*containers, "body", {160, 100}, scale, {true, true});
            area.PrepareBar(ScrollAxis::Horizontal, 4, 2, 24);
            area.PrepareBar(ScrollAxis::Vertical, 4, 2, 24);
            origin = ImGui::GetCursorScreenPos();
            auto *window = ImGui::GetCurrentWindow();
            const auto padding = ImGui::GetStyle().FramePadding;
            const auto cellPadding = ImGui::GetStyle().CellPadding;
            const int vars = GImGui->StyleVarStack.Size, colors = GImGui->ColorStack.Size;
            {
                grid::Scope table(
                    "grid", std::floor(widths[0]) + std::floor(widths[1]) + std::floor(widths[2]), widths);
                Require(static_cast<bool>(table), "Grid begins");
                Require(GImGui->CurrentTable->InnerWindow == window, "No grid child window");
                for (int row = 0; row < 4; ++row)
                {
                    grid::NextRow(32);
                    const auto before = grid::RowBounds();
                    Require(Near(before.y, origin.y + row * 32), "Exact row origin, no spacing gap");
                    const int vertices = window->DrawList->VtxBuffer.Size;
                    ImGui::PushID(row);
                    if (grid::SelectRow("row", true, 32))
                        ++rowClicks;
                    ImGui::PopID();
                    Require(window->DrawList->VtxBuffer.Size == vertices, "No native row paint");
                    Require(Near(ImGui::GetCursorScreenPos().y, before.y), "Selection restores cell cursor");
                    if (paint)
                        grid::RowBackground(background);
                    for (int col = 0; col < 3; ++col)
                    {
                        (void)grid::Column(col);
                        const auto available = ImGui::GetContentRegionAvail();
                        Require(Near(available.x, std::floor(widths[col])), "Exact fixed cell width");
                        Require(Near(ImGui::GetStyle().FramePadding.x, padding.x) &&
                                    Near(ImGui::GetStyle().CellPadding.y, cellPadding.y),
                                "Layout style never leaks into controls");
                        const auto &clip = window->ClipRect;
                        const auto &cell = GImGui->CurrentTable->Columns[col];
                        Require(Near(clip.Min.x, cell.ClipRect.Min.x) &&
                                    Near(clip.Max.x, cell.ClipRect.Max.x),
                                "Input and drawing share column clip");
                        ImGui::PushID(row);
                        if (col == 0 && ImGui::Button("##wide", {200, 24}))
                            ++wideClicks;
                        if (col == 1 && ImGui::Button("##button", {50, 24}))
                            ++buttonClicks;
                        if (col == 2)
                            ImGui::Dummy({1, 1});
                        ImGui::PopID();
                    }
                    rows[row] = grid::RowBounds();
                    Require(Near(rows[row].height, 32), "Row bounds include current cell without mutation");
                    const auto cellClip = window->ClipRect;
                    const auto cursor = ImGui::GetCursorScreenPos();
                    const auto item = GImGui->LastItemData.ID;
                    const auto drawClip = window->DrawList->_ClipRectStack.back();
                    int calls = 0;
                    grid::PaintRow(*runtime, [&](graphics::Canvas &canvas) {
                        ++calls;
                        const auto clip = window->DrawList->_ClipRectStack.back();
                        Require(Near(clip.x, GImGui->CurrentTable->InnerClipRect.Min.x) &&
                                    Near(clip.z, GImGui->CurrentTable->InnerClipRect.Max.x),
                                "Row paint uses the full table clip, including from offscreen last column");
                        canvas.AddLine({rows[row].x, rows[row].y + 12},
                                       {rows[row].x + rows[row].width, rows[row].y + 12}, overlay);
                    });
                    Require(
                        calls == 1 && Near(window->ClipRect.Min.x, cellClip.Min.x) &&
                            Near(window->ClipRect.Max.x, cellClip.Max.x) &&
                            Near(ImGui::GetCursorScreenPos().x, cursor.x) &&
                            GImGui->LastItemData.ID == item &&
                            Near(window->DrawList->_ClipRectStack.back().z, drawClip.z),
                        "Row paint runs once and restores drawing clip without altering input/layout/items");
                }
            }
            Require(GImGui->CurrentTable == nullptr && GImGui->StyleVarStack.Size == vars &&
                        GImGui->ColorStack.Size == colors,
                    "Scope restores grid and style stacks");
            area.Bar(ScrollAxis::Horizontal, 4, 2, 24);
            area.Bar(ScrollAxis::Vertical, 4, 2, 24);
            metrics = area.Metrics();
            if (requestScroll)
            {
                area.ScrollTo(target);
                requestScroll = false;
            }
        }
        ImGui::EndDisabled();
        if (extra)
            extra();
        ImGui::End();
        ImGui::Render();
    }
    void Warm()
    {
        for (int i = 0; i < 6; ++i)
            Frame();
    }
    void Click(float x, float y)
    {
        auto &io = ImGui::GetIO();
        io.AddMousePosEvent(x, y);
        Frame();
        Frame();
        io.AddMouseButtonEvent(0, true);
        Frame();
        io.AddMouseButtonEvent(0, false);
        Frame();
    }
    void Scroll(float x, float y)
    {
        target = {x, y};
        requestScroll = true;
        Frame();
        Frame();
    }
};
int main()
{
    static_assert(!std::is_copy_constructible_v<grid::Scope> && !std::is_move_constructible_v<grid::Scope>);
    try
    {
        Fixture f;
        f.Warm();
        bool backgroundFirst = false, overlayLast = false;
        for (auto *draw : ImGui::GetDrawData()->CmdLists)
        {
            int bg = -1, button = -1, overlay = -1;
            const auto buttonColor = ImGui::GetColorU32(ImGuiCol_Button);
            for (int index = 0; index < draw->IdxBuffer.Size; ++index)
            {
                const auto color = draw->VtxBuffer[draw->IdxBuffer[index]].col;
                if (color == f.background && bg < 0)
                    bg = index;
                if (color == buttonColor && button < 0)
                    button = index;
                if (color == f.overlay && overlay < 0)
                    overlay = index;
            }
            backgroundFirst |= bg >= 0 && button > bg;
            overlayLast |= button >= 0 && overlay > button;
        }
        Require(backgroundFirst, "Explicit row background paints below all cell controls");
        Require(overlayLast, "Full-row painting survives offscreen last column and renders above controls");
        Require(Near(f.metrics.content.width, 460) && Near(f.metrics.content.height, 128),
                "Grid owns full content extent for both scroll axes");
        f.Click(f.origin.x + 120, f.rows[0].y + 12);
        Require(f.buttonClicks == 1 && f.rowClicks == 0 && f.wideClicks == 0,
                "Overlapping custom control wins, oversized adjacent control is clipped");
        f.Click(f.origin.x + 80, f.rows[1].y + 12);
        Require(f.wideClicks == 1 && f.rowClicks == 0, "First-cell custom control wins over row");
        f.Scroll(190, 0);
        f.Click(f.origin.x + 260, f.rows[0].y + 12);
        Require(f.rowClicks == 1, "Full-row selection works when first column is offscreen");
        ImGui::GetIO().ConfigNavCursorVisibleAlways = true;
        f.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, true);
        f.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, false);
        f.Frame();
        Require(f.rowClicks == 2, "Native keyboard activation is retained without native focus paint");
        f.disabled = true;
        f.Click(f.origin.x + 260, f.rows[0].y + 12);
        Require(f.rowClicks == 2, "Row inherits disabled policy");
        f.disabled = false;
        f.widths = {101.9f, 141.8f, 217.3f};
        f.Frame();
        Require(Near(f.metrics.content.width, 459), "Fractional widths truncate consistently");
        f.widths = {1, 2, 456};
        f.Frame();
        Require(Near(f.metrics.content.width, 459), "Narrow columns ignore native frame-padding minimum");
        f.Scroll(0, 0);
        f.extra = [&] {
            const auto styleVars = GImGui->StyleVarStack.Size;
            const std::array<float, 2> widths{50, 75};
            {
                grid::Scope fixed("fixed", 200, widths);
                grid::NextRow(10);
                grid::Column(0);
                Require(Near(ImGui::GetContentRegionAvail().x, 50), "Leftover width never redistributes");
                grid::Column(1);
                Require(Near(ImGui::GetContentRegionAvail().x, 75), "Last column remains supplied width");
                auto *parent = GImGui->CurrentTable;
                {
                    const std::array<float, 1> nestedWidths{20};
                    grid::Scope nested("nested", 20, nestedWidths);
                    grid::NextRow(6);
                    grid::Column(0);
                    ImGui::Dummy({1, 1});
                }
                Require(GImGui->CurrentTable == parent, "Nested grids restore the outer grid");
            }
            try
            {
                grid::Scope scope("exception", 125, widths);
                grid::NextRow(4);
                grid::Column(1);
                ImGui::Dummy({3, 60});
                const auto bounds = grid::RowBounds();
                Require(Near(bounds.height, 60), "RowBounds includes uncommitted current-cell height");
                const auto clip = ImGui::GetWindowDrawList()->_ClipRectStack.back();
                int calls = 0;
                try
                {
                    grid::PaintRow(*f.runtime, [&](graphics::Canvas &) {
                        ++calls;
                        throw ExpectedException{};
                    });
                }
                catch (const ExpectedException &)
                {
                }
                Require(calls == 1 && Near(ImGui::GetWindowDrawList()->_ClipRectStack.back().z, clip.z),
                        "Throwing row paint restores its clip");
                throw ExpectedException{};
            }
            catch (const ExpectedException &)
            {
            }
            Require(!GImGui->CurrentTable && GImGui->StyleVarStack.Size == styleVars,
                    "Exceptions unwind native table and styles");
            auto *window = ImGui::GetCurrentWindow();
            window->SkipItems = true;
            {
                grid::Scope skipped("skip", 125, widths);
                Require(!skipped, "Skipped grid must not be ended");
            }
            window->SkipItems = false;
            bool rejected = false;
            const std::array<float, 1> invalid{std::numeric_limits<float>::quiet_NaN()};
            try
            {
                grid::Begin("bad", 100, invalid);
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            Require(rejected && !GImGui->CurrentTable && GImGui->StyleVarStack.Size == styleVars,
                    "Invalid geometry rejected atomically");
            std::array<float, 512> many;
            many.fill(1);
            {
                grid::Scope max("maximum", 511, std::span<const float>(many.data(), 511));
                Require(static_cast<bool>(max), "511 native columns supported");
                grid::NextRow(1);
                grid::Column(510);
            }
            rejected = false;
            try
            {
                grid::Begin("too-many", 512, many);
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            Require(rejected && !GImGui->CurrentTable, "512 columns rejected before native assertion");
            {
                grid::Scope variable("variable-boundaries", 125, widths);
                for (const auto offsets :
                     {std::array<float, 3>{1, 20, 40}, std::array<float, 3>{0, 20, 20},
                      std::array<float, 3>{0, 20, std::numeric_limits<float>::infinity()}})
                {
                    rejected = false;
                    try
                    {
                        grid::VisitRows(offsets, [](std::size_t) {});
                    }
                    catch (const std::invalid_argument &)
                    {
                        rejected = true;
                    }
                    Require(rejected, "Invalid measured offsets are rejected before row submission");
                }
                rejected = false;
                try
                {
                    const std::array<float, 2> offsets{0, 20};
                    grid::VisitRows(offsets, [](std::size_t) {
                        grid::NextRow(20);
                        grid::Column(0);
                        ImGui::Dummy({1, 40});
                    });
                }
                catch (const std::invalid_argument &)
                {
                    rejected = true;
                }
                Require(rejected, "Underestimated row geometry cannot silently corrupt following rows");
            }
            {
                grid::Scope outer("nested-variable", 125, widths);
                const std::array<float, 2> offsets{0, 10000};
                const auto capacity = GImGui->Tables.Buf.Capacity;
                grid::VisitRows(offsets, [&](std::size_t) {
                    grid::NextRow(10000);
                    grid::Column(0);
                    for (int i = 0; i < capacity + 32; ++i)
                    {
                        const auto id = "nested-reallocate-" + std::to_string(i);
                        grid::Scope nested(id.c_str(), 125, widths);
                        if (nested)
                        {
                            grid::NextRow(1);
                            grid::Column(0);
                            ImGui::Dummy({1, 1});
                        }
                    }
                });
                Require(GImGui->Tables.Buf.Capacity > capacity,
                        "Variable row traversal survives nested tables reallocating the native table pool");
            }
        };
        f.Frame();
        std::cout
            << "PASS: geometry, two-axis extent, clipping, overlap input, offscreen selection, disabled, "
               "dynamic/fractional/narrow widths, backgrounds, row bounds/painting, keyboard, "
               "invisible selection, skipped scopes, column limits, RAII\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
