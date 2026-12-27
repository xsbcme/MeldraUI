#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/graphics/Canvas.h>
#include <meldra/runtime/Runtime.h>
#include <span>

namespace meldra::ui::grid
{
// Private, unstyled grid in the current frame/container. No child window, scrolling,
// implicit borders/backgrounds/headers, sorting, resizing or saved settings are created.
// Sizes use screen pixels, not LU/framebuffer pixels. Widths must be finite and >= 1;
// column widths are truncated to whole pixels. Use the same widths for header/body.
// widthPx is the full grid allocation (normally the sum of the pixel column widths),
// not the scroll viewport width. The caller supplies stable IDs and owns all values.
// False means the host skips content; only a successful Begin needs End.
// This engine supports 1..511 columns.
bool Begin(const char *id, float widthPx, std::span<const float> columnWidthsPx);
void End();

// Call before cells. Zero cell padding; minHeightPx is finite and nonnegative.
// This is a minimum, not a vertical cell clip: taller controls grow the row.
void NextRow(float minHeightPx);
// heightPx > 0 is an exact-height guarantee from the caller; zero visits every row.
// Native clipping preserves extent and navigation ranges. The callback calls NextRow.
void VisitRows(std::size_t count, float heightPx, const std::function<void(std::size_t)> &row);
// Exact variable-height geometry, computed without submitting cells. offsetsPx starts at zero,
// has count+1 strictly increasing finite entries and is borrowed only during this call.
// Includes native navigation/scoring ranges; every visited callback runs once in row order.
void VisitRows(std::span<const float> offsetsPx, const std::function<void(std::size_t)> &row);
// Enters a cell and establishes its available width and drawing/input clip.
// False allows skipping output, but not a cell needed to determine row height.
bool Column(int index);
// Explicit product-resolved color (including ancestor alpha), painted below all cells.
// Call inside the row; the background uses its eventual height when the row ends.
void RowBackground(Color color);
// Full, unclipped row bounds in screen pixels. Y is exact immediately after NextRow;
// height includes submitted cells so far, including the current cell. Query after
// all cells for final height. No layout, input or last-item feedback is changed.
geometry::Rect RowBounds();
// Drawing only, after all cells: temporarily replaces the drawing clip with the
// table's visible inner clip, so full-row focus/separators are not clipped to a cell.
// Input clipping, layout and last-item feedback remain unchanged. The callback runs
// synchronously at most once, is not retained, and must not submit items/containers.
void PaintRow(Runtime &runtime, const std::function<void(graphics::Canvas &)> &paint);
// Once after NextRow and before cell controls, even if Column(0) would return false.
// Enters column zero, submits an invisible full-row native selectable, then restores
// the cell cursor. Subsequent controls may overlap; inherited disabled policy applies.
// heightPx must be finite and positive and cover the intended row height. The return
// value reports activation, never mutates selected, and does not close a popup.
// Query last-item feedback immediately, before submitting any cell controls.
bool SelectRow(const char *id, bool selected, float heightPx);

class Scope
{
  public:
    Scope(const char *id, float widthPx, std::span<const float> columnWidthsPx)
        : begun_(Begin(id, widthPx, columnWidthsPx))
    {
    }
    ~Scope()
    {
        if (begun_)
            End();
    }
    Scope(const Scope &) = delete;
    Scope &operator=(const Scope &) = delete;
    explicit operator bool() const
    {
        return begun_;
    }

  private:
    bool begun_;
};
} // namespace meldra::ui::grid
