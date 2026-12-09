#include "../containers/ImGuiBridge.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Engine.h>
#include <meldra/overlays/DialogContainer.h>
#include <stdexcept>
#include <unordered_map>
namespace meldra::overlays
{
namespace native = containers::detail;
struct DialogRuntime::Impl
{
    struct Entry
    {
        int frame = -1;
        ImGuiID window = 0;
        bool opened = false;
        float scale = 0;
        geometry::Rect bounds{};
        geometry::Point position{};
    };
    native::HookRegistration hooks;
    std::unordered_map<ImGuiID, Entry> entries;
    Impl()
    {
        if (!ImGui::GetCurrentContext())
            throw std::logic_error("DialogRuntime needs an ImGui context");
        hooks.user = this;
        hooks.callback = [](void *user, bool endFrame) {
            auto &self = *static_cast<Impl *>(user);
            if (!endFrame)
                return;
            const int frame = ImGui::GetFrameCount();
            for (auto &[id, e] : self.entries)
            {
                if (e.frame != frame)
                    native::CloseOwnedPopup(id);
                if (e.frame != frame || ImGui::GetIO().AppFocusLost)
                    native::CancelNativeMove(e.window);
            }
            std::erase_if(self.entries, [frame](const auto &p) { return frame - p.second.frame > 300; });
        };
        native::InstallHooks(hooks);
    }
    ~Impl()
    {
        if (hooks.owner)
        {
            auto *previous = ImGui::GetCurrentContext();
            ImGui::SetCurrentContext(hooks.owner);
            for (auto &[id, e] : entries)
            {
                native::CloseOwnedPopup(id);
                native::CancelNativeMove(e.window);
            }
            ImGui::SetCurrentContext(previous);
        }
        native::RemoveHooks(hooks);
    }
};
DialogRuntime::DialogRuntime(Runtime &runtime)
{
    meldra::detail::RuntimeAccess::Activate(runtime);
    impl_ = std::make_unique<Impl>();
}
DialogRuntime::~DialogRuntime() = default;
DialogContainer::DialogContainer(DialogRuntime &runtime, const char *id, bool &open,
                                 containers::Placement &placement, geometry::Rect bounds,
                                 const display::ScaleContext &scale, const DialogOptions &options)
    : runtime_(&runtime), open_(&open)
{
    auto &impl = *runtime.impl_;
    if (impl.hooks.owner != ImGui::GetCurrentContext() || !native::InFrame())
        throw std::logic_error("Dialog requires its owner context inside an ImGui frame");
    if (!id || !*id)
        throw std::invalid_argument("Dialog needs a stable ID");
    for (float v : {bounds.x, bounds.y, bounds.width, bounds.height, options.size.width, options.size.height})
        if (!std::isfinite(v))
            throw std::invalid_argument("Invalid dialog geometry");
    if (bounds.width < 0 || bounds.height < 0 || options.size.width <= 0 || options.size.height <= 0 ||
        options.size.width > 100000 || options.size.height > 100000)
        throw std::invalid_argument("Invalid dialog dimensions");
    ImGui::PushID(&runtime);
    id_ = ImGui::GetID(id);
    ImGui::PopID();
    auto &entry = impl.entries[id_];
    if (entry.frame == ImGui::GetFrameCount())
        throw std::logic_error("Submit each dialog ID once per frame");
    entry.frame = ImGui::GetFrameCount();
    if (!open || bounds.width <= 0 || bounds.height <= 0)
    {
        Close();
        return;
    }
    if (entry.opened && !native::PopupOpen(id_, true))
    {
        Close();
        return;
    }
    const float factor = scale.Factor();
    const geometry::Size size{std::min(options.size.width, bounds.width / factor),
                              std::min(options.size.height, bounds.height / factor)};
    if (!entry.opened)
    {
        placement.Reset();
        placement.position = {(bounds.width / factor - size.width) / 2,
                              (bounds.height / factor - size.height) / 2};
        placement.initialized = true;
        ImGui::OpenPopup(id_);
        entry.opened = true;
    }
    const bool surfaceChanged = entry.scale != factor || entry.bounds.x != bounds.x ||
                                entry.bounds.y != bounds.y || entry.bounds.width != bounds.width ||
                                entry.bounds.height != bounds.height;
    const bool positionChanged =
        entry.position.x != placement.position.x || entry.position.y != placement.position.y;
    if (!options.movable || ImGui::GetIO().AppFocusLost || surfaceChanged || positionChanged)
        native::CancelNativeMove(entry.window);
    if (options.movable && !surfaceChanged && !positionChanged && native::MovingWindow().root == entry.window)
    {
        geometry::Point position;
        if (native::WindowPosition(entry.window, position))
            placement.position = {(position.x - bounds.x) / factor, (position.y - bounds.y) / factor};
    }
    for (float v : {placement.position.x, placement.position.y})
        if (!std::isfinite(v))
            throw std::invalid_argument("Invalid dialog placement");
    placement.position =
        geometry::Constrain(placement.position, size, {0, 0, bounds.width / factor, bounds.height / factor});
    ImGui::SetNextWindowViewport(ImGui::GetWindowViewport()->ID);
    ImGui::SetNextWindowPos(
        {bounds.x + scale.Px(placement.position.x), bounds.y + scale.Px(placement.position.y)});
    ImGui::SetNextWindowSize(scale.Px(size.width, size.height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4{0, 0, 0, 0});
    begun_ = native::BeginDialogPopup(id_, options.movable);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    if (begun_)
    {
        native::AllowBackgroundMove(options.movable);
        snapshot_ = native::Snapshot(0, 0, factor, true);
        entry.window = snapshot_.id;
        const auto origin = snapshot_.geometry.localToScreen.origin;
        placement.position = {(origin.x - bounds.x) / factor, (origin.y - bounds.y) / factor};
        placement.size = snapshot_.geometry.size;
        if (options.closeOnEscape && native::DialogEscapePressed(id_))
            Close();
    }
    entry.bounds = bounds;
    entry.scale = factor;
    entry.position = placement.position;
}
DialogContainer::~DialogContainer()
{
    if (begun_)
        ImGui::EndPopup();
}
void DialogContainer::Close()
{
    *open_ = false;
    if (auto it = runtime_->impl_->entries.find(id_); it != runtime_->impl_->entries.end())
    {
        native::CancelNativeMove(it->second.window);
        it->second.opened = false;
    }
    native::CloseOwnedPopup(id_);
}
} // namespace meldra::overlays
