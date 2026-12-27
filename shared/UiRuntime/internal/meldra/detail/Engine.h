#pragma once
#include "BindingCapture.h"
#include <meldra/runtime/Runtime.h>
namespace meldra::detail
{
// Implementation protocol; not installed by product aggregate headers.
class Engine
{
  public:
    virtual ~Engine() = default;
    virtual void Activate() = 0;
    virtual bool IsCurrent() const = 0;
    virtual bool InFrame() const = 0;
    // Events are borrowed only for this synchronous call.
    virtual void Begin(const FrameInfo &, std::span<const input::Event>) = 0;
    virtual graphics::RenderFrame End() = 0;
    virtual void Cancel() noexcept = 0;
    virtual FontHandle AddFont(std::span<const std::byte>, float) = 0;
    virtual bool Valid(FontHandle) const = 0;
    virtual ImageHandle AddImage(unsigned, unsigned, std::span<const std::byte>) = 0;
    virtual void UpdateImage(ImageHandle, std::span<const std::byte>) = 0;
    virtual void RemoveImage(ImageHandle) = 0;
    virtual bool Valid(ImageHandle) const = 0;
    virtual ItemRef LastItem(std::uint64_t frame) const = 0;
    virtual bool Valid(ItemRef item) const = 0;
    virtual graphics::Canvas BackgroundCanvas() = 0;
    virtual graphics::Canvas Painter() = 0;
    virtual graphics::Drawing Draw() = 0;
    virtual void Services(PlatformServices) = 0;
    virtual input::State InputState() const = 0;
    virtual BindingFieldResult BindingField(const void *owner, const char *id, Vec2 size,
                                            const BindingFieldOptions &) = 0;
    virtual void ReleaseBindingCapture(const void *owner) noexcept = 0;
};
std::unique_ptr<Engine> CreateEngine(std::uint64_t identity);
struct RuntimeAccess
{
    static Engine &Get(Runtime &runtime);
    static void Activate(Runtime &runtime);
    static bool IsCurrent(const Runtime &runtime);
    static std::unique_ptr<Runtime> Borrow(std::unique_ptr<Engine> engine, std::uint64_t identity);
};
} // namespace meldra::detail
