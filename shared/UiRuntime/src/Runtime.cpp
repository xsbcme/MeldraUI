#include <atomic>
#include <cmath>
#include <meldra/detail/Engine.h>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
namespace meldra::detail
{
struct PlatformServiceBinding
{
    // A callback may revoke its own binding. Keep its callable alive until that invocation returns.
    std::recursive_mutex mutex;
    PlatformServices services;
};
struct FrameSession
{
    std::unique_ptr<Engine> engine;
    input::InputQueue input;
    std::vector<input::Event> events;
    FrameInfo info;
    double frameRate = 0, sampleSeconds = 0;
    std::uint64_t sampleFrames = 0;
    std::thread::id thread = std::this_thread::get_id();
    std::uint64_t identity = 0, number = 0;
    bool alive = true, drawing = false;
    void Check() const
    {
        if (!alive || thread != std::this_thread::get_id())
            throw std::logic_error("Runtime must be alive and used on its UI thread");
    }
    void Cancel() noexcept
    {
        if (drawing)
        {
            engine->Cancel();
            drawing = false;
        }
    }
};
Engine &RuntimeAccess::Get(Runtime &r)
{
    r.session_->Check();
    return *r.session_->engine;
}
void RuntimeAccess::Activate(Runtime &r)
{
    Get(r).Activate();
}
bool RuntimeAccess::IsCurrent(const Runtime &r)
{
    r.session_->Check();
    return r.session_->engine->IsCurrent();
}
std::unique_ptr<Runtime> RuntimeAccess::Borrow(std::unique_ptr<Engine> engine, std::uint64_t identity)
{
    auto s = std::make_shared<FrameSession>();
    s->identity = identity;
    s->engine = std::move(engine);
    return std::unique_ptr<Runtime>(new Runtime(std::move(s)));
}
} // namespace meldra::detail
namespace meldra
{
namespace
{
// Identity allocation only; no runtime, engine or resource lookup through process-global state.
std::atomic<std::uint64_t> nextIdentity{1};
void Validate(const FrameInfo &info)
{
    display::ScaleContext scale(info.display.dpi);
    for (float v : {info.display.clientSizePx.x, info.display.clientSizePx.y, info.display.workAreaPx.x,
                    info.display.workAreaPx.y})
        if (!std::isfinite(v) || v < 0)
            throw std::invalid_argument("Invalid display extent");
    if (!std::isfinite(info.deltaSeconds) || info.deltaSeconds <= 0 ||
        !std::isfinite(info.framebufferScale.x) || info.framebufferScale.x <= 0 ||
        !std::isfinite(info.framebufferScale.y) || info.framebufferScale.y <= 0)
        throw std::invalid_argument("Invalid frame time or framebuffer scale");
}
} // namespace
Runtime::Runtime() : session_(std::make_shared<detail::FrameSession>())
{
    session_->identity = nextIdentity.fetch_add(1);
    session_->engine = detail::CreateEngine(session_->identity);
}
Runtime::Runtime(std::shared_ptr<detail::FrameSession> s) : session_(std::move(s))
{
}
Runtime::~Runtime()
{
    session_->Cancel();
    session_->alive = false;
}
input::InputQueue &Runtime::Input()
{
    session_->Check();
    return session_->input;
}
input::State Runtime::InputState() const
{
    session_->Check();
    return session_->engine->InputState();
}
FrameScope Runtime::BeginFrame(const FrameInfo &info)
{
    auto &s = *session_;
    s.Check();
    Validate(info);
    if (s.drawing)
        throw std::logic_error("Cannot nest frames on a Runtime");
    s.input.Take(s.events);
    s.engine->Begin(info, s.events);
    s.info = info;
    s.sampleSeconds += info.deltaSeconds;
    ++s.sampleFrames;
    if (s.sampleSeconds >= 0.5)
    {
        s.frameRate = static_cast<double>(s.sampleFrames) / s.sampleSeconds;
        s.sampleSeconds = 0;
        s.sampleFrames = 0;
    }
    ++s.number;
    s.drawing = true;
    return FrameScope(session_, s.number);
}
const FrameInfo &Runtime::CurrentFrame() const
{
    session_->Check();
    return session_->info;
}
double Runtime::FrameRate() const
{
    session_->Check();
    return session_->frameRate;
}
bool Runtime::IsDrawing() const
{
    session_->Check();
    return session_->drawing;
}
std::uint64_t Runtime::Identity() const
{
    session_->Check();
    return session_->identity;
}
void Runtime::SetPlatformServices(PlatformServices services)
{
    session_->Check();
    if (session_->drawing)
        throw std::logic_error("Set platform services outside frames");
    session_->engine->Services(std::move(services));
}
PlatformBinding Runtime::BindPlatformServices(PlatformServices services)
{
    auto binding = std::make_shared<detail::PlatformServiceBinding>();
    binding->services = std::move(services);
    std::weak_ptr<detail::PlatformServiceBinding> weak = binding;
    SetPlatformServices({[weak] {
                             if (auto state = weak.lock())
                             {
                                 std::lock_guard lock(state->mutex);
                                 auto callback = state->services.readClipboard;
                                 if (callback)
                                     return callback();
                             }
                             return std::string{};
                         },
                         [weak](std::string_view text) {
                             if (auto state = weak.lock())
                             {
                                 std::lock_guard lock(state->mutex);
                                 auto callback = state->services.writeClipboard;
                                 if (callback)
                                     callback(text);
                             }
                         }});
    return PlatformBinding(std::move(binding));
}
PlatformBinding::PlatformBinding(std::shared_ptr<detail::PlatformServiceBinding> services)
    : services_(std::move(services))
{
}
PlatformBinding::~PlatformBinding()
{
    Reset();
}
PlatformBinding::PlatformBinding(PlatformBinding &&other) noexcept : services_(std::move(other.services_))
{
}
PlatformBinding &PlatformBinding::operator=(PlatformBinding &&other) noexcept
{
    if (this != &other)
    {
        Reset();
        services_ = std::move(other.services_);
    }
    return *this;
}
void PlatformBinding::Reset() noexcept
{
    auto state = std::move(services_);
    PlatformServices released;
    if (state)
    {
        std::lock_guard lock(state->mutex);
        released = std::move(state->services);
    }
    // Destroy host captures after unlocking; their destructors may revoke other bindings.
}
FontHandle Runtime::AddFont(std::span<const std::byte> data, float size)
{
    session_->Check();
    if (session_->drawing)
        throw std::logic_error("Register fonts outside frames");
    return session_->engine->AddFont(data, size);
}
ImageHandle Runtime::AddImage(unsigned w, unsigned h, std::span<const std::byte> rgba)
{
    session_->Check();
    return session_->engine->AddImage(w, h, rgba);
}
void Runtime::UpdateImage(ImageHandle h, std::span<const std::byte> rgba)
{
    session_->Check();
    session_->engine->UpdateImage(h, rgba);
}
void Runtime::RemoveImage(ImageHandle h)
{
    session_->Check();
    session_->engine->RemoveImage(h);
}
bool Runtime::Valid(FontHandle f) const
{
    session_->Check();
    return session_->engine->Valid(f);
}
bool Runtime::Valid(ImageHandle i) const
{
    session_->Check();
    return session_->engine->Valid(i);
}
graphics::Canvas Runtime::BackgroundCanvas()
{
    session_->Check();
    return session_->engine->BackgroundCanvas();
}
graphics::Canvas Runtime::Painter()
{
    session_->Check();
    return session_->engine->Painter();
}
graphics::Drawing Runtime::Draw()
{
    session_->Check();
    return session_->engine->Draw();
}
ItemRef Runtime::LastItem() const
{
    session_->Check();
    if (!session_->drawing)
        throw std::logic_error("LastItem requires an active frame");
    return session_->engine->LastItem(session_->number);
}
bool Runtime::Valid(ItemRef i) const
{
    session_->Check();
    return session_->drawing && i.owner == session_->identity && i.frame == session_->number &&
           session_->engine->Valid(i);
}
FrameScope::FrameScope(std::shared_ptr<detail::FrameSession> s, std::uint64_t n)
    : session_(std::move(s)), number_(n)
{
}
FrameScope::FrameScope(FrameScope &&other) noexcept
    : session_(std::move(other.session_)), number_(std::exchange(other.number_, 0))
{
}
FrameScope::~FrameScope()
{
    if (session_ && session_->drawing && number_ == session_->number)
        session_->Cancel();
}
graphics::RenderFrame FrameScope::End()
{
    if (!session_ || !number_)
        throw std::logic_error("Frame was already ended or moved");
    auto &s = *session_;
    s.Check();
    if (!s.drawing || s.number != number_)
        throw std::logic_error("Frame has expired");
    number_ = 0;
    try
    {
        auto output = s.engine->End();
        output.number = s.number;
        s.drawing = false;
        return output;
    }
    catch (...)
    {
        s.Cancel();
        throw;
    }
}
} // namespace meldra
