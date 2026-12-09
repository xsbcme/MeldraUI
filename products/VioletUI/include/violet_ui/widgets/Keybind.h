#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <meldra/input/Binding.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
enum class KeybindLanguage
{
    Chinese,
    English
};
enum class KeybindPhase
{
    Idle,
    Arming,
    Listening,
    WaitingRelease
};
struct KeybindOptions
{
    bool allowKeyboard = true, allowMouse = true, allowModifiers = true, allowModifierOnly = true;
    bool clearable = true, readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
    KeybindLanguage language = KeybindLanguage::Chinese;
};
struct KeybindResult
{
    KeybindPhase phase = KeybindPhase::Idle;
    bool started = false, submitted = false, changed = false, cleared = false, cancelled = false;
    bool rejected = false;
};
// Pure display formatting; persistence uses input::BindingIdentifier, never this localized text.
std::string FormatBinding(const meldra::input::Binding &binding,
                          KeybindLanguage language = KeybindLanguage::Chinese);
ControlSize MeasureKeybind(Context &ui, float width, const KeybindOptions &options = {});
// Caller owns value. Click/Enter starts; Escape cancels. Initial held keys are ignored.
// Commit after release; rebinding the same value submits without changed. Clearing is separate.
// Runtime::InputState/RenderFrame::hostEffects report capture and its release barrier.
KeybindResult Keybind(Context &ui, const char *id, std::optional<meldra::input::Binding> &value, float width,
                      const KeybindOptions &options = {});
} // namespace violet_ui
