#pragma once
#include <imgui.h>
#include <stdexcept>

namespace test_detail
{
// Find the product surface's full-window clip in submitted draw data, using a unique test color.
// This observes the rendered outer frame without depending on ImGui's private window registry.
inline ImVec4 PopupBounds(ImU32 surfaceColor)
{
    for (const auto *list : ImGui::GetDrawData()->CmdLists)
        for (const auto &command : list->CmdBuffer)
            for (unsigned i = 0; i < command.ElemCount; ++i)
            {
                const auto index = list->IdxBuffer[command.IdxOffset + i] + command.VtxOffset;
                if (list->VtxBuffer[index].col == surfaceColor)
                    return command.ClipRect;
            }
    throw std::runtime_error("Expected a rendered popup surface");
}
} // namespace test_detail
