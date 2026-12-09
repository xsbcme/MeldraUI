#pragma once
#include <meldra/runtime/PlatformServices.h>
#include <meldra/display/Display.h>
#include <meldra/graphics/Canvas.h>
#include <meldra/graphics/Drawing.h>
#include <meldra/graphics/RenderFrame.h>
#include <meldra/input/Binding.h>
#include <memory>
#include <span>
#include <string>
namespace meldra
{
namespace detail
{
struct RuntimeAccess;
struct FrameSession;
struct PlatformServiceBinding;
} // namespace detail
struct FrameInfo
{
    display::DisplayMetrics display;
    double deltaSeconds = 1.0 / 60.0;
    Vec2 framebufferScale{1, 1};
};
class PlatformBinding
{
  public:
    PlatformBinding() = default;
    ~PlatformBinding();
    PlatformBinding(const PlatformBinding &) = delete;
    PlatformBinding &operator=(const PlatformBinding &) = delete;
    PlatformBinding(PlatformBinding &&other) noexcept;
    PlatformBinding &operator=(PlatformBinding &&other) noexcept;
    // Revokes callbacks on any thread, including during a frame. Waits for an active callback.
    // Older bindings cannot clear replacements. The binding object itself requires serialized access.
    void Reset() noexcept;
  private:
    explicit PlatformBinding(std::shared_ptr<detail::PlatformServiceBinding> services);
    std::shared_ptr<detail::PlatformServiceBinding> services_;
    friend class Runtime;
};
class FrameScope
{
  public:
    ~FrameScope();
    FrameScope(const FrameScope &) = delete;
    FrameScope &operator=(const FrameScope &) = delete;
    FrameScope(FrameScope &&) noexcept;
    FrameScope &operator=(FrameScope &&) = delete;
    // Ends once; a second End or End after owner destruction throws. Exceptions cancel the frame.
    graphics::RenderFrame End();

  private:
    explicit FrameScope(std::shared_ptr<detail::FrameSession> session, std::uint64_t number);
    std::shared_ptr<detail::FrameSession> session_;
    std::uint64_t number_ = 0;
    friend class Runtime;
};
class Runtime
{
  public:
    Runtime();
    ~Runtime();
    Runtime(const Runtime &) = delete;
    Runtime &operator=(const Runtime &) = delete;
    input::InputQueue &Input();
    // Processed frame input. bindingInputBlocked also covers the post-capture release barrier.
    input::State InputState() const;
    FrameScope BeginFrame(const FrameInfo &info);
    const FrameInfo &CurrentFrame() const;
    // Average frame rate over at least 0.5 seconds of host-supplied frame intervals.
    // Returns zero until the first sample is complete.
    double FrameRate() const;
    bool IsDrawing() const;
    std::uint64_t Identity() const;
    void SetPlatformServices(PlatformServices services);
    PlatformBinding BindPlatformServices(PlatformServices services);
    // Copies font bytes. Empty handle selects this runtime's default font. Register outside frames.
    FontHandle AddFont(std::span<const std::byte> bytes, float defaultSizeLU = 15);
    // CPU RGBA8 images are renderer independent; frames retain the version they reference.
    ImageHandle AddImage(unsigned width, unsigned height, std::span<const std::byte> rgba);
    void UpdateImage(ImageHandle image, std::span<const std::byte> rgba);
    void RemoveImage(ImageHandle image);
    bool Valid(FontHandle font) const;
    bool Valid(ImageHandle image) const;
    // Full client-area, input-transparent canvas below all UI windows. Valid only in this frame.
    graphics::Canvas BackgroundCanvas();
    graphics::Canvas Painter();
    graphics::Drawing Draw();
    ItemRef LastItem() const;
    bool Valid(ItemRef item) const;

  private:
    explicit Runtime(std::shared_ptr<detail::FrameSession> session);
    std::shared_ptr<detail::FrameSession> session_;
    friend struct detail::RuntimeAccess;
};
} // namespace meldra
