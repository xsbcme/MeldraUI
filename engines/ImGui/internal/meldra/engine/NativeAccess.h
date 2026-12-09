#pragma once
#include <imgui.h>
#include <meldra/runtime/Runtime.h>
namespace meldra::engine
{
graphics::Canvas NativeCanvas(ImDrawList &draw);
ImGuiContext *NativeContext(Runtime &runtime);
bool AppFocused(Runtime &runtime);
ImFont *NativeFont(Runtime &runtime, FontHandle font);
ImTextureRef NativeImage(Runtime &runtime, ImageHandle image);
// Explicit advanced interop. The borrowed context and its external frames remain host-owned.
std::unique_ptr<Runtime> BorrowContext(ImGuiContext *context);
} // namespace meldra::engine
