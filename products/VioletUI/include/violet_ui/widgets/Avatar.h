#pragma once
#include "ControlSize.h"
#include <meldra/core/Types.h>
#include <optional>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class AvatarShape
{
    Circle,
    Square
};
struct AvatarOptions
{
    float size = 32; // Exact square size in LU; finite and positive. Never shrinks the scoped font.
    AvatarShape shape = AvatarShape::Circle;
    // Borrowed, optional host texture. Must remain valid for this backend/device through rendering.
    // The host loads/uploads/releases it and handles device recovery. No file/network/GPU work here.
    std::optional<meldra::ImageHandle> texture;
    meldra::Vec2 uv0{0, 0}, uv1{1, 1}; // Finite UVs, including flipped regions; host chooses aspect/crop.
};
// Pure LU measurement in DrawMenu/StyleScope, with no item submission or resource access.
ControlSize MeasureAvatar(Context &ui, const AvatarOptions &options = {});
// Read-only: no activation, focus, selection, tooltip, or image loading. One noninteractive item.
// Stable ID is separate from fallback text. No state is stored; inherited disabled alpha applies once.
// Without texture, shows up to two UTF-8 code points of the first line (letters or Chinese); empty = "?".
// Text uses the scoped font, clips to a safe inset, and drops trailing code points if necessary.
// Circle images use a UV-mapped circular mesh with an alpha fringe, never a rectangular image mask.
void Avatar(Context &ui, const char *id, std::string_view text = "?", const AvatarOptions &options = {});
} // namespace violet_ui
