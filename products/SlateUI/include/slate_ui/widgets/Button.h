#pragma once
#include <slate_ui/Context.h>
#include <string_view>
namespace slate_ui
{
struct ButtonOptions
{
    float width = 100;
    bool selected = false;
};
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options = {});
} // namespace slate_ui
