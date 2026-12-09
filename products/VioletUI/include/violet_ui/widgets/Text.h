#pragma once
#include "ControlSize.h"
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class TextTone
{
    Normal,
    Muted,
    Primary,
    Success,
    Warning,
    Danger
};
enum class TextLayout
{
    Natural,    // Explicit newlines only.
    Wrap,       // Native plain-text word wrapping.
    SingleLine, // First line, clipped to the allocated width.
    Ellipsis    // First line, shortened at UTF-8 code point boundaries with "...".
};
enum class TextWidthMode
{
    Auto, // width=0 follows the standalone layout mode; positive width is an allocation.
    Fixed // width is an allocation, including zero. Use for layout-assigned rectangles.
};
enum class TextSize
{
    Inherit, // Keep the surrounding font scope.
    Body,
    Small,
    Title,
    Brand
};
enum class TextAlign
{
    Left,
    Center,
    Right
};
struct TextOptions
{
    TextTone tone = TextTone::Normal;
    TextLayout layout = TextLayout::Natural;
    float width = 0; // LU; positive = allocated width. Must be finite and nonnegative.
    TextWidthMode widthMode = TextWidthMode::Auto;
    TextSize size = TextSize::Inherit;
    TextAlign align = TextAlign::Left; // Align each line within the allocated width; no vertical positioning.
};
// Pure measurement in DrawMenu/StyleScope; returns LU, never submits an item or reads cursor/available space.
// Auto width=0 measures natural width. Fixed accepts zero and reserves one line without glyphs.
ControlSize MeasureText(Context &ui, std::string_view text, const TextOptions &options = {});
// Same layout calculation as MeasureText. With Auto width=0, Natural uses natural width; other modes
// use current available width. Fixed never reads available width, including at zero.
// Ignores the caller's wrap scope; inherits disabled alpha once. No state or ID.
void Text(Context &ui, std::string_view text, const TextOptions &options = {});
// Inside DrawMenu/StyleScope; wrapping follows the caller's current text-wrap scope.
// Kept for source compatibility, including Text(text, true). Plain text, no markup or rich text.
void Text(std::string_view text, bool muted = false);
} // namespace violet_ui
