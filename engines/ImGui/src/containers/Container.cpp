#include "ImGuiBridge.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <meldra/detail/Engine.h>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace meldra::containers
{
namespace
{
bool Same(geometry::Point a, geometry::Point b)
{
    return std::abs(a.x - b.x) < 0.01f && std::abs(a.y - b.y) < 0.01f;
}
bool Same(const Surface &a, const Surface &b)
{
    return Same(a.toScreen.origin, b.toScreen.origin) && a.toScreen.scale == b.toScreen.scale &&
           a.available.x == b.available.x && a.available.y == b.available.y &&
           a.available.width == b.available.width && a.available.height == b.available.height;
}
// Suppress native shell decoration only while Begin submits it. Content and scrollbar styles
// remain caller-owned. Native resize hit targets remain active despite invisible decorations.
struct DecorationScope
{
    DecorationScope(const DecorationScope &) = delete;
    DecorationScope &operator=(const DecorationScope &) = delete;
    DecorationScope()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.f);
        for (auto color : {ImGuiCol_ResizeGrip, ImGuiCol_ResizeGripHovered, ImGuiCol_ResizeGripActive,
                           ImGuiCol_SeparatorHovered, ImGuiCol_SeparatorActive})
            ImGui::PushStyleColor(color, ImVec4(0, 0, 0, 0));
    }
    ~DecorationScope()
    {
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar(4);
    }
};
} // namespace
Surface Surface::FromDisplay(const display::DisplayMetrics &metrics, Vec2 viewportOrigin)
{
    const display::ScaleContext scale(metrics.dpi);
    Surface result{{0, 0, scale.Lu(metrics.clientSizePx.x), scale.Lu(metrics.clientSizePx.y)},
                   {{viewportOrigin.x, viewportOrigin.y}, scale.Factor()}};
    geometry::Fit({}, {result.available.width, result.available.height});
    result.toScreen.ToScreen(geometry::Point{});
    return result;
}

struct ContainerRuntime::Impl
{
    struct Record
    {
        ContainerSnapshot snapshot;
        Surface surface;
        geometry::Point position;
        int frame = -1;
        bool movable = false;
    };
    enum class DragPhase
    {
        Idle,
        Pressed,
        Dragging
    };
    struct Capture
    {
        ContainerId target = 0, source = 0;
        DragPhase phase = DragPhase::Idle;
    } capture;

    Runtime *runtime;
    detail::HookRegistration hooks;
    std::unordered_map<ContainerId, Record> records;
    std::vector<ContainerId> stack;
    std::vector<ContainerEvent> events;

    explicit Impl(Runtime &owner) : runtime(&owner)
    {
        if (!ImGui::GetCurrentContext())
            throw std::logic_error("Create the host ImGui context before ContainerRuntime");
        hooks.user = this;
        hooks.callback = [](void *user, bool endFrame) { static_cast<Impl *>(user)->OnFrame(endFrame); };
        detail::InstallHooks(hooks);
    }
    ~Impl()
    {
        assert(stack.empty());
        if (hooks.owner)
        {
            auto *previous = ImGui::GetCurrentContext();
            ImGui::SetCurrentContext(hooks.owner);
            if (capture.target)
                detail::CancelNativeMove(capture.target);
            for (const auto &[id, record] : records)
            {
                detail::CancelNativeResize(id);
                detail::CancelNativeScroll(id);
            }
            ImGui::SetCurrentContext(previous);
        }
        detail::RemoveHooks(hooks);
    }
    void Check() const
    {
        if (!hooks.owner || hooks.owner != ImGui::GetCurrentContext() || !detail::InFrame())
            throw std::logic_error("ContainerRuntime requires its owner context inside an ImGui frame");
    }
    void Emit(EventType type, geometry::Point position, geometry::Point delta = {},
              CancelReason reason = CancelReason::None)
    {
        events.push_back({type, capture.target, capture.source, position, delta, reason});
    }
    void Cancel(CancelReason reason)
    {
        if (!capture.target)
            return;
        const auto it = records.find(capture.target);
        Emit(EventType::DragCancelled, it == records.end() ? geometry::Point{} : it->second.position, {},
             reason);
        detail::CancelNativeMove(capture.target);
        capture = {};
    }
    void OnFrame(bool endFrame)
    {
        if (!endFrame)
        {
            events.clear();
            if (ImGui::GetIO().AppFocusLost)
            {
                Cancel(CancelReason::FocusLost);
                for (const auto &[id, record] : records)
                {
                    detail::CancelNativeResize(id);
                    detail::CancelNativeScroll(id);
                }
            }
            detail::RouteNativeScrollWheel();
            return;
        }
        assert(stack.empty());
        const int frame = ImGui::GetFrameCount();
        auto native = detail::MovingWindow();
        if (capture.target)
        {
            const auto &root = records.at(capture.target);
            const auto source = records.find(capture.source);
            if (root.frame != frame || (source != records.end() && source->second.frame != frame))
                Cancel(CancelReason::Disappeared);
            else if (native.root != capture.target)
            {
                if (!ImGui::GetIO().MouseDown[0])
                {
                    if (capture.phase == DragPhase::Dragging)
                        Emit(EventType::DragEnded, root.position);
                    capture = {};
                }
                else
                    Cancel(CancelReason::Interrupted);
            }
        }
        native = detail::MovingWindow();
        if (!capture.target && native.root)
        {
            auto it = records.find(native.root);
            if (it != records.end() && it->second.frame == frame && it->second.movable)
                capture = {native.root, native.source, DragPhase::Pressed};
        }
        for (const auto &[id, record] : records)
        {
            detail::EndNativeScrollFrame(id);
            if (record.frame != frame)
            {
                detail::CancelNativeResize(id);
                detail::CancelNativeScroll(id);
            }
        }
        // IDs, not pointers, connect snapshots. Keep recently omitted nodes for cancellation routing.
        std::erase_if(records, [frame, this](const auto &entry) {
            return entry.first != capture.target && frame - entry.second.frame > 120;
        });
    }
    void Push(ContainerSnapshot snapshot, const Surface &surface, geometry::Point position, bool movable)
    {
        auto &record = records[snapshot.id];
        if (record.frame == ImGui::GetFrameCount())
            throw std::logic_error("A container ID can be submitted only once per frame");
        record = {snapshot, surface, position, ImGui::GetFrameCount(), movable};
        stack.push_back(snapshot.id);
    }
};

ContainerRuntime::ContainerRuntime(Runtime &runtime)
{
    meldra::detail::RuntimeAccess::Activate(runtime);
    impl_ = std::make_unique<Impl>(runtime);
}
ContainerRuntime::~ContainerRuntime() = default;
Runtime &ContainerRuntime::Owner() const
{
    return *impl_->runtime;
}
std::span<const ContainerEvent> ContainerRuntime::Events() const
{
    return impl_->events;
}
bool ContainerRuntime::IsDragging(ContainerId target) const
{
    return impl_->capture.target == target && impl_->capture.phase == Impl::DragPhase::Dragging;
}
bool ContainerRuntime::IsResizing(ContainerId target) const
{
    if (!impl_->hooks.owner || impl_->hooks.owner != ImGui::GetCurrentContext())
        return false;
    return impl_->records.contains(target) && detail::IsNativeResizing(target);
}
void ContainerRuntime::Dispatch(const ContainerEvent &event, const EventHandler &handler) const
{
    if (!handler)
        throw std::invalid_argument("Container event handler is empty");
    std::vector<ContainerId> route;
    for (auto id = event.target; id;)
    {
        auto it = impl_->records.find(id);
        if (it == impl_->records.end())
            break;
        route.push_back(id);
        id = it->second.snapshot.parent;
        if (route.size() > impl_->records.size())
            throw std::logic_error("Container parent cycle");
    }
    const ContainerEvent copy = event;
    for (auto receiver : route)
        if (handler(receiver, copy) == EventReply::Stop)
            break;
}
ContainerSnapshot ContainerRuntime::BeginWindow(const char *id, Placement &placement, const WindowSpec &spec,
                                                const Surface &surface)
{
    impl_->Check();
    if (!id || !*id || !impl_->stack.empty())
        throw std::invalid_argument("A root container needs a stable ID and no active container scope");
    const geometry::Size available{surface.available.width, surface.available.height};
    geometry::Fit(spec.minimum, spec.maximum);
    geometry::Fit(spec.preferred, available);
    if (spec.minimum.width > spec.maximum.width || spec.minimum.height > spec.maximum.height ||
        spec.minimum.width <= 0 || spec.minimum.height <= 0)
        throw std::invalid_argument("Container minimum must be positive and no greater than maximum");
    const auto maximum = geometry::Fit(spec.maximum, available);
    const auto minimum = geometry::Fit(spec.minimum, maximum);
    auto size = !placement.initialized || placement.size.width == 0 || placement.size.height == 0
                    ? spec.preferred
                    : placement.size;
    geometry::Fit(size, size);
    size = {std::clamp(size.width, minimum.width, maximum.width),
            std::clamp(size.height, minimum.height, maximum.height)};
    if (size.width <= 0 || size.height <= 0)
        return {};
    const auto scale = surface.toScreen.scale;
    surface.toScreen.ToScreen(geometry::Point{});
    // Root identity is independent of the caller's ID stack. The bridge isolates native hashing.
    const ContainerId rootId = detail::WindowId(id);
    auto previous = impl_->records.find(rootId);
    if (previous != impl_->records.end() && previous->second.frame == ImGui::GetFrameCount())
        throw std::logic_error("A container ID can be submitted only once per frame");
    if (detail::IsNativeResizing(rootId) &&
        (!spec.resizable || ImGui::GetIO().AppFocusLost || previous == impl_->records.end() ||
         !Same(previous->second.surface, surface) || !placement.initialized ||
         !Same(placement.position, previous->second.position) ||
         !Same(geometry::Point{placement.size.width, placement.size.height},
               {previous->second.snapshot.geometry.size.width,
                previous->second.snapshot.geometry.size.height})))
        detail::CancelNativeResize(rootId);
    if (impl_->capture.target == rootId)
    {
        if (!spec.movable)
            impl_->Cancel(CancelReason::Disabled);
        else if (previous == impl_->records.end() || !Same(previous->second.surface, surface))
            impl_->Cancel(CancelReason::DisplayChanged);
        else if (!placement.initialized || !Same(placement.position, previous->second.position))
            impl_->Cancel(CancelReason::PlacementChanged);
    }
    if (!placement.initialized)
    {
        placement.position = geometry::Center(size, surface.available);
        placement.initialized = true;
    }
    if (impl_->capture.target == rootId && detail::MovingWindow().root == rootId)
    {
        geometry::Point nativePosition;
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left) && detail::WindowPosition(rootId, nativePosition))
        {
            if (impl_->capture.phase == Impl::DragPhase::Pressed)
            {
                impl_->capture.phase = Impl::DragPhase::Dragging;
                impl_->Emit(EventType::DragStarted, placement.position);
            }
            placement.position = surface.toScreen.ToLocal(nativePosition);
        }
    }
    placement.position = geometry::Constrain(placement.position, size, surface.available);
    const auto position = surface.toScreen.ToScreen(placement.position);
    ImGui::SetNextWindowPos({position.x, position.y});
    ImGui::SetNextWindowSize({size.width * scale, size.height * scale});
    struct ResizeBounds
    {
        ContainerId id;
        geometry::Rect screen;
    } bounds{rootId, surface.toScreen.ToScreen(surface.available)};
    ImGui::SetNextWindowSizeConstraints(
        {minimum.width * scale, minimum.height * scale}, {maximum.width * scale, maximum.height * scale},
        [](ImGuiSizeCallbackData *data) {
            const auto &bounds = *static_cast<const ResizeBounds *>(data->UserData);
            detail::BoundNativeResize(bounds.id, *data, bounds.screen);
        },
        &bounds);
    ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID);
    auto flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground |
                 ImGuiWindowFlags_NoCollapse;
    if (!spec.scrollWithWheel)
        flags |= ImGuiWindowFlags_NoScrollWithMouse;
    if (!spec.resizable)
        flags |= ImGuiWindowFlags_NoResize;
    if (!spec.movable)
        flags |= ImGuiWindowFlags_NoMove;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));
    const bool visible = [&] {
        DecorationScope decoration;
        return ImGui::Begin(id, nullptr, flags);
    }();
    ImGui::PopStyleVar();
    detail::AllowBackgroundMove(spec.movable);
    auto snapshot = detail::Snapshot(0, 0, scale, visible);
    // ImGui rounds positions. Persist the actual result to avoid drift on non-integral DPI scales.
    placement.position = surface.toScreen.ToLocal(snapshot.geometry.localToScreen.origin);
    placement.size = snapshot.geometry.size;
    snapshot.geometry.visibleScreen =
        geometry::Intersect(snapshot.geometry.visibleScreen, surface.toScreen.ToScreen(surface.available));
    if (impl_->capture.target == rootId && previous != impl_->records.end() &&
        !Same(placement.position, previous->second.position))
        impl_->Emit(EventType::DragMoved, placement.position,
                    {placement.position.x - previous->second.position.x,
                     placement.position.y - previous->second.position.y});
    try
    {
        impl_->Push(snapshot, surface, placement.position, spec.movable);
    }
    catch (...)
    {
        ImGui::End();
        throw;
    }
    return snapshot;
}
geometry::Size MeasureChildSize(geometry::Size allocated, const display::ScaleContext &scale)
{
    geometry::Fit(allocated, allocated);
    const auto extent = [&](float value) {
        const float pixels = scale.Px(value);
        if (!std::isfinite(pixels))
            throw std::invalid_argument("Child allocation overflows display scale");
        return value == 0 ? 0.f : scale.Lu(std::max(4.f, std::floor(pixels)));
    };
    return {extent(allocated.width), extent(allocated.height)};
}
ContainerSnapshot ContainerRuntime::BeginChild(const char *id, geometry::Size size, ChildOptions options,
                                               const display::ScaleContext *externalScale)
{
    impl_->Check();
    if (!id || !*id || (impl_->stack.empty() && !externalScale))
        throw std::invalid_argument("A child container needs a stable ID and a parent scope");
    geometry::Fit(size, size);
    const auto parentId = impl_->stack.empty() ? 0 : impl_->stack.back();
    const auto parent = [&] {
        if (parentId)
            return impl_->records.at(parentId);
        // Import only host content geometry. No host window state, move ownership or lifecycle is adopted.
        const float scale = externalScale->Factor();
        const auto min = ImGui::GetWindowDrawList()->GetClipRectMin();
        const auto max = ImGui::GetWindowDrawList()->GetClipRectMax();
        Impl::Record record;
        record.snapshot.geometry.localToScreen.scale = scale;
        record.snapshot.geometry.visibleScreen = {min.x, min.y, std::max(0.f, max.x - min.x),
                                                  std::max(0.f, max.y - min.y)};
        record.surface = {{0, 0, record.snapshot.geometry.visibleScreen.width / scale,
                           record.snapshot.geometry.visibleScreen.height / scale},
                          {{min.x, min.y}, scale}};
        return record;
    }();
    const float scale = parent.snapshot.geometry.localToScreen.scale;
    if (externalScale && externalScale->Factor() != scale)
        throw std::invalid_argument("Child scale must match its registered parent");
    const auto childFlags = options.padding ? ImGuiChildFlags_AlwaysUseWindowPadding : ImGuiChildFlags_None;
    const auto windowFlags = (options.horizontalScroll ? ImGuiWindowFlags_HorizontalScrollbar : 0) |
                             (options.showNativeScrollbar ? 0 : ImGuiWindowFlags_NoScrollbar) |
                             (options.scrollWithWheel ? 0 : ImGuiWindowFlags_NoScrollWithMouse);
    detail::PrepareNativeScrollAreaScale(id, scale);
    const bool visible = [&] {
        DecorationScope decoration;
        return ImGui::BeginChild(id, {size.width * scale, size.height * scale}, childFlags,
                                 windowFlags | ImGuiWindowFlags_NoBackground);
    }();
    auto snapshot = detail::Snapshot(parentId, parent.snapshot.root, scale, visible);
    snapshot.geometry.visibleScreen =
        geometry::Intersect(parent.snapshot.geometry.visibleScreen, snapshot.geometry.visibleScreen);
    try
    {
        impl_->Push(snapshot, parent.surface, parent.position, false);
    }
    catch (...)
    {
        ImGui::EndChild();
        throw;
    }
    return snapshot;
}
void ContainerRuntime::EndWindow(ContainerId id)
{
    if (!id)
        return;
    assert(!impl_->stack.empty() && impl_->stack.back() == id);
    impl_->stack.pop_back();
    ImGui::End();
}
void ContainerRuntime::EndChild([[maybe_unused]] ContainerId id)
{
    assert(!impl_->stack.empty() && impl_->stack.back() == id);
    impl_->stack.pop_back();
    ImGui::EndChild();
}
WindowContainer::WindowContainer(ContainerRuntime &runtime, const char *id, Placement &placement,
                                 const WindowSpec &spec, const Surface &surface)
    : runtime_(runtime), snapshot_(runtime.BeginWindow(id, placement, spec, surface))
{
}
WindowContainer::~WindowContainer()
{
    runtime_.EndWindow(snapshot_.id);
}
ChildContainer::ChildContainer(ContainerRuntime &runtime, const char *id, geometry::Size size,
                               ChildOptions options)
    : runtime_(runtime), snapshot_(runtime.BeginChild(id, size, options))
{
}
ChildContainer::~ChildContainer()
{
    runtime_.EndChild(snapshot_.id);
}
ChildContainer::ChildContainer(ContainerRuntime &runtime, const char *id, geometry::Size size,
                               const display::ScaleContext &externalScale, ChildOptions options)
    : runtime_(runtime), snapshot_(runtime.BeginChild(id, size, options, &externalScale))
{
}
} // namespace meldra::containers
