#pragma once
#include <meldra/containers/Container.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace meldra::overlays
{
struct DialogOptions
{
    geometry::Size size{480, 320}; // LU; reduced to the owning surface if necessary.
    bool movable = true;
    bool closeOnEscape = true;
};
class DialogContainer;
class DialogRuntime
{
  public:
    explicit DialogRuntime(Runtime &runtime);
    ~DialogRuntime();
    DialogRuntime(const DialogRuntime &) = delete;
    DialogRuntime &operator=(const DialogRuntime &) = delete;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend class DialogContainer;
};
// Unstyled modal popup. Native input/focus/popup stack; no background, dimming or decorations.
// open and placement are borrowed only for this scope. First open centers; dragging stays bounded.
// Application focus loss cancels dragging and preserves the modal's open state and placement.
// Input modality covers the owning UI Runtime; geometry belongs to the supplied surface.
class DialogContainer
{
  public:
    DialogContainer(DialogRuntime &, const char *id, bool &open, containers::Placement &placement,
                    geometry::Rect boundsScreen, const display::ScaleContext &, const DialogOptions & = {});
    ~DialogContainer();
    DialogContainer(const DialogContainer &) = delete;
    DialogContainer &operator=(const DialogContainer &) = delete;
    explicit operator bool() const
    {
        return begun_;
    }
    void Close();
    const containers::ContainerSnapshot &Snapshot() const
    {
        return snapshot_;
    }

  private:
    DialogRuntime *runtime_;
    bool *open_;
    std::uint32_t id_ = 0;
    bool begun_ = false;
    containers::ContainerSnapshot snapshot_;
};
} // namespace meldra::overlays
