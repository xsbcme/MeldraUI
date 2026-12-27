#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <imgui_internal.h>
#include <initializer_list>
#include <limits>
#include <meldra/detail/Grid.h>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>

namespace meldra::ui::grid
{
namespace
{
void CheckFrame()
{
    if (!GImGui || !GImGui->WithinFrameScope || !GImGui->CurrentWindow)
        throw std::logic_error("Grid requires an active frame and container");
}
ImGuiTable &CurrentGrid()
{
    CheckFrame();
    auto *table = GImGui->CurrentTable;
    if (!table || table->InnerWindow != GImGui->CurrentWindow)
        throw std::logic_error("Grid operations require their current table/container");
    return *table;
}
// Apply only while computing grid geometry: controls keep their original frame padding.
class LayoutStyle
{
  public:
    LayoutStyle()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, ImGui::GetStyle().FramePadding.y));
    }
    ~LayoutStyle()
    {
        ImGui::PopStyleVar(2);
    }
    LayoutStyle(const LayoutStyle &) = delete;
    LayoutStyle &operator=(const LayoutStyle &) = delete;
};
class RowSelectionScope
{
  public:
    explicit RowSelectionScope(const char *id) : origin_(ImGui::GetCursorScreenPos())
    {
        ImGui::PushID(id);
        for (auto color :
             {ImGuiCol_Header, ImGuiCol_HeaderHovered, ImGuiCol_HeaderActive, ImGuiCol_NavCursor})
            ImGui::PushStyleColor(color, ImVec4(0, 0, 0, 0));
    }
    ~RowSelectionScope()
    {
        ImGui::PopStyleColor(4);
        ImGui::PopID();
        ImGui::SetCursorScreenPos(origin_);
    }
    RowSelectionScope(const RowSelectionScope &) = delete;
    RowSelectionScope &operator=(const RowSelectionScope &) = delete;

  private:
    ImVec2 origin_;
};
} // namespace

bool Begin(const char *id, float widthPx, std::span<const float> columnWidthsPx)
{
    if (!id || !*id || !std::isfinite(widthPx) || widthPx < 1 || columnWidthsPx.empty() ||
        columnWidthsPx.size() >= IMGUI_TABLE_MAX_COLUMNS)
        throw std::invalid_argument("Grid needs a stable ID, positive pixel width and 1..511 columns");
    double total = 0;
    for (float width : columnWidthsPx)
    {
        if (!std::isfinite(width) || width < 1)
            throw std::invalid_argument("Grid column widths must be finite and at least one pixel");
        total += std::floor(width);
    }
    if (!std::isfinite(static_cast<float>(total)))
        throw std::invalid_argument("Grid total column width must be finite");
    CheckFrame();
    const LayoutStyle layout;
    constexpr auto flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings |
                           ImGuiTableFlags_NoKeepColumnsVisible | ImGuiTableFlags_NoPadOuterX |
                           ImGuiTableFlags_NoPadInnerX;
    if (!ImGui::BeginTable(id, static_cast<int>(columnWidthsPx.size()), flags, {widthPx, 0}))
        return false;
    for (int index = 0; index < static_cast<int>(columnWidthsPx.size()); ++index)
    {
        const float width = std::floor(columnWidthsPx[index]);
        ImGui::TableSetupColumn("",
                                ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize |
                                    ImGuiTableColumnFlags_IndentDisable,
                                width);
        // Pinned native layout otherwise keeps the old WidthRequest for a previously
        // clipped column. Supplied geometry must update identically in header and body.
        auto &column = GImGui->CurrentTable->Columns[index];
        column.WidthRequest = width;
        column.AutoFitQueue = 0;
    }
    return true;
}
void End()
{
    ImGui::EndTable();
}
void NextRow(float minHeightPx)
{
    if (!std::isfinite(minHeightPx) || minHeightPx < 0)
        throw std::invalid_argument("Grid minimum row height must be finite and nonnegative");
    (void)CurrentGrid();
    const LayoutStyle layout;
    ImGui::TableNextRow(ImGuiTableRowFlags_None, minHeightPx);
}
bool Column(int index)
{
    const auto &table = CurrentGrid();
    if (!table.IsInsideRow)
        throw std::logic_error("Grid Column requires NextRow first");
    if (index < 0 || index >= table.ColumnsCount)
        throw std::invalid_argument("Grid column index is out of range");
    return ImGui::TableSetColumnIndex(index);
}
void VisitRows(std::size_t count, float heightPx, const std::function<void(std::size_t)> &row)
{
    (void)CurrentGrid();
    if (!std::isfinite(heightPx) || heightPx < 0 || !row ||
        count > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::invalid_argument("Grid row iteration requires a callback, valid count and height");
    if (heightPx == 0)
    {
        for (std::size_t i = 0; i < count; ++i)
            row(i);
        return;
    }
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(count), heightPx);
    while (clipper.Step())
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            row(static_cast<std::size_t>(i));
}
void VisitRows(std::span<const float> offsets, const std::function<void(std::size_t)> &row)
{
    auto &initialTable = CurrentGrid();
    if (!row || offsets.empty() || offsets.front() != 0 ||
        offsets.size() - 1 > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::invalid_argument("Grid variable rows require a callback and zero-based offsets");
    for (std::size_t i = 1; i < offsets.size(); ++i)
        if (!std::isfinite(offsets[i]) || offsets[i] <= offsets[i - 1])
            throw std::invalid_argument("Grid variable row offsets must be finite and strictly increasing");
    const auto count = static_cast<int>(offsets.size() - 1);
    if (count == 0)
        return;
    if (initialTable.IsInsideRow)
        ImGui::TableEndRow(&initialTable);
    auto &g = *GImGui;
    auto *window = initialTable.InnerWindow;
    const float origin = window->DC.CursorPos.y;
    // Variable-height counterpart of the native clipper's visible, focused and scoring ranges.
    // This adapter is deliberately engine-private and pinned to the native version.
    std::array<std::pair<int, int>, 7> ranges;
    std::size_t rangeCount = 0;
    const bool navigating =
        g.NavMoveScoringItems && g.NavWindow && g.NavWindow->RootWindowForNav == window->RootWindowForNav;
    const auto include = [&](float low, float high, bool expand) {
        if (low > high)
            return;
        int first = static_cast<int>(std::upper_bound(offsets.begin(), offsets.end(), low - origin) -
                                     offsets.begin()) -
                    1;
        int last = static_cast<int>(std::lower_bound(offsets.begin(), offsets.end(), high - origin) -
                                    offsets.begin());
        first = std::clamp(first - (expand && g.NavMoveClipDir == ImGuiDir_Up), 0, count - 1);
        last = std::clamp(last + (expand && g.NavMoveClipDir == ImGuiDir_Down), first + 1, count);
        ranges[rangeCount++] = {first, last};
    };
    if (g.LogEnabled)
        ranges[rangeCount++] = {0, count};
    else
    {
        include(window->ClipRect.Min.y, window->ClipRect.Max.y, navigating);
        if (navigating)
        {
            include(g.NavScoringRect.Min.y, g.NavScoringRect.Max.y, true);
            include(g.NavScoringNoClipRect.Min.y, g.NavScoringNoClipRect.Max.y, true);
            if ((g.NavMoveFlags & ImGuiNavMoveFlags_IsTabbing) && g.NavTabbingDir == -1)
                ranges[rangeCount++] = {count - 1, count};
        }
        if (g.NavId != 0 && window->NavLastIds[0] == g.NavId)
        {
            const auto focus = ImGui::WindowRectRelToAbs(window, window->NavRectRel[0]);
            include(focus.Min.y, focus.Max.y, false);
        }
        const auto &box = g.BoxSelectState;
        if (box.IsActive && box.Window == window && box.UnclipMode)
            include(box.UnclipRect.Min.y, box.UnclipRect.Max.y, false);
    }
    std::sort(ranges.begin(), ranges.begin() + rangeCount);
    int next = 0;
    const auto seek = [&](int index) {
        auto &table = CurrentGrid();
        if (table.IsInsideRow)
            ImGui::TableEndRow(&table);
        const float y = origin + offsets[index];
        const float previousHeight = index ? offsets[index] - offsets[index - 1] : 0;
        table.CurrentRow += index - next;
        table.RowBgColorCounter += index - next;
        window->DC.CursorPos.y = table.RowPosY2 = y;
        window->DC.CursorMaxPos.y = std::max(window->DC.CursorMaxPos.y, y - g.Style.ItemSpacing.y);
        window->DC.CursorPosPrevLine.y = y - previousHeight;
        window->DC.PrevLineSize.y = previousHeight - g.Style.ItemSpacing.y;
    };
    for (std::size_t range = 0; range < rangeCount; ++range)
    {
        const auto [first, last] = ranges[range];
        if (last <= next)
            continue;
        seek(std::max(first, next));
        next = std::max(first, next);
        for (; next < last; ++next)
        {
            row(static_cast<std::size_t>(next));
            auto &table = CurrentGrid();
            if (table.IsInsideRow)
                ImGui::TableEndRow(&table);
            if (table.RowPosY2 > origin + offsets[next + 1] + .5f)
                throw std::invalid_argument("Grid row content exceeds its pure measured height");
        }
    }
    seek(count);
}
void RowBackground(Color color)
{
    if (!CurrentGrid().IsInsideRow)
        throw std::logic_error("Grid RowBackground requires NextRow first");
    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, color);
}
geometry::Rect RowBounds()
{
    const auto &table = CurrentGrid();
    if (!table.IsInsideRow)
        throw std::logic_error("Grid RowBounds requires NextRow first");
    float bottom = table.RowPosY2;
    if (table.CurrentColumn >= 0 && table.Columns[table.CurrentColumn].IsEnabled)
        bottom = std::max(bottom, table.InnerWindow->DC.CursorMaxPos.y + table.RowCellPaddingY);
    return {table.WorkRect.Min.x, table.RowPosY1, table.WorkRect.GetWidth(), bottom - table.RowPosY1};
}
void PaintRow(Runtime &runtime, const std::function<void(graphics::Canvas &)> &paint)
{
    const auto &table = CurrentGrid();
    if (!table.IsInsideRow)
        throw std::logic_error("Grid PaintRow requires NextRow first");
    if (!paint)
        return;
    auto canvas = runtime.Painter();
    canvas.PushClipRect(table.InnerClipRect.Min, table.InnerClipRect.Max, false);
    struct RestoreClip
    {
        graphics::Canvas &canvas;
        ~RestoreClip()
        {
            canvas.PopClipRect();
        }
    } restore{canvas};
    paint(canvas);
}
bool SelectRow(const char *id, bool selected, float heightPx)
{
    if (!id || !*id || !std::isfinite(heightPx) || heightPx <= 0)
        throw std::invalid_argument("Grid row selection needs a stable ID and positive finite height");
    (void)Column(0);
    const RowSelectionScope selection(id);
    constexpr auto flags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap |
                           ImGuiSelectableFlags_NoPadWithHalfSpacing | ImGuiSelectableFlags_NoAutoClosePopups;
    return ImGui::Selectable("##row", selected, flags, {0, heightPx});
}
} // namespace meldra::ui::grid
