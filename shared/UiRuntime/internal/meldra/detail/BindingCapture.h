#pragma once
#include <meldra/input/Binding.h>

namespace meldra::detail
{
enum class BindingPhase
{
    Idle,
    Arming,
    Listening,
    WaitingRelease
};
struct BindingPolicy
{
    bool keyboard = true, mouse = true, modifiers = true, modifierOnly = true;
};
struct BindingFieldOptions
{
    BindingPolicy policy;
    float actionWidth = 0; // Physical pixels, included in the submitted size.
    bool enabled = true, readOnly = false, clearable = true, hasValue = false;
};
struct BindingFieldResult
{
    BindingPhase phase = BindingPhase::Idle;
    std::optional<input::Binding> candidate;
    bool started = false, submitted = false, cancelled = false, cleared = false;
    bool hovered = false, held = false, focusVisible = false, actionHovered = false;
    bool rejected = false;
};
} // namespace meldra::detail
