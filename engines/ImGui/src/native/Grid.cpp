#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <imgui_internal.h>
#include <initializer_list>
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
void PaintRow(const std::function<void(graphics::Canvas &)> &paint)
{
    const auto &table = CurrentGrid();
    if (!table.IsInsideRow)
        throw std::logic_error("Grid PaintRow requires NextRow first");
    if (!paint)
        return;
    auto canvas = engine::NativeCanvas(*table.InnerWindow->DrawList);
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
