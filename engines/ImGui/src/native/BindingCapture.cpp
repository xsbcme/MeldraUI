#include "BindingCapture.h"
#include "Keys.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace meldra::engine
{
namespace
{
input::Key LogicalKey(ImGuiKey key)
{
    for (int i = 1; i <= static_cast<int>(input::Key::ModSuper); ++i)
        if (NativeKey(static_cast<input::Key>(i)) == key)
            return static_cast<input::Key>(i);
    return input::Key::None;
}
} // namespace
BindingCapture::BindingCapture(ImGuiContext *context) : context_(context)
{
    constexpr ImGuiContextHookType types[]{ImGuiContextHookType_NewFramePre,
                                           ImGuiContextHookType_NewFramePost,
                                           ImGuiContextHookType_EndFramePost, ImGuiContextHookType_Shutdown};
    for (std::size_t i = 0; i < hooks_.size(); ++i)
    {
        ImGuiContextHook hook;
        hook.Type = types[i];
        hook.UserData = this;
        hook.Callback = Hook;
        hooks_[i] = ImGui::AddContextHook(context_, &hook);
    }
}
BindingCapture::~BindingCapture()
{
    Release(owner_);
    if (context_)
        for (auto hook : hooks_)
            ImGui::RemoveContextHook(context_, hook);
}
bool BindingCapture::Active() const
{
    return result_.phase != detail::BindingPhase::Idle;
}
void BindingCapture::Hook(ImGuiContext *, ImGuiContextHook *hook)
{
    auto &self = *static_cast<BindingCapture *>(hook->UserData);
    switch (hook->Type)
    {
    case ImGuiContextHookType_NewFramePre:
        self.Lock();
        break;
    case ImGuiContextHookType_NewFramePost:
        self.Begin();
        break;
    case ImGuiContextHookType_EndFramePost:
        self.End();
        break;
    case ImGuiContextHookType_Shutdown:
        self.context_ = nullptr;
        break;
    default:
        break;
    }
}
void BindingCapture::Lock()
{
    if (!id_ || (!Active() && !drain_))
        return;
    // Install before native navigation consumes this frame's events, including Escape and Tab.
    for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; ++key)
        ImGui::SetKeyOwner(static_cast<ImGuiKey>(key), id_, ImGuiInputFlags_LockUntilRelease);
    if (Active() && GImGui->ActiveId == id_)
    {
        ImGui::KeepAliveID(id_);
        ImGui::SetActiveIdUsingAllKeyboardKeys();
    }
    ImGui::SetNextFrameWantCaptureKeyboard(true);
    ImGui::SetNextFrameWantCaptureMouse(true);
}
void BindingCapture::Snapshot()
{
    for (std::size_t i = 1; i < state_.keys.size(); ++i)
        state_.keys[i] = ImGui::GetKeyData(NativeKey(static_cast<input::Key>(i)))->Down;
    for (std::size_t i = 0; i < state_.mouse.size(); ++i)
        state_.mouse[i] = ImGui::GetIO().MouseDown[i];
}
void BindingCapture::Finish(bool submitted)
{
    result_.phase = detail::BindingPhase::Idle;
    result_.submitted = submitted;
    result_.cancelled = !submitted;
    if (!submitted)
        result_.candidate.reset();
    drain_ = blockedThisFrame_ = true;
    singleModifier_.reset();
    if (GImGui->ActiveId == id_)
        ImGui::ClearActiveID();
}
void BindingCapture::Press(input::Binding binding)
{
    const bool keyboard = std::holds_alternative<input::Key>(binding.trigger);
    if ((keyboard && !policy_.keyboard) || (!keyboard && !policy_.mouse) ||
        (binding.modifiers != input::Modifiers::None && !policy_.modifiers) ||
        (keyboard && input::Modifier(std::get<input::Key>(binding.trigger)) != input::Modifiers::None &&
         !policy_.modifierOnly))
    {
        result_.rejected = true;
        result_.phase = detail::BindingPhase::Arming;
        singleModifier_.reset();
        return;
    }
    result_.rejected = false;
    result_.candidate = binding;
    result_.phase = detail::BindingPhase::WaitingRelease;
}
void BindingCapture::Begin()
{
    Lock(); // Native input advancement clears per-frame locks; keep release edges owned as well.
    result_.started = result_.submitted = result_.cancelled = result_.cleared = false;
    blockedThisFrame_ = Active() || drain_;
    // Only replay events already processed by this native frame. This preserves trickle ordering.
    if (Active() && result_.phase == detail::BindingPhase::Arming && !state_.AnyDown())
        result_.phase = detail::BindingPhase::Listening;
    ImVec2 pointer = ImGui::GetIO().MousePos;
    for (const auto &event : GImGui->InputEventsTrail)
    {
        if (event.Type == ImGuiInputEventType_MousePos)
            pointer = {event.MousePos.PosX, event.MousePos.PosY};
        if (event.Type == ImGuiInputEventType_Focus)
        {
            state_.focused = event.AppFocused.Focused;
            if (!state_.focused)
            {
                state_.keys.fill(false);
                state_.mouse.fill(false);
                if (Active())
                    Finish(false);
            }
        }
        input::Key key = input::Key::None;
        bool down = false, buttonEvent = false, keyEvent = false;
        int button = -1;
        if (event.Type == ImGuiInputEventType_Key)
        {
            key = LogicalKey(event.Key.Key);
            down = event.Key.Down;
            keyEvent = key != input::Key::None && key < input::Key::ModCtrl;
            if (key != input::Key::None)
                state_.keys[static_cast<std::size_t>(key)] = down;
            else if (Active() && down && event.Key.Key >= ImGuiKey_Keyboard_BEGIN &&
                     event.Key.Key < ImGuiKey_Keyboard_END)
            {
                result_.rejected = true;
                result_.candidate.reset();
                singleModifier_.reset();
                result_.phase = detail::BindingPhase::Arming;
            }
        }
        if (event.Type == ImGuiInputEventType_MouseButton)
        {
            button = event.MouseButton.Button;
            down = event.MouseButton.Down;
            buttonEvent = button >= 0 && button < 5;
            if (buttonEvent)
                state_.mouse[static_cast<std::size_t>(button)] = down;
        }
        if (!Active())
            continue;
        if (keyEvent && down && key == input::Key::Escape)
        {
            Finish(false);
            continue;
        }
        if (buttonEvent && down && (!mainRect_.Contains(pointer) || actionRect_.Contains(pointer)))
        {
            Finish(false);
            continue;
        }
        if (result_.phase == detail::BindingPhase::Arming)
        {
            if (!state_.AnyDown())
                result_.phase = detail::BindingPhase::Listening;
            continue;
        }
        if (result_.phase == detail::BindingPhase::Listening && keyEvent)
        {
            const auto modifier = input::Modifier(key);
            if (modifier != input::Modifiers::None)
            {
                if (down)
                {
                    if (singleModifier_)
                        complexModifiers_ = true;
                    else
                        singleModifier_ = key;
                    result_.candidate = input::Binding{key};
                }
            }
            else if (down)
                Press({key, state_.HeldModifiers()});
        }
        else if (result_.phase == detail::BindingPhase::Listening && buttonEvent && down)
            Press({static_cast<input::MouseButton>(button), state_.HeldModifiers()});
        if (result_.phase == detail::BindingPhase::Listening && singleModifier_ && !state_.AnyDown())
        {
            if (!complexModifiers_)
                Press({*singleModifier_, input::Modifiers::None});
            else
                result_.rejected = true;
            singleModifier_.reset();
            complexModifiers_ = false;
        }
        // A quick down/up in a single processed frame must still submit exactly once.
        if (Active() && result_.phase == detail::BindingPhase::WaitingRelease && !state_.AnyDown())
            Finish(true);
    }
    Snapshot();
    if (ImGui::GetIO().AppFocusLost)
    {
        state_.focused = false;
        if (Active())
            Finish(false);
    }
    if (Active())
    {
        auto *window = ImGui::FindWindowByID(window_);
        auto *modal = ImGui::GetTopMostPopupModal();
        if (!window || GImGui->ActiveId != id_ ||
            (modal && !ImGui::IsWindowWithinBeginStackOf(window, modal)))
            Finish(false);
    }
    if (drain_ && !state_.AnyDown())
        drain_ = false;
}
void BindingCapture::End()
{
    if (Active())
    {
        auto *window = ImGui::FindWindowByID(window_);
        auto *modal = ImGui::GetTopMostPopupModal();
        if (submittedFrame_ != ImGui::GetFrameCount() || GImGui->ActiveId != id_ ||
            (modal && (!window || !ImGui::IsWindowWithinBeginStackOf(window, modal))))
            Finish(false);
    }
}
void BindingCapture::SetHostFocus(bool focused)
{
    state_.focused = focused;
    if (!focused && Active())
        Finish(false);
}
input::State BindingCapture::State() const
{
    if (!context_ || context_ != ImGui::GetCurrentContext())
        throw std::logic_error("Input state belongs to a different Runtime");
    auto result = state_;
    result.textEditing = GImGui->InputTextState.ID != 0 && GImGui->InputTextState.ID == GImGui->ActiveId;
    result.bindingCapture = Active();
    result.bindingInputBlocked = Active() || drain_ || blockedThisFrame_;
    return result;
}
void BindingCapture::Release(const void *owner) noexcept
{
    if (!context_ || (owner && owner_ != owner))
        return;
    auto *previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(context_);
    if (Active())
        Finish(false);
    owner_ = nullptr;
    ImGui::SetCurrentContext(previous);
}
detail::BindingFieldResult BindingCapture::Field(const void *owner, const char *id, Vec2 size,
                                                 const detail::BindingFieldOptions &options)
{
    if (!context_ || context_ != ImGui::GetCurrentContext() || !context_->WithinFrameScope)
        throw std::logic_error("BindingField requires its Runtime frame");
    auto *window = ImGui::GetCurrentWindow();
    const auto item = window->GetID(id);
    const bool mine = owner_ == owner && id_ == item;
    const ImVec2 position = window->DC.CursorPos;
    const ImRect full(position, {position.x + size.x, position.y + size.y});
    const float actionWidth = std::clamp(options.actionWidth, 0.f, size.x);
    const ImRect main(full.Min, {full.Max.x - actionWidth, full.Max.y});
    const ImRect action({full.Max.x - actionWidth, full.Min.y}, full.Max);
    ImGui::ItemSize(full.GetSize(), ImGui::GetStyle().FramePadding.y);
    const bool registered = ImGui::ItemAdd(main, item);
    // ItemAdd deliberately keeps an active item alive outside clipping; recording must not persist there.
    const bool visible = registered && ImGui::IsItemVisible();
    const bool enabled = options.enabled && !options.readOnly &&
                         !(GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) && state_.focused;
    if (mine && (Active() || result_.submitted))
    {
        const bool samePolicy = policy_.keyboard == options.policy.keyboard &&
                                policy_.mouse == options.policy.mouse &&
                                policy_.modifiers == options.policy.modifiers &&
                                policy_.modifierOnly == options.policy.modifierOnly;
        if (!visible || !enabled || !samePolicy)
            Finish(false);
        else
        {
            submittedFrame_ = ImGui::GetFrameCount();
            mainRect_ = main;
            mainRect_.ClipWith(window->ClipRect);
            actionRect_ = action;
            ImGui::KeepAliveID(id_);
        }
    }
    bool hovered = false, held = false, pressed = false;
    bool focus = GImGui->NavId == item && GImGui->NavCursorVisible;
    if (visible && !Active())
        pressed = ImGui::ButtonBehavior(main, item, &hovered, &held) && enabled;
    else if (visible)
        hovered = main.Contains(ImGui::GetIO().MousePos);
    bool clear = false, actionHovered = false, actionHeld = false;
    if (actionWidth > 0)
    {
        const auto actionId = window->GetID("##binding-action");
        focus |= GImGui->NavId == actionId && GImGui->NavCursorVisible;
        const bool actionVisible = ImGui::ItemAdd(action, actionId);
        if (actionVisible && !Active() && !pressed)
            clear = ImGui::ButtonBehavior(action, actionId, &actionHovered, &actionHeld) && enabled &&
                    options.clearable && options.hasValue;
        else
            actionHovered = action.Contains(ImGui::GetIO().MousePos);
    }
    if (pressed && !Active() && (options.policy.keyboard || options.policy.mouse))
    {
        owner_ = owner;
        id_ = item;
        window_ = window->ID;
        submittedFrame_ = ImGui::GetFrameCount();
        mainRect_ = main;
        mainRect_.ClipWith(window->ClipRect);
        actionRect_ = action;
        policy_ = options.policy;
        result_ = {};
        result_.phase = detail::BindingPhase::Arming;
        result_.started = true;
        singleModifier_.reset();
        complexModifiers_ = false;
        drain_ = blockedThisFrame_ = true;
        Snapshot();
        ImGui::SetActiveID(id_, window);
        ImGui::SetActiveIdUsingAllKeyboardKeys();
        Lock();
    }
    if (clear)
    {
        owner_ = owner;
        id_ = item;
        result_ = {};
        result_.cleared = true;
        drain_ = blockedThisFrame_ = true;
        Lock();
    }
    auto result = owner_ == owner && id_ == item ? result_ : detail::BindingFieldResult{};
    result.hovered = hovered;
    result.held = held || actionHeld;
    result.focusVisible = focus && state_.focused;
    result.actionHovered = actionHovered;
    // Preserve the complete field's anchor for form sizing and caller tooltips.
    GImGui->LastItemData.Rect = full;
    return result;
}
} // namespace meldra::engine
