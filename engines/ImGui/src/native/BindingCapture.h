#pragma once
#include <imgui_internal.h>
#include <meldra/detail/BindingCapture.h>

namespace meldra::engine
{
// One session per Runtime. Native active-item and key ownership arbitrate all UI consumers.
class BindingCapture
{
  public:
    explicit BindingCapture(ImGuiContext *context);
    ~BindingCapture();
    BindingCapture(const BindingCapture &) = delete;
    BindingCapture &operator=(const BindingCapture &) = delete;
    detail::BindingFieldResult Field(const void *owner, const char *id, Vec2 size,
                                     const detail::BindingFieldOptions &options);
    void Release(const void *owner) noexcept;
    input::State State() const;
    void SetHostFocus(bool focused);

  private:
    static void Hook(ImGuiContext *, ImGuiContextHook *);
    void Begin();
    void End();
    void Lock();
    void Finish(bool submitted);
    void Press(input::Binding binding);
    void Snapshot();
    bool Active() const;
    ImGuiContext *context_;
    std::array<ImGuiID, 4> hooks_{};
    const void *owner_ = nullptr;
    ImGuiID id_ = 0, window_ = 0;
    int submittedFrame_ = -1;
    ImRect mainRect_, actionRect_;
    detail::BindingPolicy policy_;
    detail::BindingFieldResult result_;
    input::State state_;
    std::optional<input::Key> singleModifier_;
    bool complexModifiers_ = false;
    bool drain_ = false, blockedThisFrame_ = false;
};
} // namespace meldra::engine
