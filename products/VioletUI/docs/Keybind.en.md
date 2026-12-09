# Key binding

[中文](Keybind.md) | **English**

`widgets/Keybind.h` provides Keybind, pure MeasureKeybind and FormatBinding.
Pass a stable ID, caller-owned `std::optional<meldra::input::Binding>` and a width in LU.
Use nullopt for an unbound field. Invalid triggers are rejected. Measurement reports a minimum width
that preserves an operable cancellation target.

## Interaction and results

Click or activate with Enter/Space. Already held keys must be released before recording starts.
Record one trigger with optional modifiers: concrete named Key values, five mouse buttons, or a
standalone left/right modifier. Sequences and wheel gestures are unsupported.
Release all keys to submit. Escape cancels. The trailing cross clears normally and cancels recording.
Mouse triggers are accepted inside the recording area; outside clicks cancel without clicking through.
Focus loss, disabling, clipping, omission and destruction release capture.

KeybindResult.phase is persistent state; started/submitted/cancelled/cleared are frame events.
changed reports actual value changes. Rebinding the same value submits with changed=false.
Clearing is separate from submission. Disabled/read-only fields cannot record or clear.
language selects Chinese or English prompts and key names. clearable=false still preserves cancellation.

## Input ownership

Each Runtime has one capture owner. Native active-item and key ownership coordinate input; the widget
does not poll platform input or take the event queue.
`Runtime::InputState()` returns processed frame input including focused, textEditing, bindingCapture
and bindingInputBlocked. RenderFrame.hostEffects exposes the last two as well.
Hosts must gate business input through the entire release barrier, not just the submitted frame.

Evaluate business activation outside drawing. Keep advancing Runtime frames and business input when
the menu is hidden. `input::Matches` uses strict modifiers and returns false when unfocused or blocked.
It is not a global shortcut registry and cannot suppress an unrelated host input polling loop.

## Values and application boundaries

Binding contains a Key/MouseButton trigger variant and Modifiers.
`BindingIdentifier` / `ParseBinding` provide stable identifiers such as `mouse:Right` and
`keyboard:K:ctrl`. Unknown keys, duplicate modifiers, invalid enums and aggregate pseudo-keys are rejected.
Persist these identifiers rather than localized labels or enum ordinals. The caller represents an
unbound configuration, for example with JSON null.

Hold/Toggle behavior, scopes, conflicts and reserved keys belong to the application.

See samples/recipes/Settings.h for a compilable composition and the component-demo input page for interaction.
