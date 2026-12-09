#pragma once
#include "state/ContextState.h"
#include <violet_ui/Context.h>
namespace violet_ui::widgets
{
// Product activation feedback shared by self-drawn controls; selection is separate business state.
struct Feedback
{
    float hover;
    bool held, focusVisible;
};
Feedback LastFeedback(Context &ui);
bool Activate(meldra::Vec2 size, const char *localId);
void FocusOutline(Context &ui, meldra::Vec2 min, meldra::Vec2 max, float radius);
} // namespace violet_ui::widgets
