#include "../containers/ImGuiBridge.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Engine.h>
#include <meldra/overlays/FloatingContainer.h>
#include <stdexcept>
#include <unordered_map>

namespace meldra::overlays
{
namespace
{
namespace native = containers::detail;
geometry::Point Position(geometry::Rect anchor, geometry::Size size, geometry::Rect bounds, Side side,
                         Alignment alignment, float gap)
{
    const bool horizontal = side == Side::Left || side == Side::Right;
    const float before = horizontal ? anchor.x - bounds.x : anchor.y - bounds.y;
    const float after = horizontal ? bounds.x + bounds.width - anchor.x - anchor.width
                                   : bounds.y + bounds.height - anchor.y - anchor.height;
    const float required = (horizontal ? size.width : size.height) + gap;
    const bool negative = side == Side::Left || side == Side::Top;
    if ((negative ? before : after) < required && (negative ? after : before) > (negative ? before : after))
        side = horizontal ? (negative ? Side::Right : Side::Left) : (negative ? Side::Bottom : Side::Top);
    const auto aligned = [alignment](float origin, float length, float extent) {
        return origin + (alignment == Alignment::Center ? (length - extent) / 2
                         : alignment == Alignment::End  ? length - extent
                                                        : 0);
    };
    geometry::Point point;
    if (horizontal)
        point = {side == Side::Left ? anchor.x - gap - size.width : anchor.x + anchor.width + gap,
                 aligned(anchor.y, anchor.height, size.height)};
    else
        point = {aligned(anchor.x, anchor.width, size.width),
                 side == Side::Top ? anchor.y - gap - size.height : anchor.y + anchor.height + gap};
    return {std::clamp(point.x, bounds.x, bounds.x + std::max(0.f, bounds.width - size.width)),
            std::clamp(point.y, bounds.y, bounds.y + std::max(0.f, bounds.height - size.height))};
}
void Validate(const FloatingOptions &options, const Anchor &anchor)
{
    if (!std::isfinite(options.width) || options.width <= 0 || !std::isfinite(options.maxHeight) ||
        options.maxHeight <= 0 || !std::isfinite(options.gap) || options.gap < 0 ||
        !std::isfinite(options.boundaryPadding) || options.boundaryPadding < 0 || options.side < Side::Top ||
        options.side > Side::Left || options.alignment < Alignment::Start ||
        options.alignment > Alignment::End)
        throw std::invalid_argument("Invalid floating container dimensions or placement");
    for (auto rect : {anchor.rectScreen, anchor.workAreaScreen})
        if (!std::isfinite(rect.x) || !std::isfinite(rect.y) || !std::isfinite(rect.width) ||
            !std::isfinite(rect.height) || rect.width < 0 || rect.height < 0)
            throw std::invalid_argument("Invalid floating anchor geometry");
}
} // namespace

struct FloatingRuntime::Impl
{
    native::HookRegistration hooks;
    std::unordered_map<ImGuiID, int> submissions;
    Impl()
    {
        if (!ImGui::GetCurrentContext())
            throw std::logic_error("Create the host ImGui context before FloatingRuntime");
        hooks.user = this;
        hooks.callback = [](void *user, bool endFrame) { static_cast<Impl *>(user)->OnFrame(endFrame); };
        native::InstallHooks(hooks);
    }
    ~Impl()
    {
        if (hooks.owner)
        {
            auto *previous = ImGui::GetCurrentContext();
            ImGui::SetCurrentContext(hooks.owner);
            for (const auto &[id, frame] : submissions)
                native::CloseOwnedPopup(id);
            ImGui::SetCurrentContext(previous);
        }
        native::RemoveHooks(hooks);
    }
    void Check() const
    {
        if (!hooks.owner || hooks.owner != ImGui::GetCurrentContext() || !native::InFrame())
            throw std::logic_error("FloatingRuntime requires its owner context inside an ImGui frame");
    }
    void OnFrame(bool endFrame)
    {
        const int frame = ImGui::GetFrameCount();
        std::erase_if(submissions, [frame, endFrame](const auto &entry) {
            if ((endFrame && entry.second != frame) || ImGui::GetIO().AppFocusLost)
                native::CloseOwnedPopup(entry.first);
            return !native::PopupOpen(entry.first, true);
        });
    }
};
FloatingRuntime::FloatingRuntime(Runtime &runtime)
{
    meldra::detail::RuntimeAccess::Activate(runtime);
    impl_ = std::make_unique<Impl>();
}
FloatingRuntime::~FloatingRuntime() = default;

Anchor CaptureAnchor()
{
    if (!native::InFrame())
        throw std::logic_error("CaptureAnchor requires an ImGui frame");
    const auto min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
    const auto *viewport = ImGui::GetWindowViewport();
    return {{min.x, min.y, std::max(0.f, max.x - min.x), std::max(0.f, max.y - min.y)},
            {viewport->WorkPos.x, viewport->WorkPos.y, viewport->WorkSize.x, viewport->WorkSize.y},
            viewport->ID,
            native::LastItemVisible(),
            native::LastItemEnabled()};
}

FloatingContainer::FloatingContainer(FloatingRuntime &runtime, const char *id, const Anchor &anchor,
                                     bool activate, const display::ScaleContext &scale,
                                     const FloatingOptions &options)
{
    runtime.impl_->Check();
    if (!id || !*id)
        throw std::invalid_argument("Floating container needs a stable ID");
    Validate(options, anchor);
    ImGui::PushID(&runtime);
    id_ = ImGui::GetID(id);
    ImGui::PopID();
    const int frame = ImGui::GetFrameCount();
    auto [entry, inserted] = runtime.impl_->submissions.try_emplace(id_, frame);
    if (!inserted && entry->second == frame)
        throw std::logic_error("A floating container ID can be submitted only once per frame");
    entry->second = frame;
    if (!anchor.visible || !anchor.enabled || ImGui::GetIO().AppFocusLost)
    {
        Close();
        return;
    }
    if (activate)
    {
        if (native::PopupOpen(id_, false))
            Close();
        else
            ImGui::OpenPopup(id_);
    }
    if (!native::PopupOpen(id_, false))
        return;

    const float inset = std::min(scale.Px(options.boundaryPadding),
                                 std::min(anchor.workAreaScreen.width, anchor.workAreaScreen.height) / 2);
    const geometry::Rect bounds{anchor.workAreaScreen.x + inset, anchor.workAreaScreen.y + inset,
                                anchor.workAreaScreen.width - inset * 2,
                                anchor.workAreaScreen.height - inset * 2};
    if (bounds.width <= 0 || bounds.height <= 0)
    {
        Close();
        return;
    }
    const float width = std::min(scale.Px(options.width), bounds.width);
    const float height = std::min(scale.Px(options.maxHeight), bounds.height);
    ImGui::SetNextWindowSizeConstraints({width, 0}, {width, height});
    const auto expected = native::PopupAutoFitSize(id_, {width, height});
    const auto position =
        Position(anchor.rectScreen, expected, bounds, options.side, options.alignment, scale.Px(options.gap));
    ImGui::SetNextWindowViewport(anchor.viewport);
    ImGui::SetNextWindowPos({position.x, position.y});
    // Decoration is suppressed by NoBackground; caller content/padding remains untouched.
    begun_ = native::BeginFloatingPopup(id_);
}
FloatingContainer::~FloatingContainer()
{
    if (begun_)
        ImGui::EndPopup();
}
void FloatingContainer::Close()
{
    native::CloseOwnedPopup(id_);
}
bool FloatingContainer::IsOpen() const
{
    return native::PopupOpen(id_, true);
}
} // namespace meldra::overlays
