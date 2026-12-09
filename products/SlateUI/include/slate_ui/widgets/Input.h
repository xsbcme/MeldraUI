#pragma once
#include <slate_ui/Context.h>
#include <span>
namespace slate_ui
{
bool Input(Context &ui, const char *id, std::span<char> buffer, float width);
} // namespace slate_ui
