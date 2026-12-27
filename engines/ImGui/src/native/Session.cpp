#include "BindingCapture.h"
#include "Keys.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <imgui_internal.h>
#include <limits>
#include <meldra/detail/Engine.h>
#include <meldra/engine/NativeAccess.h>
#include <meldra/graphics/CanvasTarget.h>
#include <meldra/graphics/DrawingTarget.h>
#include <stdexcept>
#include <unordered_map>
namespace meldra::engine
{
namespace
{
class NativeScope
{
  public:
    explicit NativeScope(ImGuiContext *c) : previous_(ImGui::GetCurrentContext())
    {
        ImGui::SetCurrentContext(c);
    }
    ~NativeScope()
    {
        ImGui::SetCurrentContext(previous_);
    }

  private:
    ImGuiContext *previous_;
};
std::size_t ImageBytes(unsigned width, unsigned height)
{
    if (!width || !height || width > 16384 || height > 16384)
        throw std::invalid_argument("Image dimensions must be 1..16384");
    return static_cast<std::size_t>(width) * height * 4;
}
} // namespace
class Session final : public detail::Engine
{
  public:
    Session(std::uint64_t identity, ImGuiContext *borrowed = nullptr) : identity_(identity), owned_(!borrowed)
    {
        auto *previous = ImGui::GetCurrentContext();
        context_ = borrowed ? borrowed : ImGui::CreateContext();
        ImGui::SetCurrentContext(context_);
        if (owned_)
        {
            auto &io = ImGui::GetIO();
            io.ConfigErrorRecoveryEnableAssert = false;
            io.ConfigErrorRecoveryEnableDebugLog = false;
            io.ConfigErrorRecoveryEnableTooltip = false;
            context_->ErrorCallbackUserData = this;
            context_->ErrorCallback = [](ImGuiContext *, void *user, const char *message) {
                auto &error = static_cast<Session *>(user)->error_;
                if (!error[0])
                    std::memcpy(error.data(), message, std::min(std::strlen(message), error.size() - 1));
            };
            io.IniFilename = nullptr;
            io.LogFilename = nullptr;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.ConfigDpiScaleFonts = false;
            io.ConfigDpiScaleViewports = false;
            io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset;
            io.Fonts->AddFontDefault();
            auto &platform = ImGui::GetPlatformIO();
            platform.Platform_ImeUserData = this;
            platform.Platform_SetImeDataFn = [](ImGuiContext *ctx, ImGuiViewport *,
                                                ImGuiPlatformImeData *data) {
                auto *self = static_cast<Session *>(ctx->PlatformIO.Platform_ImeUserData);
                self->effects_.imeVisible = data->WantVisible;
                self->effects_.imePositionPx = data->InputPos;
                self->effects_.imeLineHeightPx = data->InputLineHeight;
            };
        }
        bindingCapture_ = std::make_unique<BindingCapture>(context_);
        ImGui::SetCurrentContext(previous);
    }
    ~Session() override
    {
        Cancel();
        bindingCapture_.reset();
        *lifetime_ = false;
        if (owned_)
        {
            auto *previous = ImGui::GetCurrentContext();
            ImGui::DestroyContext(context_);
            ImGui::SetCurrentContext(previous == context_ ? nullptr : previous);
        }
    }
    void Activate() override
    {
        if (auto *current = ImGui::GetCurrentContext();
            current && current != context_ && current->WithinFrameScope)
            throw std::logic_error("Cannot switch Runtime during another active drawing frame");
        ImGui::SetCurrentContext(context_);
    }
    bool IsCurrent() const override
    {
        return ImGui::GetCurrentContext() == context_;
    }
    bool InFrame() const override
    {
        return IsCurrent() && context_->WithinFrameScope;
    }
    bool AppFocused() const
    {
        if (!IsCurrent())
            throw std::logic_error("Application focus belongs to a different runtime");
        // Advanced borrowed contexts own their platform events and expose the native frame signal.
        return owned_ ? appFocused_ : !context_->IO.AppFocusLost;
    }
    void Begin(const FrameInfo &info, std::span<const input::Event> events) override
    {
        if (!owned_)
            throw std::logic_error("Borrowed runtime cannot own host frames");
        if (drawing_)
            throw std::logic_error("Engine frame is already active");
        if (auto *current = ImGui::GetCurrentContext(); current && current->WithinFrameScope)
            throw std::logic_error("Finish the active UI frame before starting another Runtime");
        previous_ = nullptr;
        Activate();
        auto &io = ImGui::GetIO();
        io.DisplaySize = info.display.clientSizePx;
        io.DisplayFramebufferScale = info.framebufferScale;
        io.DeltaTime = static_cast<float>(info.deltaSeconds);
        for (const auto &e : events)
        {
            switch (e.type)
            {
            case input::EventType::Pointer:
                io.AddMousePosEvent(e.vector.x, e.vector.y);
                break;
            case input::EventType::Button:
                io.AddMouseButtonEvent(e.button, e.down);
                break;
            case input::EventType::Wheel:
                io.AddMouseWheelEvent(e.vector.x, e.vector.y);
                break;
            case input::EventType::Keyboard:
                io.AddKeyEvent(NativeKey(e.key), e.down);
                break;
            case input::EventType::Text:
                io.AddInputCharactersUTF8(e.text.c_str());
                break;
            case input::EventType::Focus:
                // Native AppFocusLost is a one-frame event, not persistent application state.
                appFocused_ = e.down;
                if (!e.down)
                {
                    // A suspended/blurred host must not replay trickled clicks or text after restoration.
                    io.ClearEventsQueue();
                    io.ClearInputKeys();
                    io.ClearInputMouse();
                }
                io.AddFocusEvent(e.down);
                break;
            }
        }
        error_.fill(0);
        firstReference_ = nextReference_;
        painters_.clear();
        drawingTarget_.reset();
        drawing_ = true;
        try
        {
            ImGui::NewFrame();
            // Owned hosts retain focus across frames even when ImGui filters a focus event.
            bindingCapture_->SetHostFocus(appFocused_);
        }
        catch (...)
        {
            Cancel();
            throw;
        }
    }
    void Cancel() noexcept override
    {
        if (!drawing_)
            return;
        Activate();
        // A user exception may cross a drawing callback. Recover engine-owned scopes before ending.
        bindingCapture_->Release(nullptr);
        if (context_->WithinFrameScope)
        {
            ImGui::ErrorRecoveryTryToRecoverState(&context_->StackSizesInNewFrame);
            ImGui::EndFrame();
        }
        drawing_ = false;
        ImGui::SetCurrentContext(previous_);
    }
    graphics::RenderFrame End() override;
    FontHandle AddFont(std::span<const std::byte> bytes, float size) override
    {
        if (bytes.empty() || bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            !std::isfinite(size) || size <= 0 || size > 512)
            throw std::invalid_argument("Invalid font data or size");
        NativeScope scope(context_);
        void *copy = IM_ALLOC(bytes.size());
        if (!copy)
            throw std::bad_alloc();
        std::memcpy(copy, bytes.data(), bytes.size());
        ImFontConfig config;
        config.SizePixels = size;
        config.FontDataOwnedByAtlas = true;
        auto *font =
            ImGui::GetIO().Fonts->AddFontFromMemoryTTF(copy, static_cast<int>(bytes.size()), size, &config);
        if (!font)
            throw std::runtime_error("Cannot register font");
        fonts_.push_back(font);
        return {identity_, static_cast<std::uint32_t>(fonts_.size()), 1};
    }
    bool Valid(FontHandle font) const override
    {
        return (font == FontHandle{}) || (font.owner == identity_ && font.generation == 1 && font.slot > 0 &&
                                          font.slot <= fonts_.size());
    }
    ImageHandle AddImage(unsigned width, unsigned height, std::span<const std::byte> rgba) override
    {
        if (rgba.size() != ImageBytes(width, height))
            throw std::invalid_argument("RGBA image byte count mismatch");
        return StoreImage(width, height,
                          std::make_shared<const std::vector<std::byte>>(rgba.begin(), rgba.end()));
    }
    ImageHandle StoreImage(unsigned width, unsigned height,
                           std::shared_ptr<const std::vector<std::byte>> pixels)
    {
        const auto slot = static_cast<std::uint32_t>(images_.size());
        Image record;
        record.snapshot = {{identity_, slot + 1, 1}, 1, width, height, std::move(pixels)};
        images_.push_back(std::move(record));
        return images_.back().snapshot.image;
    }
    void UpdateImage(ImageHandle image, std::span<const std::byte> rgba) override
    {
        auto &record = GetImage(image);
        if (rgba.size() != ImageBytes(record.width, record.height))
            throw std::invalid_argument("Image update size mismatch");
        record.pixels = std::make_shared<const std::vector<std::byte>>(rgba.begin(), rgba.end());
        ++record.revision;
    }
    void RemoveImage(ImageHandle image) override
    {
        GetImage(image).pixels.reset();
    }
    bool Valid(ImageHandle image) const override
    {
        return image.owner == identity_ && image.generation == 1 && image.slot > 0 &&
               image.slot <= images_.size() && images_[image.slot - 1].snapshot.pixels != nullptr;
    }
    ItemRef LastItem(std::uint64_t frame) const override
    {
        if (!IsCurrent())
            throw std::logic_error("Item belongs to a different runtime");
        if (nextReference_ == (std::numeric_limits<ControlId>::max)())
            throw std::overflow_error("Item reference IDs exhausted");
        const auto id = ++nextReference_;
        return {identity_, frame, id};
    }
    bool Valid(ItemRef item) const override
    {
        return item.id > firstReference_ && item.id <= nextReference_;
    }
    void Services(PlatformServices services) override
    {
        NativeScope scope(context_);
        services_ = std::move(services);
        auto &p = ImGui::GetPlatformIO();
        p.Platform_ClipboardUserData = this;
        p.Platform_GetClipboardTextFn = [](ImGuiContext *ctx) -> const char * {
            auto &self = *static_cast<Session *>(ctx->PlatformIO.Platform_ClipboardUserData);
            self.clipboard_ = self.services_.readClipboard ? self.services_.readClipboard() : std::string{};
            return self.clipboard_.c_str();
        };
        p.Platform_SetClipboardTextFn = [](ImGuiContext *ctx, const char *text) {
            auto &self = *static_cast<Session *>(ctx->PlatformIO.Platform_ClipboardUserData);
            if (self.services_.writeClipboard)
                self.services_.writeClipboard(text);
        };
    }
    graphics::Canvas BackgroundCanvas() override;
    graphics::Canvas Painter() override;
    graphics::Canvas CanvasFor(ImDrawList *list);
    graphics::Drawing Draw() override;
    input::State InputState() const override
    {
        return bindingCapture_->State();
    }
    detail::BindingFieldResult BindingField(const void *owner, const char *id, Vec2 size,
                                            const detail::BindingFieldOptions &options) override
    {
        return bindingCapture_->Field(owner, id, size, options);
    }
    void ReleaseBindingCapture(const void *owner) noexcept override
    {
        bindingCapture_->Release(owner);
    }
    std::shared_ptr<bool> lifetime_ = std::make_shared<bool>(true);
    ImGuiContext *Context() const
    {
        return context_;
    }
    ImFont *Font(FontHandle h) const
    {
        if (!Valid(h))
            throw std::invalid_argument("Font belongs to another runtime or has expired");
        return h ? fonts_[h.slot - 1] : nullptr;
    }
    ImTextureRef Texture(ImageHandle h)
    {
        GetImage(h);
        return ImTextureRef(static_cast<ImTextureID>(h.slot));
    }

  private:
    struct Image
    {
        graphics::TextureSnapshot snapshot;
    };
    graphics::TextureSnapshot &GetImage(ImageHandle h)
    {
        if (!Valid(h))
            throw std::invalid_argument("Image belongs to another runtime or has expired");
        return images_[h.slot - 1].snapshot;
    }
    void SnapshotTextures(ImDrawData &data);
    mutable std::uint64_t nextReference_ = 0;
    ControlId firstReference_ = 0;
    std::uint64_t identity_;
    bool owned_, drawing_ = false, appFocused_ = true;
    ImGuiContext *context_ = nullptr, *previous_ = nullptr;
    std::unordered_map<ImDrawList *, std::shared_ptr<graphics::detail::CanvasTarget>> painters_;
    std::shared_ptr<graphics::detail::DrawingTarget> drawingTarget_;
    int cachedFrame_ = -1;
    std::vector<ImFont *> fonts_;
    std::vector<Image> images_;
    std::unordered_map<ImTextureData *, ImageHandle> atlases_;
    std::array<char, 512> error_{};
    PlatformServices services_;
    std::string clipboard_;
    input::HostEffects effects_;
    std::unique_ptr<BindingCapture> bindingCapture_;
};

namespace
{
class CanvasTarget final : public graphics::detail::CanvasTarget
{
  public:
    CanvasTarget(Session &session, ImDrawList &draw)
        : session_(&session), draw_(&draw), alive_(session.lifetime_), owner_(session.Context()),
          frame_(ImGui::GetFrameCount())
    {
    }
    explicit CanvasTarget(ImDrawList &draw)
        : session_(nullptr), draw_(&draw), alive_(std::make_shared<bool>(true)),
          owner_(ImGui::GetCurrentContext()), frame_(ImGui::GetFrameCount())
    {
    }
    void Check() const
    {
        if (!*alive_ || ImGui::GetCurrentContext() != owner_ || !owner_->WithinFrameScope ||
            ImGui::GetFrameCount() != frame_)
            throw std::logic_error("Canvas expired or belongs to another frame");
    }
    void Clip(Vec2 a, Vec2 b, bool intersect) override
    {
        Check();
        draw_->PushClipRect(a, b, intersect);
    }
    void Unclip() override
    {
        Check();
        draw_->PopClipRect();
    }
    void Rect(Vec2 a, Vec2 b, Color c, float r, float t, bool fill) override
    {
        Check();
        if (fill)
            draw_->AddRectFilled(a, b, c, r);
        else
            draw_->AddRect(a, b, c, r, 0, t);
    }
    void Line(Vec2 a, Vec2 b, Color c, float t) override
    {
        Check();
        draw_->AddLine(a, b, c, t);
    }
    void Polyline(std::span<const Vec2> points, Color color, bool closed, float thickness) override
    {
        Check();
        if (points.size() < 2)
            return;
        if (points.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
            throw std::invalid_argument("Polyline has too many points");
        nativePoints_.clear();
        nativePoints_.reserve(points.size());
        for (const auto point : points)
            nativePoints_.emplace_back(point.x, point.y);
        draw_->AddPolyline(nativePoints_.data(), static_cast<int>(nativePoints_.size()), color,
                           closed ? ImDrawFlags_Closed : 0, thickness);
    }
    void Circle(Vec2 p, float r, Color c, int n, float t, bool fill) override
    {
        Check();
        if (fill)
            draw_->AddCircleFilled(p, r, c, n);
        else
            draw_->AddCircle(p, r, c, n, t);
    }
    void Triangle(Vec2 a, Vec2 b, Vec2 c, Color color, float t) override
    {
        Check();
        draw_->AddTriangle(a, b, c, color, t);
    }
    void Gradient(Vec2 a, Vec2 b, Color tl, Color tr, Color br, Color bl) override
    {
        Check();
        draw_->AddRectFilledMultiColor(a, b, tl, tr, br, bl);
    }
    Vec2 MeasureText(FontHandle f, float size, const char *begin, const char *end, float wrap) override
    {
        Check();
        auto *font = (f != FontHandle{} && session_) ? session_->Font(f) : ImGui::GetFont();
        const float fontSize = size > 0 ? size : ImGui::GetFontSize();
        if (!begin || begin == end || *begin == '\0')
            return {};
        return font->CalcTextSizeA(fontSize, (std::numeric_limits<float>::max)(), wrap, begin, end);
    }
    void Text(FontHandle f, float size, Vec2 p, Color c, const char *begin, const char *end,
              float wrap) override
    {
        Check();
        draw_->AddText((f != FontHandle{} && session_) ? session_->Font(f) : ImGui::GetFont(),
                       size > 0 ? size : ImGui::GetFontSize(), p, c, begin, end, wrap);
    }
    void Image(ImageHandle i, Vec2 a, Vec2 b, Vec2 u, Vec2 v, Color c) override
    {
        Check();
        if (!session_)
            throw std::logic_error("This overlay painter does not own image resources");
        draw_->AddImage(session_->Texture(i), a, b, u, v, c);
    }
    void Triangles(ImageHandle i, std::span<const graphics::Vertex> vertices) override
    {
        Check();
        if (!session_)
            throw std::logic_error("This overlay painter does not own image resources");
        if (vertices.size() % 3)
            throw std::invalid_argument("Triangle mesh requires triples");
        draw_->PushTexture(session_->Texture(i));
        // Reserve per triangle so 16-bit native buffers can split at their documented vertex limit.
        for (std::size_t n = 0; n < vertices.size(); n += 3)
        {
            draw_->PrimReserve(3, 3);
            for (std::size_t j = n; j < n + 3; ++j)
                draw_->PrimVtx(vertices[j].position, vertices[j].uv, vertices[j].color);
        }
        draw_->PopTexture();
    }
    void Arc(Vec2 p, float r, float a, float b, int n) override
    {
        Check();
        draw_->PathArcTo(p, r, a, b, n);
    }
    void Stroke(Color c, bool closed, float t) override
    {
        Check();
        draw_->PathStroke(c, closed ? ImDrawFlags_Closed : 0, t);
    }

  private:
    Session *session_;
    ImDrawList *draw_;
    std::shared_ptr<bool> alive_;
    ImGuiContext *owner_;
    int frame_;
    std::vector<ImVec2> nativePoints_;
};
} // namespace
graphics::Canvas NativeCanvas(ImDrawList &draw)
{
    return graphics::detail::CanvasAccess::Create(std::make_shared<CanvasTarget>(draw));
}
graphics::Canvas Session::BackgroundCanvas()
{
    if (!IsCurrent() || !context_->WithinFrameScope)
        throw std::logic_error("BackgroundCanvas requires this runtime's drawing frame");
    return CanvasFor(ImGui::GetBackgroundDrawList(ImGui::GetMainViewport()));
}
graphics::Canvas Session::Painter()
{
    if (!IsCurrent() || !context_->WithinFrameScope)
        throw std::logic_error("Painter requires this runtime's drawing frame");
    return CanvasFor(ImGui::GetWindowDrawList());
}
graphics::Canvas Session::CanvasFor(ImDrawList *list)
{
    if (cachedFrame_ != ImGui::GetFrameCount())
    {
        painters_.clear();
        drawingTarget_.reset();
        cachedFrame_ = ImGui::GetFrameCount();
    }
    auto &target = painters_[list];
    if (!target)
        target = std::make_shared<CanvasTarget>(*this, *list);
    return graphics::detail::CanvasAccess::Create(target);
}

namespace
{
class DrawingTarget final : public graphics::detail::DrawingTarget
{
  public:
    explicit DrawingTarget(Session &s)
        : alive_(s.lifetime_), owner_(s.Context()), frame_(ImGui::GetFrameCount())
    {
    }
    void Check() const
    {
        if (!*alive_ || ImGui::GetCurrentContext() != owner_ || !owner_->WithinFrameScope ||
            ImGui::GetFrameCount() != frame_)
            throw std::logic_error("Drawing scope expired or belongs to another frame");
    }
    Vec2 Available() const override
    {
        Check();
        return ImGui::GetContentRegionAvail();
    }
    Vec2 Cursor() const override
    {
        Check();
        return ImGui::GetCursorScreenPos();
    }
    Vec2 ItemMin() const override
    {
        Check();
        return ImGui::GetItemRectMin();
    }
    Vec2 ItemMax() const override
    {
        Check();
        return ImGui::GetItemRectMax();
    }
    void Reserve(Vec2 v) override
    {
        Check();
        ImGui::Dummy(v);
    }
    void Inline(float x, float gap) override
    {
        Check();
        ImGui::SameLine(x, gap);
    }
    void Gap() override
    {
        Check();
        ImGui::Spacing();
    }
    void Scroll(float v) override
    {
        Check();
        ImGui::SetScrollY(v);
    }
    void Disable(bool v) override
    {
        Check();
        ImGui::BeginDisabled(v);
    }
    void Enable() override
    {
        Check();
        ImGui::EndDisabled();
    }
    void Wrap(float v) override
    {
        Check();
        ImGui::PushTextWrapPos(v);
    }
    void Unwrap() override
    {
        Check();
        ImGui::PopTextWrapPos();
    }
    void Id(int v) override
    {
        Check();
        ImGui::PushID(v);
    }
    void Id(const char *v) override
    {
        Check();
        ImGui::PushID(v);
    }
    void Unid() override
    {
        Check();
        ImGui::PopID();
    }
    void Text(std::string_view text) override
    {
        Check();
        ImGui::TextUnformatted(text.data(), text.data() + text.size());
    }

  private:
    std::shared_ptr<bool> alive_;
    ImGuiContext *owner_;
    int frame_;
};
} // namespace
graphics::Drawing Session::Draw()
{
    if (!IsCurrent() || !context_->WithinFrameScope)
        throw std::logic_error("Drawing requires this runtime's frame");
    if (cachedFrame_ != ImGui::GetFrameCount())
    {
        painters_.clear();
        drawingTarget_.reset();
        cachedFrame_ = ImGui::GetFrameCount();
    }
    if (!drawingTarget_)
        drawingTarget_ = std::make_shared<DrawingTarget>(*this);
    return graphics::detail::DrawingAccess::Create(drawingTarget_);
}

void Session::SnapshotTextures(ImDrawData &data)
{
    if (!data.Textures)
        return;
    for (auto *texture : *data.Textures)
    {
        if (texture->Status == ImTextureStatus_WantDestroy)
        {
            if (auto it = atlases_.find(texture); it != atlases_.end())
            {
                RemoveImage(it->second);
                atlases_.erase(it);
            }
            texture->SetTexID(ImTextureID_Invalid);
            texture->SetStatus(ImTextureStatus_Destroyed);
            continue;
        }
        if (texture->Status != ImTextureStatus_WantCreate && texture->Status != ImTextureStatus_WantUpdates)
            continue;
        const auto count = ImageBytes(texture->Width, texture->Height);
        auto pixels = std::make_shared<std::vector<std::byte>>(count);
        auto &rgba = *pixels;
        if (texture->Format == ImTextureFormat_RGBA32)
            std::memcpy(rgba.data(), texture->Pixels, count);
        else
            for (std::size_t i = 0; i < count / 4; ++i)
            {
                rgba[4 * i] = rgba[4 * i + 1] = rgba[4 * i + 2] = std::byte{255};
                rgba[4 * i + 3] = std::byte{texture->Pixels[i]};
            }
        auto it = atlases_.find(texture);
        if (it == atlases_.end())
            it = atlases_.emplace(texture, StoreImage(texture->Width, texture->Height, pixels)).first;
        else
        {
            auto &old = GetImage(it->second);
            if (old.width != static_cast<unsigned>(texture->Width) ||
                old.height != static_cast<unsigned>(texture->Height))
            {
                const auto replacement = StoreImage(texture->Width, texture->Height, pixels);
                RemoveImage(it->second);
                it->second = replacement;
            }
            else
            {
                old.pixels = std::move(pixels);
                ++old.revision;
            }
        }
        texture->SetTexID(static_cast<ImTextureID>(it->second.slot));
        texture->SetStatus(ImTextureStatus_OK);
    }
}
graphics::RenderFrame Session::End()
{
    Activate();
    ImGui::Render();
    if (error_[0])
        throw std::logic_error(std::string("Unbalanced UI drawing scope: ") + error_.data());
    auto &data = *ImGui::GetDrawData();
    SnapshotTextures(data);
    graphics::RenderFrame result;
    result.owner = identity_;
    result.displayOriginPx = data.DisplayPos;
    result.displaySizePx = data.DisplaySize;
    result.framebufferScale = data.FramebufferScale;
    result.meshes.reserve(data.CmdListsCount);
    std::vector<std::uint32_t> referencedSlots;
    for (const auto *list : data.CmdLists)
    {
        graphics::Mesh mesh;
        mesh.vertices.reserve(list->VtxBuffer.Size);
        mesh.indices.reserve(list->IdxBuffer.Size);
        mesh.batches.reserve(list->CmdBuffer.Size);
        for (const auto &v : list->VtxBuffer)
            mesh.vertices.push_back({v.pos, v.uv, v.col});
        for (auto index : list->IdxBuffer)
            mesh.indices.push_back(index);
        for (const auto &cmd : list->CmdBuffer)
        {
            if (cmd.UserCallback)
                throw std::logic_error("Native GPU callbacks cannot cross RenderFrame");
            if (!cmd.ElemCount)
                continue;
            const auto slot = static_cast<std::uint32_t>(cmd.GetTexID());
            ImageHandle image{identity_, slot, 1};
            GetImage(image);
            referencedSlots.push_back(slot);
            mesh.batches.push_back({{cmd.ClipRect.x, cmd.ClipRect.y, cmd.ClipRect.z - cmd.ClipRect.x,
                                     cmd.ClipRect.w - cmd.ClipRect.y},
                                    image,
                                    cmd.IdxOffset,
                                    cmd.ElemCount,
                                    cmd.VtxOffset});
        }
        result.meshes.push_back(std::move(mesh));
    }
    // Visit referenced slots, not the registration history. Preserve slot order and immutable
    // versions without retaining per-frame marks in the session's resource registry.
    std::sort(referencedSlots.begin(), referencedSlots.end());
    referencedSlots.erase(std::unique(referencedSlots.begin(), referencedSlots.end()), referencedSlots.end());
    result.textures.reserve(referencedSlots.size());
    for (const auto slot : referencedSlots)
        result.textures.push_back(images_[slot - 1].snapshot);
    const auto &io = ImGui::GetIO();
    effects_.wantsPointer = io.WantCaptureMouse;
    effects_.wantsKeyboard = io.WantCaptureKeyboard;
    effects_.wantsText = io.WantTextInput;
    const auto inputState = bindingCapture_->State();
    effects_.bindingCapture = inputState.bindingCapture;
    effects_.bindingInputBlocked = inputState.bindingInputBlocked;
    effects_.wantsKeyboard |= inputState.bindingInputBlocked;
    effects_.wantsPointer |= inputState.bindingInputBlocked;
    const auto cursor = ImGui::GetMouseCursor();
    constexpr input::Cursor cursors[]{input::Cursor::Arrow,
                                      input::Cursor::Text,
                                      input::Cursor::ResizeAll,
                                      input::Cursor::ResizeVertical,
                                      input::Cursor::ResizeHorizontal,
                                      input::Cursor::ResizeDiagonal1,
                                      input::Cursor::ResizeDiagonal2,
                                      input::Cursor::Hand,
                                      input::Cursor::Forbidden};
    effects_.cursor = cursor < 0 ? input::Cursor::Hidden : cursors[std::min(static_cast<int>(cursor), 8)];
    result.hostEffects = effects_;
    drawing_ = false;
    ImGui::SetCurrentContext(previous_);
    return result;
}
ImGuiContext *NativeContext(Runtime &r)
{
    return dynamic_cast<Session &>(detail::RuntimeAccess::Get(r)).Context();
}
bool AppFocused(Runtime &r)
{
    return dynamic_cast<Session &>(detail::RuntimeAccess::Get(r)).AppFocused();
}
ImFont *NativeFont(Runtime &r, FontHandle f)
{
    return dynamic_cast<Session &>(detail::RuntimeAccess::Get(r)).Font(f);
}
ImTextureRef NativeImage(Runtime &r, ImageHandle i)
{
    return dynamic_cast<Session &>(detail::RuntimeAccess::Get(r)).Texture(i);
}
std::unique_ptr<Runtime> BorrowContext(ImGuiContext *context)
{
    if (!context)
        throw std::invalid_argument("Borrowed native context is null");
    static std::atomic<std::uint64_t> identity{1ull << 63};
    const auto id = identity.fetch_add(1);
    return detail::RuntimeAccess::Borrow(std::make_unique<Session>(id, context), id);
}
} // namespace meldra::engine
namespace meldra::detail
{
std::unique_ptr<Engine> CreateEngine(std::uint64_t identity)
{
    return std::make_unique<engine::Session>(identity);
}
} // namespace meldra::detail
