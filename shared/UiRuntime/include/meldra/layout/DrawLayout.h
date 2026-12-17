#pragma once
#include <functional>
#include <meldra/display/Display.h>
#include <meldra/layout/Layout.h>

namespace meldra::layout
{
using DrawChild = std::function<void(size_t index, const Rect &arranged, Vec2 sizeScreen)>;
enum class LayoutAnchor
{
    Margin, // Standalone root: cursor is the outer allocation, including its margins.
    Border  // Nested child: parent callback has already positioned its border box.
};
// Positions each callback at its child's border box and supplies the border extent in pixels.
// Available space and line starts are local to that allocation until the callback returns.
// Pure box geometry creates no window, clip or input item. Contents submit real controls once.
// Use Border when recursively drawing an already positioned child; margins are then counted once.
// Reserves only the selected root box after drawing; callbacks may throw without leaking a scope.
void DrawLayout(const display::ScaleContext &scale, Node &root, const DrawChild &drawChild,
                LayoutAnchor anchor = LayoutAnchor::Margin);
} // namespace meldra::layout
