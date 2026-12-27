#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <imgui_internal.h>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <violet_ui/Style.h>
#include <violet_ui/components/Table.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/Checkbox.h>
#include <violet_ui/widgets/Segmented.h>

namespace
{
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b, float tolerance = 1.1f)
{
    return std::isfinite(a) && std::isfinite(b) && std::abs(a - b) <= tolerance;
}
struct Row
{
    std::string key;
    bool selectable = true;
};
struct CellGeometry
{
    std::string key;
    std::size_t row = 0, column = 0;
    float width = 0, height = 0, nativeWidth = 0;
    ImVec2 cursor;
    ImRect bounds;
    ImGuiID controlId = 0, rowId = 0;
    bool selected = false;
};
struct HeaderGeometry
{
    std::size_t column = 0;
    float width = 0, nativeWidth = 0;
    ImVec2 cursor;
    ImRect bounds;
};
struct Fixture
{
    std::unique_ptr<meldra::Runtime> runtime;
    std::unique_ptr<Context> ui;
    float dpi = 96, width = 640, height = 360;
    bool ancestorDisabled = false, interactive = false, checked = false;
    int changes = 0, buttonClicks = 0, textCalls = 0;
    std::vector<std::string> activations;
    std::vector<Row> rows{{"alpha"}, {"beta"}, {"gamma"}};
    std::vector<TableColumn<Row>> columns;
    TableSelection selection;
    TableOptions options;
    TableSlots slots;
    TableResult result;
    ImGuiWindow *allocation = nullptr, *body = nullptr, *header = nullptr;
    ImGuiID focusRequest = 0, rowCheckboxId = 0, selectAllId = 0;
    ImVec2 available, occupied, selectAll, rowCheckbox, cellCheckbox, cellButton;
    ImVec2 alignedCellCursor;
    ImVec2 parentScroll;
    std::vector<CellGeometry> cells;
    std::vector<HeaderGeometry> headings;
    std::array<int, 3> slotCalls{}, measureCalls{};
    std::array<float, 3> slotWidths{}, measureWidths{};
    std::array<ImVec2, 3> slotPositions{}, slotChecks{};
    std::array<bool, 3> slotValues{};
    int emptyCalls = 0, loadingCalls = 0;
    int emptyMeasureCalls = 0, loadingMeasureCalls = 0;
    meldra::geometry::Size stateSize;
    ImVec2 stateCursor;
    ImRect stateClip;
    Fixture()
    {
        ImGui::CreateContext();
        runtime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {2400, 1800};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*runtime);
        auto theme = ui->GetTheme();
        theme.components.table.paddingX = 8.f;
        theme.components.table.paddingY = 4.f;
        theme.components.table.rowHeight = 44.f;
        theme.components.table.headerHeight = 44.f;
        theme.components.table.sectionGap = 6.f;
        ui->SetTheme(theme);
        Columns(2);
    }
    ~Fixture()
    {
        ui.reset();
        runtime.reset();
        ImGui::DestroyContext();
    }
    float Scale() const
    {
        return dpi / 96.f;
    }
    static ImVec2 Center(const ImRect &rect)
    {
        return {(rect.Min.x + rect.Max.x) / 2, (rect.Min.y + rect.Max.y) / 2};
    }
    static ImRect LastRect()
    {
        return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
    }
    void Columns(std::size_t count)
    {
        Require(count <= 4, "Fixture has four stable column IDs");
        constexpr const char *ids[]{"first", "second", "third", "fourth"};
        columns.clear();
        columns.resize(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            auto &column = columns[i];
            column.id = ids[i];
            column.title = "Repeated title";
            column.minWidth = 40.f;
            column.text = [&](const Row &) {
                ++textCalls;
                return std::string("Cell callback must override this fallback");
            };
            column.header = [&, i](float widthLU, float) {
                auto *table = GImGui->CurrentTable;
                Require(table != nullptr, "Custom headers execute in the native grid");
                if (columns[i].pin == TableColumnPin::None)
                    header = ImGui::GetCurrentWindow();
                const auto &native = table->Columns[table->CurrentColumn];
                headings.push_back({i,
                                    widthLU,
                                    native.WidthGiven / Scale(),
                                    ImGui::GetCursorScreenPos(),
                                    {{native.MinX, table->RowPosY1}, {native.MaxX, table->RowPosY2}}});
                if (i == 0 && options.selectionMode == TableSelectionMode::Multiple)
                {
                    selectAllId = CaptureNavigation();
                    const auto &choice = table->Columns[0];
                    // The selection checkbox precedes the first custom header. Prefer its real
                    // item rectangle; the column center also works if the grid submits an item.
                    const auto last = LastRect();
                    selectAll = Center({{choice.MinX, table->RowPosY1}, {choice.MaxX, table->RowPosY2}});
                    if (last.Min.x >= choice.MinX && last.Max.x <= choice.MaxX &&
                        last.Min.y >= table->RowPosY1 && last.Max.y <= table->RowPosY2)
                        selectAll = Center(last);
                }
                ImGui::Dummy({1, 1});
            };
            column.cell = [&, i](const Row &row, const TableCellContext &cell) {
                auto *table = GImGui->CurrentTable;
                Require(table != nullptr, "Custom cells execute in the native grid");
                Require(cell.rowIndex < rows.size() && &row == &rows[cell.rowIndex] && cell.rowKey == row.key,
                        "The typed adapter supplies the current row and its stable key");
                if (columns[i].pin == TableColumnPin::None)
                    body = ImGui::GetCurrentWindow();
                const auto &native = table->Columns[table->CurrentColumn];
                const ImRect bounds{{native.MinX, table->RowPosY1}, {native.MaxX, table->RowPosY2}};
                cells.push_back({std::string(cell.rowKey), cell.rowIndex, i, cell.width, cell.height,
                                 native.WidthGiven / Scale(), ImGui::GetCursorScreenPos(), bounds, 0, 0,
                                 cell.selected});
                if (i == 0 && options.selectOnRowClick && options.selectionMode == TableSelectionMode::Single)
                    cells.back().rowId = CaptureNavigation();
                if (i == 0 && cell.rowIndex == 0 && options.selectionMode == TableSelectionMode::Multiple)
                {
                    rowCheckboxId = CaptureNavigation();
                    const auto &choice = table->Columns[0];
                    rowCheckbox = Center({{choice.MinX, bounds.Min.y}, {choice.MaxX, bounds.Max.y}});
                }
                if (interactive && i == 0)
                {
                    Checkbox(*ui, "edit", "", checked);
                    cells.back().controlId = CaptureNavigation();
                    if (cell.rowIndex == 0)
                        cellCheckbox = Center(LastRect());
                }
                else if (interactive && i == 1)
                {
                    buttonClicks += Button(*ui, "action", "Run", 90);
                    if (cell.rowIndex == 0)
                        cellButton = Center(LastRect());
                }
                else
                {
                    if (i == 0 && cell.rowIndex == 0)
                        alignedCellCursor = ImGui::GetCursorScreenPos();
                    ImGui::Dummy({1, i == 0 ? 10.f : 1.f});
                }
            };
        }
    }
    void Slots()
    {
        std::array<TableSlot *, 3> regions{&slots.filters, &slots.toolbar, &slots.footer};
        for (std::size_t i = 0; i < regions.size(); ++i)
        {
            regions[i]->height = 36.f;
            regions[i]->measure = [&, i](float allocatedWidth) {
                ++measureCalls[i];
                measureWidths[i] = allocatedWidth;
                return 36.f;
            };
            regions[i]->content = [&, i](float allocatedWidth) {
                ++slotCalls[i];
                slotWidths[i] = allocatedWidth;
                slotPositions[i] = ImGui::GetCursorScreenPos();
                Checkbox(*ui, "slot-value", "", slotValues[i]);
                slotChecks[i] = Center(LastRect());
            };
        }
        slots.empty = [&](meldra::geometry::Size size) {
            ++emptyCalls;
            stateSize = size;
            stateCursor = ImGui::GetCursorScreenPos();
            stateClip = GImGui->CurrentWindow->ClipRect;
            ImGui::Dummy({1, 1});
        };
        slots.loading = [&](meldra::geometry::Size size) {
            ++loadingCalls;
            stateSize = size;
            stateCursor = ImGui::GetCursorScreenPos();
            stateClip = GImGui->CurrentWindow->ClipRect;
            ImGui::Dummy({1, 1});
        };
    }
    void Frame()
    {
        cells.clear();
        headings.clear();
        slotCalls = {};
        measureCalls = {};
        emptyCalls = loadingCalls = 0;
        textCalls = 0;
        body = header = nullptr;
        ImGui::NewFrame();
        {
            StyleScope style(*ui, {dpi});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({2300, 1700});
            ImGui::Begin("TableTests", nullptr,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse);
            ImGui::BeginChild("allocation", ui->Scale().Px(width, height), 0,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            allocation = ImGui::GetCurrentWindow();
            available = ImGui::GetContentRegionAvail();
            ImGui::BeginDisabled(ancestorDisabled);
            const TableData<Row> data{rows, [](const Row &row) -> std::string_view { return row.key; },
                                      [](const Row &row) { return row.selectable; }};
            result = Table<Row>(*ui, "subject", data, std::span<const TableColumn<Row>>(columns), selection,
                                slots, options);
            occupied = LastRect().GetSize();
            changes += result.selectionChanged;
            if (result.rowActivated)
                activations.push_back(*result.rowActivated);
            ImGui::EndDisabled();
            parentScroll = allocation->Scroll;
            ImGui::EndChild();
            ImGui::End();
        }
        ImGui::Render();
        Require(textCalls == 0, "Custom cells override text without evaluating its callback");
        for (int calls : slotCalls)
            Require(calls <= 1, "A region content slot is never replayed for measurement");
        for (const auto &cell : cells)
        {
            Require(std::isfinite(cell.width) && cell.width >= 0 && std::isfinite(cell.height) &&
                        cell.height >= 0,
                    "Every custom cell receives finite nonnegative LU bounds");
            Require(std::count_if(cells.begin(), cells.end(),
                                  [&](const CellGeometry &other) {
                                      return cell.key == other.key && cell.column == other.column;
                                  }) == 1,
                    "Each submitted cell runs once per frame");
        }
        for (const auto &heading : headings)
            Require(std::count_if(
                        headings.begin(), headings.end(),
                        [&](const HeaderGeometry &other) { return heading.column == other.column; }) == 1,
                    "Each visible custom header runs once per frame");
    }
    void Settle(int frames = 3)
    {
        for (int i = 0; i < frames; ++i)
            Frame();
    }
    void Click(ImVec2 point)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame();
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        Frame();
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        Frame();
        Settle();
    }
    ImGuiID CaptureNavigation()
    {
        const auto id = GImGui->LastItemData.ID;
        Require(id != 0, "Navigation capture observes an actual submitted native item");
        if (focusRequest == id)
        {
            // Focus the observed item in its real child and focus scope; activation still comes
            // exclusively from queued keyboard events, never an injected NavActivateId.
            ImGui::SetKeyboardFocusHere(-1);
            focusRequest = 0;
        }
        return id;
    }
    void Focus(ImGuiID id)
    {
        Require(id != 0, "Keyboard focus requires a captured native identity");
        focusRequest = id;
        Settle();
        Require(focusRequest == 0 && GImGui->NavId == id,
                "The native focus request reaches the captured item without activating it");
    }
    void Key(ImGuiKey key)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame();
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame();
        Settle();
    }
    const CellGeometry &Cell(std::string_view key, std::size_t column = 0) const
    {
        const auto found = std::find_if(cells.begin(), cells.end(), [&](const CellGeometry &cell) {
            return cell.key == key && cell.column == column;
        });
        if (found == cells.end())
            throw std::runtime_error("Missing visible cell: " + std::string(key));
        return *found;
    }
    const HeaderGeometry &Heading(std::size_t column) const
    {
        const auto found = std::find_if(headings.begin(), headings.end(),
                                        [&](const HeaderGeometry &cell) { return cell.column == column; });
        if (found == headings.end())
            throw std::runtime_error("Missing visible header");
        return *found;
    }
    ImVec2 RowPoint(std::string_view key) const
    {
        // Plain cells submit only a 1px dummy; the middle of the last column is empty row space.
        return Center(Cell(key, columns.size() - 1).bounds);
    }
    bool NavigationIsInRow(std::string_view key) const
    {
        if (!body || GImGui->NavWindow != body)
            return false;
        const auto &row = Cell(key).bounds;
        const auto relative = body->NavRectRel[GImGui->NavLayer].GetCenter();
        const ImVec2 navCenter{body->Pos.x + relative.x, body->Pos.y + relative.y};
        return row.Contains(navCenter);
    }
    void ManyRows()
    {
        rows.clear();
        for (int i = 0; i < 30; ++i)
            rows.push_back({"row-" + std::to_string(i)});
    }
    ImGuiWindow *Body() const
    {
        if (body)
            return body;
        // Empty/loading states have no cell callback. Accept native child suffix/hash variations.
        for (auto *window : GImGui->Windows)
        {
            bool descendant = false;
            for (auto *parent = window->ParentWindow; parent; parent = parent->ParentWindow)
                descendant |= parent == allocation;
            if (window->Active && descendant &&
                (std::strstr(window->Name, "/body") || std::strstr(window->Name, "/area_")))
                return window;
        }
        throw std::runtime_error("Missing Table body scroll child");
    }
    meldra::containers::ScrollbarGeometry PaintedBodyBar(ImGuiAxis axis) const
    {
        constexpr ImU32 trackColor = IM_COL32(213, 71, 157, 255);
        constexpr ImU32 thumbColor = IM_COL32(17, 211, 149, 255);
        meldra::containers::ScrollbarGeometry geometry;
        bool trackFound = false, thumbFound = false;
        auto *bodyWindow = Body();
        // Table returns metrics only. Read the real, distinctly colored overlay primitives;
        // native scrollbar rectangles describe a gutter, not ScrollArea's overlay tracks.
        for (auto *window : GImGui->Windows)
        {
            if (!window->Active || window->ParentWindow != bodyWindow)
                continue;
            const auto &vertices = window->DrawList->VtxBuffer;
            for (int first = 0; first < vertices.Size;)
            {
                const auto color = vertices[first].col & ~IM_COL32_A_MASK;
                const bool track = color == (trackColor & ~IM_COL32_A_MASK);
                const bool thumb = color == (thumbColor & ~IM_COL32_A_MASK);
                if (!track && !thumb)
                {
                    ++first;
                    continue;
                }
                ImRect bounds;
                do
                    bounds.Add(vertices[first++].pos);
                while (first < vertices.Size && (vertices[first].col & ~IM_COL32_A_MASK) == color);
                if ((bounds.GetWidth() > bounds.GetHeight()) != (axis == ImGuiAxis_X))
                    continue;
                auto &rect = track ? geometry.track : geometry.thumb;
                rect = {bounds.Min.x, bounds.Min.y, bounds.GetWidth(), bounds.GetHeight()};
                if (track)
                    trackFound = true;
                else
                    thumbFound = true;
            }
        }
        geometry.visible = trackFound && thumbFound;
        const auto id = ImGui::GetWindowScrollbarID(bodyWindow, axis);
        geometry.held = GImGui->ActiveId == id;
        geometry.hovered = GImGui->HoveredId == id;
        return geometry;
    }
    float HeaderMarkHeight() const
    {
        Require(header != nullptr, "Select-all mark belongs to a submitted header");
        const auto color = IM_COL32(31, 173, 97, 255);
        float top = std::numeric_limits<float>::max(), bottom = -top;
        for (const auto &vertex : header->DrawList->VtxBuffer)
            if ((vertex.col & ~IM_COL32_A_MASK) == (color & ~IM_COL32_A_MASK) &&
                (vertex.col & IM_COL32_A_MASK) != 0)
            {
                top = std::min(top, vertex.pos.y);
                bottom = std::max(bottom, vertex.pos.y);
            }
        return top <= bottom ? (bottom - top) / Scale() : 0;
    }
};

void WeightedColumnsAndBounds()
{
    Fixture f;
    f.Columns(3);
    f.columns[1].weight = 2.f;
    f.Settle();
    std::array<float, 3> initial{};
    for (std::size_t i = 0; i < initial.size(); ++i)
        initial[i] = f.Cell("alpha", i).nativeWidth;
    f.width += 240;
    f.Settle();
    const float firstGrowth = f.Cell("alpha", 0).nativeWidth - initial[0];
    Require(firstGrowth > 40 && Near(f.Cell("alpha", 1).nativeWidth - initial[1], 2 * firstGrowth, 2) &&
                Near(f.Cell("alpha", 2).nativeWidth - initial[2], firstGrowth),
            "Automatic columns distribute actual parent growth in 1:2:1 weighted proportions");
    for (std::size_t i = 0; i < f.columns.size(); ++i)
    {
        const auto &cell = f.Cell("alpha", i);
        const auto &header = f.Heading(i);
        Require(Near(cell.nativeWidth, cell.width + 16) && Near(header.width, cell.width) &&
                    Near(header.nativeWidth, cell.nativeWidth) &&
                    Near(header.bounds.Min.x, cell.bounds.Min.x),
                "Native header/body columns agree with custom content allocations excluding padding");
    }
    f.columns[0].width = 120.f;
    f.columns[0].minWidth = 80.f;
    f.columns[0].maxWidth = 140.f;
    f.columns[1].minWidth = 200.f;
    f.columns[1].maxWidth = 220.f;
    f.columns[2].minWidth = 80.f;
    f.width = 640.f;
    f.Settle();
    const float remaining = f.Cell("alpha", 2).nativeWidth;
    Require(Near(f.Cell("alpha").nativeWidth, 120) && Near(f.Cell("alpha", 1).nativeWidth, 220),
            "A fixed column keeps its width and the constrained automatic column reaches its maximum");
    f.width += 100;
    f.Settle();
    Require(Near(f.Cell("alpha").nativeWidth, 120) && Near(f.Cell("alpha", 1).nativeWidth, 220) &&
                Near(f.Cell("alpha", 2).nativeWidth - remaining, 100),
            "Surplus from a capped automatic column is redistributed to an uncapped column");
    f.width = 300.f;
    f.Settle();
    Require(Near(f.Cell("alpha").nativeWidth, 120) && Near(f.Cell("alpha", 1).nativeWidth, 200) &&
                f.result.scroll.maximum.x > 100 && f.Body()->ScrollMax.x > 100 * f.Scale(),
            "Tight bounds preserve fixed/minimum widths and create real horizontal overflow");
    ImGui::SetScrollX(f.Body(), f.Body()->ScrollMax.x);
    f.Settle();
    Require(Near(f.Cell("alpha", 2).nativeWidth, 80), "The trailing offscreen column retains its minimum");
    f.width = 640.f;
    for (auto &column : f.columns)
    {
        column.width.reset();
        column.minWidth = 40.f;
        column.maxWidth = 80.f;
    }
    f.Settle();
    for (std::size_t i = 0; i < f.columns.size(); ++i)
        Require(Near(f.Cell("alpha", i).nativeWidth, 80),
                "Native table layout must not stretch columns beyond explicit maximum widths");
    Require(Near(f.result.scroll.offset.x, 0) && Near(f.result.scroll.maximum.x, 0),
            "Removing overflow clamps the previously scrolled body back to its origin");
}

void PinnedColumnsStayInPlace()
{
    Fixture f;
    f.Columns(3);
    f.width = 320.f;
    f.columns[0].width = 80.f;
    f.columns[0].minWidth = 80.f;
    f.columns[0].pin = TableColumnPin::Left;
    f.columns[1].width.reset();
    f.columns[1].minWidth = 180.f;
    f.columns[2].width = 100.f;
    f.columns[2].minWidth = 100.f;
    f.columns[2].pin = TableColumnPin::Right;
    f.Settle();
    const float leftCellX = f.Cell("alpha", 0).bounds.Min.x;
    const float rightCellX = f.Cell("alpha", 2).bounds.Min.x;
    const float centerCellX = f.Cell("alpha", 1).bounds.Min.x;
    const float leftHeaderX = f.Heading(0).bounds.Min.x;
    const float rightHeaderX = f.Heading(2).bounds.Min.x;
    Require(f.result.scroll.maximum.x > 0,
            "Pinned columns retain horizontal overflow from the center columns");
    ImGui::SetScrollX(f.Body(), f.Body()->ScrollMax.x);
    f.Settle();
    Require(Near(f.Cell("alpha", 0).bounds.Min.x, leftCellX) &&
                Near(f.Cell("alpha", 2).bounds.Min.x, rightCellX) &&
                Near(f.Heading(0).bounds.Min.x, leftHeaderX) && Near(f.Heading(2).bounds.Min.x, rightHeaderX),
            "Left and right pinned cells and headings stay stationary during horizontal scrolling");
    Require(f.Cell("alpha", 1).bounds.Min.x < centerCellX,
            "Unpinned center columns follow the horizontal scroll offset");
    f.width = 190.f;
    ImGui::SetScrollX(f.Body(), 0);
    f.Settle();
    Require(f.Cell("alpha", 0).bounds.Max.x <= f.Cell("alpha", 1).bounds.Min.x + 1 &&
                f.Heading(0).bounds.Max.x <= f.Heading(1).bounds.Min.x + 1,
            "On a narrow screen, the first two columns start in document order");
    ImGui::SetScrollX(f.Body(), 40.f);
    f.Settle();
    Require(Near(f.Cell("alpha", 0).bounds.Max.x, f.Cell("alpha", 1).bounds.Min.x) &&
                Near(f.Heading(0).bounds.Max.x, f.Heading(1).bounds.Min.x),
            "Pins release together when there is no room for a scrollable center");
    ImGui::SetScrollX(f.Body(), f.Body()->ScrollMax.x);
    f.Settle();
    Require(f.Cell("alpha", 1).bounds.Max.x <= f.Cell("alpha", 2).bounds.Min.x + 1 &&
                f.Heading(1).bounds.Max.x <= f.Heading(2).bounds.Min.x + 1,
            "The last two columns stay reachable without overlap when pins cannot fit");
    f.width = 320.f;
    f.Settle();
    Require(Near(f.Cell("alpha", 0).bounds.Min.x, leftCellX) &&
                Near(f.Cell("alpha", 2).bounds.Min.x, rightCellX),
            "Restoring width restores both pins without caller state changes");
}

void PinnedBodyViewport()
{
    Fixture f;
    f.ManyRows();
    f.Columns(3);
    f.width = 360;
    f.height = 240;
    f.columns[0].width = 80.f;
    f.columns[0].pin = TableColumnPin::Left;
    f.columns[1].minWidth = 220;
    f.columns[2].width = 100.f;
    f.columns[2].pin = TableColumnPin::Right;
    std::array<ImRect, 2> clips{}, last{};
    for (auto i : {0u, 2u})
    {
        auto original = f.columns[i].cell;
        f.columns[i].cell = [&, i, original](const Row &row, const TableCellContext &cell) {
            original(row, cell);
            if (cell.rowIndex == f.rows.size() - 1)
            {
                clips[i / 2] = ImGui::GetCurrentWindow()->InnerClipRect;
                last[i / 2] = f.cells.back().bounds;
            }
        };
    }
    for (float dpi : {96.f, 120.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        f.Settle();
        auto *body = f.Body();
        ImGui::SetScrollY(body, 0);
        f.Settle();
        const auto point = Fixture::Center(f.Cell("row-1", 2).bounds);
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        f.Frame();
        ImGui::GetIO().AddMouseWheelEvent(0, -1);
        f.Settle();
        const bool scrolled = body->Scroll.y > 0;
        ImGui::SetScrollY(body, body->ScrollMax.y);
        clips = {};
        f.Settle();
        for (auto i : {0u, 1u})
        {
            Require(Near(clips[i].Min.y, body->InnerClipRect.Min.y) &&
                        Near(clips[i].Max.y, body->InnerClipRect.Max.y) &&
                        Near(clips[i].GetWidth(), (i ? 100.f : 80.f) * f.Scale()),
                    "Each pinned viewport stays on the body and covers only its own columns");
            Require(clips[i].Contains(Fixture::Center(last[i])) &&
                        Near(last[i].Max.y, f.Cell("row-29", 1).bounds.Max.y),
                    "The final pinned cells are inside their own clips and aligned with the center");
        }
        Require(scrolled, "Wheel over pinned cells scrolls the body");
        f.rows.resize(1);
        f.Settle();
        Require(Near(f.result.scroll.maximum.y, 0) && Near(f.result.scroll.offset.y, 0),
                "Pinned layers do not preserve phantom overflow after filtering to one row");
        f.ManyRows();
    }
}

void FitParentAndDpi()
{
    Fixture f;
    f.ManyRows();
    f.columns[0].width = 120.f;
    f.options.selectionMode = TableSelectionMode::Single;
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (const auto size : {ImVec2{460, 300}, ImVec2{760, 460}, ImVec2{460, 300}})
        {
            f.width = size.x;
            f.height = size.y;
            f.Settle();
            Require(Near(f.occupied.x, f.available.x) && Near(f.occupied.y, f.available.y),
                    "Zero width/height fills this frame's parent allocation through resize and DPI changes");
            Require(Near(f.Cell("row-0").nativeWidth, 120) && Near(f.Cell("row-0").width, 104) &&
                        Near(f.Cell("row-0").height, 36),
                    "Fixed widths and custom content LU bounds do not accumulate DPI scaling");
            Require(Near(f.Cell("row-0").bounds.GetHeight(), 44 * f.Scale()) &&
                        Near(f.Heading(0).bounds.GetHeight(), 44 * f.Scale()),
                    "Header and row heights scale once at 96/144/192 DPI");
            Require(Near(f.result.scroll.viewport.width * f.Scale(), f.Body()->Size.x) &&
                        Near(f.result.scroll.viewport.height * f.Scale(), f.Body()->Size.y) &&
                        f.result.scroll.maximum.y > 0,
                    "Returned scroll viewport uses LU and matches the native body after resizing");
            Require(Near(f.parentScroll.x, 0) && Near(f.parentScroll.y, 0),
                    "Fitting the parent never transfers Table overflow to the parent");
        }
        f.selection.Clear();
        const int events = f.changes;
        f.Click(f.RowPoint("row-0"));
        Require(f.selection.Contains("row-0") && f.changes == events + 1,
                "Row selection hit testing follows the current DPI after repeated resizing");
    }
    f.options.width = 500.f;
    f.options.height = 300.f;
    f.options.maxWidth = 420.f;
    f.options.maxHeight = 240.f;
    f.Settle();
    Require(Near(f.occupied.x, 420 * f.Scale()) && Near(f.occupied.y, 240 * f.Scale()),
            "Table maximum extents constrain the real border box");
    f.options.width = 120.f;
    f.options.height = 100.f;
    f.options.minWidth = 280.f;
    f.options.minHeight = 180.f;
    f.Settle();
    Require(Near(f.occupied.x, 280 * f.Scale()) && Near(f.occupied.y, 180 * f.Scale()),
            "Table minimum extents constrain the real border box");
}

void StationaryRegionsAndScrolling()
{
    Fixture f;
    f.Slots();
    f.ManyRows();
    f.Columns(3);
    for (auto &column : f.columns)
        column.width = 260.f;
    f.width = 460.f;
    f.height = 400.f;
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle();
        auto *body = f.Body();
        ImGui::SetScrollX(body, 0);
        ImGui::SetScrollY(body, 0);
        f.Settle();
        Require(f.result.scroll.maximum.x > 0 && f.result.scroll.maximum.y > 0 && body->ScrollMax.x > 0 &&
                    body->ScrollMax.y > 0,
                "The body genuinely overflows on both axes");
        const auto headerPosition = f.header->Pos;
        const auto regions = f.slotPositions;
        const auto firstCell = f.Cell("row-0", 1).cursor;
        const auto firstHeader = f.Heading(1).cursor;
        ImGui::SetScrollX(body, 90 * f.Scale());
        ImGui::SetScrollY(body, 100 * f.Scale());
        f.Settle();
        Require(Near(f.result.scroll.offset.x, 90) && Near(f.result.scroll.offset.y, 100) &&
                    Near(body->Scroll.x, f.result.scroll.offset.x * f.Scale()) &&
                    Near(body->Scroll.y, f.result.scroll.offset.y * f.Scale()),
                "Returned logical offsets report the body's actual native x/y scroll");
        Require(Near(f.header->Pos.x, headerPosition.x) && Near(f.header->Pos.y, headerPosition.y) &&
                    Near(f.header->Scroll.y, 0) && Near(f.Heading(1).cursor.y, firstHeader.y),
                "Body scrolling leaves the header viewport and its vertical content stationary");
        Require(Near(firstHeader.x - f.Heading(1).cursor.x, 90 * f.Scale()) &&
                    Near(f.Heading(1).bounds.Min.x, f.Cell("row-0", 1).bounds.Min.x) &&
                    Near(firstCell.y - f.Cell("row-0", 1).cursor.y, 100 * f.Scale()),
                "Header columns follow horizontal body scroll while rows move vertically underneath");
        for (std::size_t i = 0; i < regions.size(); ++i)
            Require(Near(regions[i].x, f.slotPositions[i].x) && Near(regions[i].y, f.slotPositions[i].y),
                    "Filters, toolbar and footer stay stationary on both axes");
        Require(Near(f.parentScroll.x, 0) && Near(f.parentScroll.y, 0),
                "Only the body scrolls, not its allocation");
        const auto before = body->Scroll.y;
        const auto point = Fixture::Center(body->InnerRect);
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        f.Frame();
        ImGui::GetIO().AddMouseWheelEvent(0, -1);
        f.Settle();
        Require(body->Scroll.y > before, "A real wheel event scrolls the body rather than the header/footer");
    }
    f.columns.resize(1);
    f.columns[0].width = 120.f;
    f.rows.resize(1);
    f.Settle();
    Require(Near(f.result.scroll.offset.x, 0) && Near(f.result.scroll.offset.y, 0) &&
                Near(f.result.scroll.maximum.x, 0) && Near(f.result.scroll.maximum.y, 0),
            "Shrinking both content dimensions clamps stale body offsets and removes overflow");
}

void ScrollbarDragDoesNotSelectRows()
{
    for (auto mode : {TableSelectionMode::Single, TableSelectionMode::Multiple})
        for (float dpi : {96.f, 144.f, 192.f})
            for (auto axis : {ImGuiAxis_X, ImGuiAxis_Y})
            {
                Fixture f;
                f.dpi = dpi;
                f.width = 460.f;
                f.height = 300.f;
                f.ManyRows();
                f.Columns(3);
                for (auto &column : f.columns)
                    column.width = 260.f;
                f.options.selectionMode = mode;
                f.selection.keys = {"row-0"};
                if (mode == TableSelectionMode::Multiple)
                    f.selection.SetSelected("off-page", true);
                auto theme = f.ui->GetTheme();
                theme.colors.scrollbarTrack = meldra::Rgba8(213, 71, 157);
                theme.colors.scrollbarThumb = meldra::Rgba8(17, 211, 149);
                theme.colors.scrollbarHovered = theme.colors.scrollbarThumb;
                theme.colors.scrollbarActive = theme.colors.scrollbarThumb;
                f.ui->SetTheme(theme);
                f.Settle();
                auto *body = f.Body();
                Require(body->ScrollMax.x > 0 && body->ScrollMax.y > 0 && f.result.scroll.maximum.x > 0 &&
                            f.result.scroll.maximum.y > 0,
                        "The drag fixture has real native and returned overflow on both axes");
                const auto keys = f.selection.keys;
                const int changes = f.changes;
                const auto activations = f.activations;
                const auto unchanged = [&] {
                    Require(f.selection.keys == keys && f.changes == changes &&
                                f.activations == activations && !f.result.selectionChanged &&
                                !f.result.rowActivated,
                            "Scrollbar hover, press, drag and release never select or activate a Table row");
                };
                // Hover the body to reveal the product's actual default hover-only bars.
                const auto center = Fixture::Center(body->InnerRect);
                ImGui::GetIO().AddMousePosEvent(center.x, center.y);
                f.Frame();
                unchanged();
                const auto bar = f.PaintedBodyBar(axis);
                Require(bar.visible && bar.track.width > 0 && bar.track.height > 0 && bar.thumb.width > 0 &&
                            bar.thumb.height > 0,
                        "The selected axis exposes an actual painted body track and thumb");
                const ImVec2 start{bar.thumb.x + bar.thumb.width / 2, bar.thumb.y + bar.thumb.height / 2};
                ImGui::GetIO().AddMousePosEvent(start.x, start.y);
                f.Frame();
                unchanged();
                const auto scrollbarId = ImGui::GetWindowScrollbarID(body, axis);
                ImGui::GetIO().AddMouseButtonEvent(0, true);
                f.Frame();
                unchanged();
                Require(f.PaintedBodyBar(axis).held && GImGui->ActiveId == scrollbarId &&
                            GImGui->ActiveIdWindow == body,
                        "Pressing the real overlay thumb gives capture to the native body scrollbar");
                const auto before = body->Scroll;
                const auto maximum = body->ScrollMax;
                const float travel = axis == ImGuiAxis_X ? bar.track.width - bar.thumb.width
                                                         : bar.track.height - bar.thumb.height;
                Require(travel > 40 * f.Scale(), "The thumb has meaningful drag travel");
                auto end = start;
                end[axis] += travel * .6f;
                // Move off the thin track onto row content while holding the thumb. This is
                // where an overlapping full-row Selectable must not take ownership on release.
                end[axis == ImGuiAxis_X ? ImGuiAxis_Y : ImGuiAxis_X] -= 36 * f.Scale();
                ImGui::GetIO().AddMousePosEvent(end.x, end.y);
                for (int frame = 0; frame < 3; ++frame)
                {
                    f.Frame();
                    unchanged();
                    Require(GImGui->ActiveId == scrollbarId && f.PaintedBodyBar(axis).held,
                            "Dragging over row content retains native scrollbar capture");
                }
                const auto other = axis == ImGuiAxis_X ? ImGuiAxis_Y : ImGuiAxis_X;
                Require(body->Scroll[axis] > before[axis] + 20 * f.Scale() &&
                            Near(body->Scroll[other], before[other]) && Near(body->ScrollMax.x, maximum.x) &&
                            Near(body->ScrollMax.y, maximum.y),
                        "A real thumb drag changes only its axis without changing the content limits");
                Require(Near(body->Scroll.x, f.result.scroll.offset.x * f.Scale()) &&
                            Near(body->Scroll.y, f.result.scroll.offset.y * f.Scale()) &&
                            Near(body->ScrollMax.x, f.result.scroll.maximum.x * f.Scale()) &&
                            Near(body->ScrollMax.y, f.result.scroll.maximum.y * f.Scale()),
                        "Returned scroll metrics follow the native child throughout an actual thumb drag");
                const auto thumb = f.PaintedBodyBar(axis).thumb;
                Require(axis == ImGuiAxis_X ? thumb.x > bar.thumb.x + 10 * f.Scale()
                                            : thumb.y > bar.thumb.y + 10 * f.Scale(),
                        "The painted thumb actually advances along the selected track");
                ImGui::GetIO().AddMouseButtonEvent(0, false);
                for (int frame = 0; frame < 3; ++frame)
                {
                    f.Frame();
                    unchanged();
                }
                Require(GImGui->ActiveId == 0 && !f.PaintedBodyBar(axis).held && Near(f.parentScroll.x, 0) &&
                            Near(f.parentScroll.y, 0),
                        "Release clears native thumb capture without scrolling or activating the parent");
                const auto underPointer =
                    std::find_if(f.cells.begin(), f.cells.end(),
                                 [&](const CellGeometry &cell) { return cell.bounds.Contains(end); });
                Require(body->InnerRect.Contains(end) && underPointer != f.cells.end(),
                        "The drag releases over a real enabled row, not an inert margin");
                const auto releasedOver = underPointer->key;
                f.Click(end);
                Require(f.changes == changes + 1 && f.activations.size() == activations.size() + 1 &&
                            f.activations.back() == releasedOver,
                        "A fresh click at the release point selects/activates the row after capture ends");
            }
}

void SingleSelectionAndInteractiveCells()
{
    Fixture f;
    f.options.selectionMode = TableSelectionMode::Single;
    f.Settle();
    f.Click(f.RowPoint("beta"));
    Require(f.selection.keys == std::vector<std::string>{"beta"} && f.changes == 1 &&
                f.activations == std::vector<std::string>{"beta"},
            "A row click selects and activates exactly once");
    f.Click(f.RowPoint("beta"));
    Require(f.selection.keys.empty() && f.changes == 2 && f.activations.size() == 2,
            "Single selection allows deselecting its current row");
    f.options.allowDeselect = false;
    f.Click(f.RowPoint("alpha"));
    f.Click(f.RowPoint("alpha"));
    Require(f.selection.keys == std::vector<std::string>{"alpha"} && f.changes == 3 &&
                f.activations.size() == 4,
            "Disallowing deselection preserves the value and suppresses a false change event");
    f.rows[1].selectable = false;
    f.Click(f.RowPoint("beta"));
    Require(f.changes == 3 && f.activations.size() == 4 && f.selection.Contains("alpha"),
            "An unselectable row cannot activate or change selection");
    f.options.selectOnRowClick = false;
    f.Click(f.RowPoint("gamma"));
    Require(f.changes == 3 && f.activations.size() == 4, "Row click selection can be disabled independently");
    f.options.selectOnRowClick = true;
    f.options.selectionMode = TableSelectionMode::None;
    f.Click(f.RowPoint("gamma"));
    Require(f.changes == 3 && f.selection.Contains("alpha") && f.activations.back() == "gamma" &&
                !f.Cell("alpha").selected,
            "Selection None preserves caller keys and allows activation without a selected presentation");
    f.options.selectionMode = TableSelectionMode::Single;
    f.options.allowDeselect = true;
    f.interactive = true;
    f.Settle();
    for (float dpi : {96.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        f.Settle();
        const auto keys = f.selection.keys;
        const auto activations = f.activations.size();
        const int changes = f.changes, clicks = f.buttonClicks;
        const bool checked = f.checked;
        f.Click(f.cellCheckbox);
        Require(f.checked != checked && f.selection.keys == keys && f.changes == changes &&
                    f.activations.size() == activations,
                "A custom checkbox consumes its click without selecting or activating the row");
        f.Click(f.cellButton);
        Require(f.buttonClicks == clicks + 1 && f.selection.keys == keys && f.changes == changes &&
                    f.activations.size() == activations,
                "A custom button activates once without selecting or activating the row");
    }
}

void KeyboardSelectionAndCells()
{
    for (float dpi : {96.f, 144.f, 192.f})
    {
        Fixture f;
        f.dpi = dpi;
        f.options.selectionMode = TableSelectionMode::Single;
        f.rows[1].selectable = false;
        f.Settle();
        f.Key(ImGuiKey_Tab);
        f.Focus(f.Cell("alpha").rowId);
        Require(f.changes == 0 && f.activations.empty() && f.selection.keys.empty(),
                "Native keyboard focus alone neither selects nor activates a row");
        f.Key(ImGuiKey_DownArrow);
        Require(f.NavigationIsInRow("gamma") && GImGui->NavCursorVisible && f.changes == 0 &&
                    f.activations.empty(),
                "Down-arrow moves real row focus past an unselectable row without changing selection");
        f.Key(ImGuiKey_Enter);
        Require(f.selection.keys == std::vector<std::string>{"gamma"} && f.changes == 1 &&
                    f.activations == std::vector<std::string>{"gamma"},
                "Enter activates the keyboard-focused row and selects its stable key exactly once");
        f.Key(ImGuiKey_Space);
        Require(f.selection.keys.empty() && f.changes == 2 && f.activations.size() == 2 &&
                    f.activations.back() == "gamma",
                "Space activates the focused row once and honors single-row deselection");
        f.options.allowDeselect = false;
        f.Key(ImGuiKey_Enter);
        f.Key(ImGuiKey_Enter);
        Require(f.selection.keys == std::vector<std::string>{"gamma"} && f.changes == 3 &&
                    f.activations.size() == 4,
                "Repeated keyboard activation honors allowDeselect=false without false change events");
        std::reverse(f.rows.begin(), f.rows.end());
        f.Settle();
        Require(f.NavigationIsInRow("gamma") && f.Cell("gamma").selected && f.changes == 3,
                "Native row focus and selected presentation follow stable keys through reordering");
        f.options.disabled = true;
        f.Key(ImGuiKey_Space);
        Require(f.selection.keys == std::vector<std::string>{"gamma"} && f.changes == 3 &&
                    f.activations.size() == 4,
                "Disabling a previously focused row blocks subsequent keyboard activation");

        f.options.disabled = false;
        f.options.selectionMode = TableSelectionMode::Multiple;
        f.rows = {{"alpha"}, {"beta", false}, {"gamma"}};
        f.interactive = true;
        f.selection.keys = {"off-page"};
        f.changes = 0;
        f.activations.clear();
        f.Settle();
        f.Key(ImGuiKey_Tab);
        f.Focus(f.Cell("alpha").controlId);
        f.Key(ImGuiKey_Space);
        Require(f.checked && f.selection.keys == std::vector<std::string>{"off-page"} && f.changes == 0 &&
                    f.activations.empty(),
                "Space toggles the focused custom checkbox without selecting or activating its row");
        f.Key(ImGuiKey_Enter);
        Require(!f.checked && f.changes == 0 && f.activations.empty(),
                "Enter also activates a custom checkbox without leaking activation to the row");
        f.Focus(f.rowCheckboxId);
        f.Key(ImGuiKey_Space);
        Require(f.selection.keys.size() == 2 && f.selection.Contains("alpha") &&
                    f.selection.Contains("off-page") && f.changes == 1 && f.activations.empty(),
                "Space on the row-selection checkbox toggles one key and never reports row activation");
        f.Focus(f.selectAllId);
        f.Key(ImGuiKey_Space);
        Require(f.selection.keys.size() == 3 && f.selection.Contains("alpha") &&
                    f.selection.Contains("gamma") && f.selection.Contains("off-page") &&
                    !f.selection.Contains("beta") && f.changes == 2 && f.activations.empty(),
                "Keyboard select-all resolves a mixed page using only eligible current-page keys");
        f.Key(ImGuiKey_Enter);
        Require(f.selection.keys == std::vector<std::string>{"off-page"} && f.changes == 3 &&
                    f.activations.empty(),
                "Enter clears an all-selected page while retaining off-page keys");
        f.Focus(f.Cell("alpha").controlId);
        f.ancestorDisabled = true;
        f.Key(ImGuiKey_Space);
        Require(!f.checked && f.selection.keys == std::vector<std::string>{"off-page"} && f.changes == 3 &&
                    f.activations.empty(),
                "Ancestor disabled blocks a previously focused custom checkbox's keyboard activation");
    }
}

void SelectionMutationInCells()
{
    Fixture f;
    f.options.selectionMode = TableSelectionMode::Multiple;
    f.selection.keys = {"alpha", "beta", "gamma"};
    for (std::size_t i = 0; i < f.columns.size(); ++i)
    {
        const auto original = f.columns[i].cell;
        f.columns[i].cell = [&, i, original](const Row &row, const TableCellContext &cell) {
            original(row, cell);
            if (cell.rowIndex == 0 && i == 0)
            {
                f.selection.keys[0] = "mutated";
                f.selection.keys[1] = "alpha";
            }
            else if (cell.rowIndex == 0 && i == 1)
                f.selection.Clear();
            else if (cell.rowIndex == 1 && i == 0)
                f.selection.keys.push_back("beta");
            else if (cell.rowIndex == 1 && i == 1)
                f.selection.SelectOnly("gamma");
        };
    }
    f.Frame();
    Require(f.cells.size() == 6 && f.cells[0].selected && f.cells[1].selected && f.cells[2].selected &&
                f.cells[3].selected && f.cells[4].selected && f.cells[5].selected &&
                f.result.selectionChanged,
            "Callback mutations preserve caller state without splitting the invocation selection snapshot");
    Require(f.selection.keys == std::vector<std::string>{"gamma"}, "Callback writes are retained");
    f.Columns(2);
    f.Frame();
    Require(!f.cells[0].selected && !f.cells[2].selected && f.cells[4].selected,
            "The next invocation presents the caller's latest selection");
}
void TextRowClipping()
{
    for (float dpi : {96.f, 120.f, 144.f, 192.f})
    {
        Fixture f;
        f.dpi = dpi;
        f.options.rowHeight = 44.5f;
        f.rows.clear();
        for (int i = 0; i < 1000; ++i)
            f.rows.push_back({"row-" + std::to_string(i)});
        f.Columns(3);
        f.columns[0].width = 150.f;
        f.columns[1].width = 300.f;
        f.columns[2].width = 150.f;
        f.columns[0].pin = TableColumnPin::Left;
        f.columns[2].pin = TableColumnPin::Right;
        std::vector<std::size_t> visited;
        ImGuiID firstRow = 0;
        for (std::size_t i = 0; i < f.columns.size(); ++i)
        {
            auto &column = f.columns[i];
            column.cell = {};
            column.text = [&, i](const Row &row) {
                visited.push_back(static_cast<std::size_t>(&row - f.rows.data()));
                auto *window = ImGui::GetCurrentWindow();
                if (window->ParentWindow && !f.body)
                    f.body = window;
                if (i == 1 && &row == f.rows.data())
                    firstRow = f.CaptureNavigation();
                return row.key;
            };
        }
        f.Settle();
        visited.clear();
        f.Frame();
        Require(!visited.empty() && visited.size() < 150 && visited.front() == 0,
                "Built-in text submits only a viewport of rows, including pinned columns");
        const auto extent = f.result.scroll.content.height;
        Require(extent >= 44500 && f.body, "Clipped rows retain the complete scroll extent");
        if (dpi == 96)
        {
            f.Focus(firstRow);
            for (int i = 0; i < 12; ++i)
                f.Key(ImGuiKey_DownArrow);
            Require(f.result.scroll.offset.y > 0 && GImGui->NavWindow == f.body,
                    "Native keyboard navigation reaches clipped text rows and scrolls the body");
        }
        ImGui::SetScrollY(f.body, 44500.f * f.Scale());
        f.Frame();
        visited.clear();
        f.Frame();
        Require(!visited.empty() && visited.size() < 150 &&
                    std::find(visited.begin(), visited.end(), 999) != visited.end() &&
                    Near(f.result.scroll.content.height, extent),
                "Scrolling reaches the final text row with stable extent at every DPI");
    }
}
void MeasuredRowClipping()
{
    for (float dpi : {96.f, 120.f, 144.f, 192.f})
    {
        Fixture f;
        f.dpi = dpi;
        f.options.selectionMode = TableSelectionMode::Single;
        f.Columns(3);
        f.rows.clear();
        for (int i = 0; i < 1000; ++i)
            f.rows.push_back({"row-" + std::to_string(i)});
        f.columns[0].pin = TableColumnPin::Left;
        f.columns[2].pin = TableColumnPin::Right;
        std::array<int, 3> measures{};
        const auto natural = [&](std::size_t row, std::size_t column, float width) {
            return 36.f + float(row % 7) * 7.5f + float(column) * 4.f + (width < 100 ? 20.f : 0.f);
        };
        ImGuiID first = 0;
        for (std::size_t i = 0; i < f.columns.size(); ++i)
        {
            auto &column = f.columns[i];
            column.width = i == 1 ? 240.f : 120.f;
            column.cellMeasure = [&, i](const Row &entry, float width) {
                ++measures[i];
                return natural(static_cast<std::size_t>(&entry - f.rows.data()), i, width);
            };
            column.cell = [&, i](const Row &entry, const TableCellContext &cell) {
                auto *table = GImGui->CurrentTable;
                const auto &native = table->Columns[table->CurrentColumn];
                if (i == 1)
                {
                    f.body = ImGui::GetCurrentWindow();
                    if (cell.rowIndex == 0)
                        first = f.CaptureNavigation();
                }
                const ImRect bounds{{native.MinX, table->RowPosY1}, {native.MaxX, table->RowPosY2}};
                f.cells.push_back({entry.key, cell.rowIndex, i, cell.width, cell.height,
                                   native.WidthGiven / f.Scale(), ImGui::GetCursorScreenPos(), bounds, 0, 0,
                                   cell.selected});
                ImGui::Dummy(f.ui->Scale().Px(1, natural(cell.rowIndex, i, cell.width)));
            };
        }
        f.Settle();
        measures = {};
        f.Frame();
        Require(f.cells.size() > 0 && f.cells.size() < 150 &&
                    measures == std::array<int, 3>{1000, 1000, 1000},
                "Variable rows measure each cell once and submit only visible cells across all pins");
        const float extent = f.result.scroll.content.height;
        Require(extent > 70000, "Variable rows retain their measured full extent");
        const auto aligned = [&] {
            for (const auto &cell : f.cells)
            {
                const auto &center = f.Cell(cell.key, 1);
                Require(Near(cell.bounds.Min.y, center.bounds.Min.y) &&
                            Near(cell.bounds.Max.y, center.bounds.Max.y),
                        "Variable row boundaries agree between body and both pinned viewports");
            }
        };
        aligned();
        if (dpi == 96)
        {
            f.Focus(first);
            for (int i = 0; i < 12; ++i)
                f.Key(ImGuiKey_DownArrow);
            Require(f.result.scroll.offset.y > 0 && GImGui->NavWindow == f.body,
                    "Keyboard navigation crosses the measured variable-row viewport");
            f.Key(ImGuiKey_PageDown);
            Require(GImGui->NavWindow == f.body, "Page navigation keeps the measured-row body");
        }
        ImGui::SetScrollY(f.body, f.body->ScrollMax.y);
        f.Settle();
        Require(f.cells.size() < 180 && Near(f.result.scroll.content.height, extent),
                "Variable rows keep stable extent after scrolling to the end");
        f.Cell("row-999", 1);
        aligned();
        f.columns[0].width = 90.f;
        f.Frame();
        Require(f.result.scroll.content.height > extent,
                "Width changes remeasure variable content this frame");
        f.rows.resize(1);
        f.Settle();
        Require(f.result.scroll.maximum.y == 0 && f.result.scroll.offset.y == 0,
                "Filtering measured rows removes stale scroll range");
    }
}
void MultipleSelectionAndStableKeys()
{
    Fixture f;
    auto theme = f.ui->GetTheme();
    // A unique marker color isolates actual checkbox geometry from header surfaces/text.
    theme.colors.onPrimary = meldra::Rgba8(31, 173, 97);
    f.ui->SetTheme(theme);
    f.options.selectionMode = TableSelectionMode::Multiple;
    f.rows[1].selectable = false;
    f.selection.keys = {"off-page", "beta"};
    f.Settle();
    Require(Near(f.HeaderMarkHeight(), 0),
            "Selected disabled/off-page keys do not mark the current eligible page as selected");
    f.Click(f.rowCheckbox);
    Require(f.selection.Contains("alpha") && f.selection.Contains("beta") &&
                f.selection.Contains("off-page") && !f.selection.Contains("gamma") && f.changes == 1 &&
                f.activations.empty(),
            "The row checkbox toggles its key once and leaves disabled/off-page keys intact");
    const float mixedMark = f.HeaderMarkHeight();
    Require(mixedMark > 0, "A mixed eligible page draws the indeterminate select-all mark");
    // This is a mixed current page: one eligible row selected, one eligible row clear.
    f.Click(f.selectAll);
    Require(f.selection.Contains("alpha") && f.selection.Contains("gamma") && f.selection.Contains("beta") &&
                f.selection.Contains("off-page") && f.selection.keys.size() == 4 && f.changes == 2 &&
                f.activations.empty(),
            "Mixed select-all selects all eligible page rows without duplicating or discarding keys");
    Require(f.HeaderMarkHeight() > mixedMark + 2,
            "All-selected draws a check rather than retaining the mixed horizontal mark");
    f.Click(f.selectAll);
    Require(f.selection.keys.size() == 2 && f.selection.Contains("off-page") &&
                f.selection.Contains("beta") && f.changes == 3,
            "All-selected select-all clears only eligible page rows and preserves disabled/off-page keys");
    Require(Near(f.HeaderMarkHeight(), 0), "Clearing eligible page rows removes the select-all mark");
    f.Click(f.RowPoint("gamma"));
    f.Click(f.RowPoint("alpha"));
    Require(f.selection.Contains("alpha") && f.selection.Contains("gamma") && f.changes == 5 &&
                f.activations == std::vector<std::string>{"gamma", "alpha"},
            "Multiple row clicks add stable keys without replacing the existing selection");
    f.interactive = true;
    f.Settle();
    const auto alphaId = f.Cell("alpha").controlId;
    const auto gammaId = f.Cell("gamma").controlId;
    Require(alphaId != 0 && gammaId != 0 && alphaId != gammaId,
            "Identically named controls in different rows have different identities");
    const auto keys = f.selection.keys;
    const int changes = f.changes;
    std::reverse(f.rows.begin(), f.rows.end());
    f.Settle();
    Require(f.selection.keys == keys && f.changes == changes && f.Cell("alpha").selected &&
                f.Cell("gamma").selected && f.Cell("alpha").controlId == alphaId &&
                f.Cell("gamma").controlId == gammaId,
            "Reordering rows preserves both selected presentation and stable interactive cell IDs");
    f.rows = {{"delta"}, {"epsilon", false}};
    f.Settle();
    Require(f.selection.keys == keys && f.changes == changes && !f.Cell("delta").selected,
            "Caller-driven paging preserves off-page keys and emits no selection event");
    f.Click(f.selectAll);
    Require(f.selection.Contains("delta") && !f.selection.Contains("epsilon") &&
                f.selection.Contains("alpha") && f.selection.Contains("gamma") &&
                f.selection.Contains("beta") && f.selection.Contains("off-page"),
            "Select-all on the next page touches only its eligible rows");
    f.rows = {{"beta", false}, {"alpha"}, {"gamma"}};
    f.Settle();
    Require(f.Cell("alpha").selected && f.Cell("gamma").selected && f.Cell("alpha").controlId == alphaId &&
                f.Cell("gamma").controlId == gammaId,
            "Returning to a reordered page restores selected rows and their control identities");
    f.Click(f.selectAll);
    Require(!f.selection.Contains("alpha") && !f.selection.Contains("gamma") &&
                f.selection.Contains("delta") && f.selection.Contains("beta") &&
                f.selection.Contains("off-page"),
            "Clearing the restored page preserves selections made on another page");
    for (auto &row : f.rows)
        row.selectable = false;
    f.Settle();
    const auto disabledKeys = f.selection.keys;
    const int disabledChanges = f.changes;
    f.Click(f.selectAll);
    Require(f.selection.keys == disabledKeys && f.changes == disabledChanges,
            "A page with no eligible rows has an inert select-all control");
}

void DisabledInheritance()
{
    Fixture f;
    f.Slots();
    f.interactive = true;
    f.options.selectionMode = TableSelectionMode::Multiple;
    f.selection.keys = {"off-page"};
    for (bool inherited : {false, true})
    {
        f.options.disabled = !inherited;
        f.ancestorDisabled = inherited;
        f.Settle();
        const auto keys = f.selection.keys;
        f.Click(f.cellCheckbox);
        f.Click(f.cellButton);
        f.Click(f.rowCheckbox);
        f.Click(f.RowPoint("alpha"));
        f.Click(f.selectAll);
        for (std::size_t i = 0; i < f.slotChecks.size(); ++i)
            f.Click(f.slotChecks[i]);
        Require(!f.checked && f.buttonClicks == 0 && f.changes == 0 && f.activations.empty() &&
                    f.selection.keys == keys &&
                    std::none_of(f.slotValues.begin(), f.slotValues.end(), [](bool value) { return value; }),
                "Component/ancestor disabled reaches row, select-all, custom cells and every content slot");
    }
    f.options.disabled = f.ancestorDisabled = false;
    f.Settle();
    f.Click(f.cellCheckbox);
    f.Click(f.cellButton);
    for (std::size_t i = 0; i < f.slotChecks.size(); ++i)
        f.Click(f.slotChecks[i]);
    Require(f.checked && f.buttonClicks == 1 &&
                std::all_of(f.slotValues.begin(), f.slotValues.end(), [](bool value) { return value; }) &&
                f.selection.keys == std::vector<std::string>{"off-page"},
            "Re-enabling restores real interaction without leaking disabled state or selecting rows");
}

void SlotsAndStates()
{
    Fixture f;
    f.Slots();
    f.Settle();
    for (std::size_t i = 0; i < f.slotCalls.size(); ++i)
        Require(f.slotCalls[i] == 1 && f.measureCalls[i] == 0 && f.slotWidths[i] > 0,
                "Explicit slot heights skip measure and draw each content callback exactly once");
    f.slots.filters.height.reset();
    f.slots.toolbar.height.reset();
    f.slots.footer.height.reset();
    f.Settle();
    for (std::size_t i = 0; i < f.slotCalls.size(); ++i)
        Require(f.slotCalls[i] == 1 && f.measureCalls[i] == 1 && Near(f.slotWidths[i], f.measureWidths[i]) &&
                    Near(f.slotWidths[i], f.result.scroll.viewport.width + 8),
                "Fixed slots use their full allocation; body excludes its stable scrollbar rail");
    f.slots.footer.measure = {};
    f.Settle();
    const auto footer = f.slotPositions[2];
    f.Settle();
    Require(f.slotCalls[2] == 1 && Near(f.slotPositions[2].y, footer.y),
            "A natural footer converges without replaying its content");
    f.slots.emptyMeasure = [&](float width) {
        ++f.emptyMeasureCalls;
        Require(width > 0, "Empty-state measurement receives the body width in LU");
        return 36.f;
    };
    f.slots.loadingMeasure = [&](float width) {
        ++f.loadingMeasureCalls;
        Require(width > 0, "Loading-state measurement receives the body width in LU");
        return 48.f;
    };
    f.selection.keys = {"off-page"};
    f.rows.clear();
    f.Settle();
    Require(f.emptyMeasureCalls > 0 && f.emptyCalls == 1 && f.loadingCalls == 0 && f.cells.empty() &&
                f.stateSize.width > 0 && f.stateSize.height > 0 && f.changes == 0 &&
                f.selection.keys == std::vector<std::string>{"off-page"},
            "Empty data calls only the empty-state slot once and retains caller selection");
    const float expectedStateY = f.stateClip.Min.y + (f.stateClip.GetHeight() - 36.f * f.Scale()) / 2.f;
    Require(Near(f.stateCursor.y, expectedStateY),
            "Measured table empty content is vertically centered through LU layout at the active DPI");
    f.options.loading = true;
    f.Settle();
    Require(f.loadingMeasureCalls > 0 && f.emptyCalls == 0 && f.loadingCalls == 1 && f.cells.empty(),
            "Loading takes precedence over empty without replaying either slot");
    f.rows = {{"new-row"}};
    f.options.selectionMode = TableSelectionMode::Multiple;
    f.Settle();
    f.Click(f.selectAll);
    Require(f.loadingCalls == 1 && f.cells.empty() && f.changes == 0 &&
                f.selection.keys == std::vector<std::string>{"off-page"},
            "Loading with real data suppresses row content and disables header selection");
    f.options.loading = false;
    f.options.showHeader = false;
    f.Settle();
    Require(f.emptyCalls == 0 && f.loadingCalls == 0 && !f.cells.empty() && f.headings.empty(),
            "Finishing loading resumes real cells and showHeader=false suppresses header callbacks");

    f.slots.empty = {};
    f.slots.loading = {};
    f.slots.emptyMeasure = {};
    f.slots.loadingMeasure = {};
    f.rows.clear();
    f.Settle();
    Require(f.cells.empty() && f.emptyCalls == 0,
            "Table renders its built-in empty state when no custom state slot is supplied");
    f.options.loading = true;
    f.Settle();
    Require(f.cells.empty() && f.loadingCalls == 0,
            "Table renders its built-in loading state when no custom state slot is supplied");
}

void TinyBounds()
{
    Fixture f;
    f.Slots();
    f.selection.keys = {"keep"};
    for (float dpi : {96.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        for (float extent : {1.f, 3.f, 16.f, 40.f, 80.f})
        {
            f.options.width = extent;
            f.options.height = extent;
            f.Settle();
            const auto &scroll = f.result.scroll;
            Require(Near(f.occupied.x, extent * f.Scale()) && Near(f.occupied.y, extent * f.Scale()) &&
                        std::isfinite(scroll.viewport.width) && scroll.viewport.width >= 0 &&
                        std::isfinite(scroll.viewport.height) && scroll.viewport.height >= 0 &&
                        std::isfinite(scroll.maximum.x) && scroll.maximum.x >= 0 &&
                        std::isfinite(scroll.maximum.y) && scroll.maximum.y >= 0 && f.changes == 0 &&
                        f.selection.keys == std::vector<std::string>{"keep"},
                    "Tiny Table allocations remain finite, honor their bounds and preserve caller data");
        }
    }
    f.options.width = f.options.height = 0.f;
    f.Settle();
    Require(!f.cells.empty() && !f.headings.empty() && f.slotCalls == std::array<int, 3>{1, 1, 1},
            "Restoring space after tiny bounds restores cells and slots without stale native state");
}
void CustomCellVerticalAlignment()
{
    for (const float dpi : {96.f, 144.f, 192.f})
    {
        Fixture f;
        f.Columns(1);
        auto &column = f.columns[0];
        column.cellMeasure = [](const Row &, float) { return 10.f; };
        f.dpi = dpi;
        for (const auto [align, expectedOffset] :
             {std::pair{TableVerticalAlign::Top, 0.f}, std::pair{TableVerticalAlign::Center, 13.f},
              std::pair{TableVerticalAlign::Bottom, 26.f}})
        {
            column.verticalAlign = align;
            f.Settle();
            const float expected = f.Cell("alpha").bounds.Min.y + (4.f + expectedOffset) * f.Scale();
            Require(Near(f.alignedCellCursor.y, expected),
                    "Custom cell content honors top, center and bottom alignment at each DPI");
        }
    }
    Fixture cached;
    cached.Columns(1);
    cached.Frame();
    Require(Near(cached.alignedCellCursor.y, cached.Cell("alpha").bounds.Min.y + 4.f),
            "Unmeasured custom content starts at the top before its natural height is known");
    cached.Frame();
    Require(Near(cached.alignedCellCursor.y, cached.Cell("alpha").bounds.Min.y + 17.f),
            "Unmeasured custom content centers using its previous frame height");
}
void SplitFooterWidths()
{
    Fixture f;
    f.options.footerStartWidth = 180.f;
    std::array<float, 2> measured{}, drawn{};
    for (int i : {0, 1})
    {
        auto &slot = i ? f.slots.footerEnd : f.slots.footerStart;
        slot.measure = [&, i](float width) {
            measured[i] = width;
            return width < 200.f ? 48.f : 24.f;
        };
        slot.content = [&, i](float width) {
            drawn[i] = width;
            ImGui::Dummy(f.ui->Scale().Px(width, width < 200.f ? 48.f : 24.f));
        };
    }
    for (float dpi : {96.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        for (float width : {640.f, 354.f})
        {
            f.width = width;
            f.Frame();
            Require(Near(drawn[0], 180.f) && Near(measured[0], drawn[0]) && Near(measured[1], drawn[1]),
                    "Split footers measure each slot at its own drawing width before wrapping");
        }
    }
    const float full = drawn[0] + drawn[1];
    f.slots.footerStart = {};
    f.Frame();
    Require(Near(measured[1], full) && Near(drawn[1], full), "A lone end slot uses the whole footer");
}
void GridSlotSpacing()
{
    Fixture f;
    f.Columns(3);
    f.columns[0].pin = TableColumnPin::Left;
    f.columns[2].pin = TableColumnPin::Right;
    f.columns[0].width = f.columns[2].width = 120.f;
    auto theme = f.ui->GetTheme();
    theme.components.control.itemGap = 8.f;
    f.ui->SetTheme(theme);
    int calls = 0;
    std::array<float, 3> headerMeasured{}, headerDrawn{}, cellMeasured{}, cellDrawn{};
    const auto pair = [&] {
        ++calls;
        ImGui::Dummy(f.ui->Scale().Px(10, 8));
        const auto first = Fixture::LastRect();
        ImGui::Dummy(f.ui->Scale().Px(10, 8));
        const auto next = Fixture::LastRect();
        Require(Near(next.Min.y - first.Max.y, 8 * f.Scale()) && Near(first.Min.x, next.Min.x),
                "Composed grid/state slots keep the caller's flow spacing and left edge");
    };
    for (std::size_t i = 0; i < f.columns.size(); ++i)
    {
        auto &column = f.columns[i];
        column.header = [&, i](float width, float) {
            headerDrawn[i] = width;
            Require(Near(ImGui::GetContentRegionAvail().x, width * f.Scale()),
                    "Filling header controls respect both horizontal insets");
            pair();
        };
        column.cell = [&, i](const Row &, const TableCellContext &cell) {
            cellDrawn[i] = cell.width;
            Require(Near(ImGui::GetContentRegionAvail().x, cell.width * f.Scale()),
                    "Filling body controls respect both horizontal insets");
            pair();
        };
        column.headerMeasure = [&, i](float width) {
            headerMeasured[i] = width;
            return 24.f;
        };
        column.cellMeasure = [&, i](const Row &, float width) {
            cellMeasured[i] = width;
            return 24.f;
        };
    }
    f.slots.empty = f.slots.loading = [&](meldra::geometry::Size) { pair(); };
    for (float dpi : {96.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        calls = 0;
        f.rows = {{"alpha"}};
        f.options.loading = false;
        f.Frame();
        Require(calls == 6, "Pinned and regular headers and cells each draw once");
        for (std::size_t i = 0; i < f.columns.size(); ++i)
            Require(Near(headerMeasured[i], headerDrawn[i]) && Near(cellMeasured[i], cellDrawn[i]),
                    "Header and cell pure measures receive the same padding-excluded width as drawing");
        f.rows.clear();
        f.Frame();
        f.options.loading = true;
        f.Frame();
        Require(calls == 14, "Each state slot draws once alongside its three headers");
    }
}
void SlotContentSpacing()
{
    for (float dpi : {96.f, 144.f, 192.f})
        for (float gap : {0.f, 7.f})
        {
            Fixture f;
            f.dpi = dpi;
            auto theme = f.ui->GetTheme();
            theme.components.control.itemGap = gap;
            f.ui->SetTheme(theme);
            const SegmentedItem modes[]{{0, "one", "One"}, {1, "two", "Two"}};
            int selected = 0;
            float predicted = 0, actual = 0;
            ImRect segmented, button;
            for (auto *slot : {&f.slots.filters, &f.slots.toolbar, &f.slots.footerStart, &f.slots.footerEnd})
            {
                slot->measure = [&](float width) {
                    predicted = MeasureSegmented(*f.ui, modes, width).preferred.height + gap +
                                MeasureButton(*f.ui, "Clear").preferred.height;
                    return predicted;
                };
                slot->content = [&](float width) {
                    ImGui::BeginGroup();
                    Segmented(*f.ui, "mode", modes, selected, width);
                    segmented = Fixture::LastRect();
                    Button(*f.ui, "clear", "Clear");
                    button = Fixture::LastRect();
                    ImGui::EndGroup();
                    actual = ImGui::GetItemRectSize().y / f.Scale();
                    Require(Near(button.Min.y - segmented.Max.y, gap * f.Scale()),
                            "Table slots inherit the caller's spacing between composed controls");
                    Require(Near(actual, ImGui::GetWindowSize().y / f.Scale()),
                            "Slot allocation fits actual composed content without trailing blank height");
                };
            }
            f.options.footerStartWidth = 260.f;
            f.height = 1000.f;
            f.Settle();
            Require(Near(predicted, actual), "Slot pure measurement and drawing use matching flow spacing");
        }
}
} // namespace

int main()
{
    try
    {
        WeightedColumnsAndBounds();
        PinnedColumnsStayInPlace();
        PinnedBodyViewport();
        FitParentAndDpi();
        StationaryRegionsAndScrolling();
        SingleSelectionAndInteractiveCells();
        KeyboardSelectionAndCells();
        MultipleSelectionAndStableKeys();
        SelectionMutationInCells();
        TextRowClipping();
        MeasuredRowClipping();
        DisabledInheritance();
        SlotsAndStates();
        TinyBounds();
        CustomCellVerticalAlignment();
        SlotContentSpacing();
        SplitFooterWidths();
        GridSlotSpacing();
        std::cout << "Table checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
