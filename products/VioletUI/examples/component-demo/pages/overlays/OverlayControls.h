#pragma once
#include <array>
#include <violet_ui/components/Dialog.h>
namespace violet_ui::example
{
struct OverlayControlsState
{
    DialogState dialog, nested, confirmation;
    std::array<char, 128> name{"Violet workspace"};
    bool movable = true, enabled = true;
    int confirmed = 0;
    int accepted = 0, cancelled = 0;
    MessageId persistent = 0;
};
void DrawOverlayControls(Context &, OverlayControlsState &);
void DrawOverlayDialogs(Context &, OverlayControlsState &);
} // namespace violet_ui::example
