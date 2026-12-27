# VioletUI 0.16.0 · Neutral runtime, input and drawing

[中文](api-runtime.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Construct Runtime first and destroy it last. Context, input and frames use one serial UI thread. End a FrameScope once to obtain owning RenderFrame data.
- Read DisplayMetrics from the current system window. Convert LU by DPI once. Pointer positions use drawing pixels; framebufferScale is separate from layout scaling.
- AddFont copies font data outside frames; AddImage takes CPU RGBA8. Handles belong to Runtime. Canvas/Drawing/ItemRef are frame-local; RenderFrame may be retained.
- Forward all input before BeginFrame. Apply hostEffects after End for cursor/IME and application input policy. The host owns windows, devices, submission, synchronization and Present.
- Canvas composes primitives, text, CPU images and AddTriangles meshes into the same RenderFrame. Painter draws in the current window; BackgroundCanvas draws the client-area background below all UI windows.
- For container custom content, get the origin with Draw().CursorPx() and reserve space with ReservePx(). Positions, clipping and line widths use drawing pixels; convert LU once using current DPI. Canvas does not advance layout.
- Drawing callbacks do not automatically provide clicking, dragging, focus or capture. New interactive widgets must reuse the owning engine mechanisms. Client-defined shaders, native GPU command callbacks and GPU texture import are not provided.

## meldra/core/Types.h

```cpp
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace meldra
{
struct Vec2
{
    float x = 0, y = 0;
    constexpr Vec2() = default;
    constexpr Vec2(float xValue, float yValue) : x(xValue), y(yValue)
    {
    }
    bool operator==(const Vec2 &) const = default;
};
// Packed RGBA8, little-endian byte order R,G,B,A, straight alpha.
struct Color
{
    std::uint32_t rgba = 0;
    constexpr Color() = default;
    constexpr Color(std::uint32_t packed) : rgba(packed)
    {
    }
    constexpr operator std::uint32_t() const
    {
        return rgba;
    }
    bool operator==(const Color &) const = default;
    friend constexpr bool operator==(Color a, std::uint32_t b)
    {
        return a.rgba == b;
    }
    friend constexpr bool operator==(std::uint32_t a, Color b)
    {
        return a == b.rgba;
    }
};
constexpr Color Rgba8(unsigned r, unsigned g, unsigned b, unsigned a = 255)
{
    return {(r & 255u) | ((g & 255u) << 8) | ((b & 255u) << 16) | ((a & 255u) << 24)};
}
struct Rgba
{
    float r = 0, g = 0, b = 0, a = 1;
};
inline Rgba Channels(Color c)
{
    const auto v = c.rgba;
    return {(v & 255) / 255.f, ((v >> 8) & 255) / 255.f, ((v >> 16) & 255) / 255.f,
            ((v >> 24) & 255) / 255.f};
}
inline Color Pack(Rgba c)
{
    const auto channel = [](float v) {
        return static_cast<unsigned>(std::lround(std::clamp(v, 0.f, 1.f) * 255));
    };
    return Rgba8(channel(c.r), channel(c.g), channel(c.b), channel(c.a));
}
using ControlId = std::uint64_t;
struct FontHandle
{
    std::uint64_t owner = 0;
    std::uint32_t slot = 0, generation = 0;
    explicit operator bool() const
    {
        return owner != 0 && generation != 0;
    }
    bool operator==(const FontHandle &) const = default;
};
struct ImageHandle
{
    std::uint64_t owner = 0;
    std::uint32_t slot = 0, generation = 0;
    explicit operator bool() const
    {
        return owner != 0 && generation != 0;
    }
    bool operator==(const ImageHandle &) const = default;
};
struct ItemRef
{
    std::uint64_t owner = 0, frame = 0;
    ControlId id = 0;
    explicit operator bool() const
    {
        return owner != 0 && frame != 0 && id != 0;
    }
    bool operator==(const ItemRef &) const = default;
};
} // namespace meldra
```

## meldra/display/Display.h

```cpp
#pragma once
#include <cmath>
#include <meldra/core/Types.h>
#include <stdexcept>
namespace meldra::display
{
// Values come from the host's current window, never from saved user preferences.
struct DisplayMetrics
{
    float dpi = 96;
    Vec2 clientSizePx{};
    Vec2 workAreaPx{};
};
class ScaleContext
{
  public:
    explicit ScaleContext(float dpi = 96) : scale_(dpi / 96.f)
    {
        if (!std::isfinite(dpi) || dpi <= 0)
            throw std::invalid_argument("Invalid system DPI");
    }
    float Factor() const
    {
        return scale_;
    }
    float Px(float lu) const
    {
        return lu * scale_;
    }
    Vec2 Px(float x, float y) const
    {
        return {Px(x), Px(y)};
    }
    float Lu(float px) const
    {
        return px / scale_;
    }

  private:
    float scale_;
};
} // namespace meldra::display
```

## meldra/geometry/Geometry.h

```cpp
#pragma once
#include <meldra/layout/Layout.h>

namespace meldra::geometry
{
using layout::Rect;
using layout::Size;

struct Point
{
    float x = 0, y = 0;
};

// Translation and a uniform scale. Screen coordinates are ImGui coordinates, not framebuffer pixels.
struct Transform
{
    Point origin;
    float scale = 1;

    Point ToScreen(Point local) const;
    Point ToLocal(Point screen) const;
    Rect ToScreen(Rect local) const;
    Transform At(Point localOrigin) const;
};

Rect Intersect(Rect a, Rect b);
bool Contains(Rect rect, Point point);
Size Fit(Size preferred, Size available);
Point Center(Size size, Rect available);
// Oversized content keeps a reachable portion visible; content that fits stays entirely inside.
Point Constrain(Point position, Size size, Rect available, float minimumVisible = 32);
} // namespace meldra::geometry
```

## meldra/graphics/Canvas.h

```cpp
#pragma once
#include "RenderFrame.h"
#include <memory>
#include <span>
namespace meldra::graphics
{
namespace detail
{
struct CanvasTarget;
struct CanvasAccess;
} // namespace detail
// Borrowed drawing surface for the current UI frame. Keep only within the drawing callback.
class Canvas
{
  public:
    Canvas(Canvas &&) noexcept = default;
    Canvas(const Canvas &) = default;
    Canvas &operator=(const Canvas &) = default;
    void PushClipRect(Vec2 min, Vec2 max, bool intersect = true);
    void PopClipRect();
    void AddRectFilled(Vec2 min, Vec2 max, Color color, float radius = 0);
    void AddRect(Vec2 min, Vec2 max, Color color, float radius = 0, float thickness = 1);
    void AddLine(Vec2 from, Vec2 to, Color color, float thickness = 1);
    void AddPolyline(std::span<const Vec2> points, Color color, bool closed = false, float thickness = 1);
    void AddCircle(Vec2 center, float radius, Color color, int segments = 0, float thickness = 1);
    void AddCircleFilled(Vec2 center, float radius, Color color, int segments = 0);
    void AddTriangle(Vec2 a, Vec2 b, Vec2 c, Color color, float thickness = 1);
    void AddRectGradient(Vec2 min, Vec2 max, Color topLeft, Color topRight, Color bottomRight,
                         Color bottomLeft);
    // Text measurement and drawing use the same font, pixel size and wrap width. A zero size
    // selects the current font size. The result is the text layout size in pixels.
    Vec2 MeasureText(const char *begin, const char *end = nullptr);
    Vec2 MeasureText(FontHandle font, float sizePx, const char *begin, const char *end = nullptr,
                     float wrapWidthPx = 0);
    void AddText(Vec2 position, Color color, const char *begin, const char *end = nullptr);
    void AddText(FontHandle font, float sizePx, Vec2 position, Color color, const char *begin,
                 const char *end = nullptr, float wrapWidthPx = 0);
    void AddImage(ImageHandle image, Vec2 min, Vec2 max, Vec2 uvMin = {0, 0}, Vec2 uvMax = {1, 1},
                  Color tint = Rgba8(255, 255, 255));
    void AddTriangles(ImageHandle image, std::span<const Vertex> triangleVertices);
    void PathArcTo(Vec2 center, float radius, float fromRadians, float toRadians, int segments = 0);
    void PathStroke(Color color, bool closed = false, float thickness = 1);
    // Pointer syntax keeps drawing code concise without exposing a native draw list.
    Canvas *operator->()
    {
        return this;
    }

  private:
    explicit Canvas(std::shared_ptr<detail::CanvasTarget> target) : target_(std::move(target))
    {
    }
    std::shared_ptr<detail::CanvasTarget> target_;
    friend struct detail::CanvasAccess;
};
} // namespace meldra::graphics
```

## meldra/graphics/Drawing.h

```cpp
#pragma once
#include <meldra/core/Types.h>
#include <memory>
#include <string_view>
namespace meldra::graphics
{
namespace detail
{
struct DrawingTarget;
struct DrawingAccess;
} // namespace detail
// Frame-local flow helpers for custom content. Dimensions with Px suffix are drawing pixels.
class Drawing
{
  public:
    Vec2 AvailablePx() const;
    Vec2 CursorPx() const;
    Vec2 ItemMinPx() const;
    Vec2 ItemMaxPx() const;
    void ReservePx(Vec2 size);
    void Inline(float offsetPx = 0, float gapPx = -1);
    void Gap();
    void ScrollToY(float offsetPx);
    void BeginDisabled(bool disabled = true);
    void EndDisabled();
    void PushWrap(float localXPx = 0);
    void PopWrap();
    void PushId(int value);
    void PushId(const char *key);
    void PopId();
    void Text(std::string_view text);

  private:
    explicit Drawing(std::shared_ptr<detail::DrawingTarget> target) : target_(std::move(target))
    {
    }
    std::shared_ptr<detail::DrawingTarget> target_;
    friend struct detail::DrawingAccess;
};
class DisabledScope
{
  public:
    DisabledScope(Drawing drawing, bool disabled = true) : drawing_(std::move(drawing))
    {
        drawing_.BeginDisabled(disabled);
    }
    ~DisabledScope()
    {
        drawing_.EndDisabled();
    }
    DisabledScope(const DisabledScope &) = delete;
    DisabledScope &operator=(const DisabledScope &) = delete;

  private:
    Drawing drawing_;
};
} // namespace meldra::graphics
```

## meldra/graphics/RenderFrame.h

```cpp
#pragma once
#include <cstddef>
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/input/Input.h>
#include <memory>
#include <vector>
namespace meldra::graphics
{
struct Vertex
{
    Vec2 position, uv;
    Color color;
};
struct TextureSnapshot
{
    ImageHandle image;
    std::uint64_t revision = 0;
    unsigned width = 0, height = 0;
    // Immutable RGBA8 CPU storage retained by the frame, including after Runtime destruction.
    std::shared_ptr<const std::vector<std::byte>> pixels;
};
struct DrawBatch
{
    geometry::Rect clipPx;
    ImageHandle image;
    std::uint32_t indexOffset = 0, indexCount = 0, vertexOffset = 0;
};
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<DrawBatch> batches;
};
// Complete, owning snapshot. No native UI/GPU pointers or callbacks; may outlive the next frame.
struct RenderFrame
{
    std::uint64_t owner = 0, number = 0;
    Vec2 displayOriginPx{}, displaySizePx{}, framebufferScale{1, 1};
    std::vector<Mesh> meshes;
    std::vector<TextureSnapshot> textures;
    input::HostEffects hostEffects;
    std::size_t VertexCount() const;
};
} // namespace meldra::graphics
```

## meldra/input/Input.h

```cpp
#pragma once
#include <meldra/core/Types.h>
#include <string>
#include <string_view>
#include <vector>
namespace meldra::input
{
enum class Key
{
    None,
    Tab,
    Left,
    Right,
    Up,
    Down,
    PageUp,
    PageDown,
    Home,
    End,
    Insert,
    Delete,
    Backspace,
    Space,
    Enter,
    Escape,
    Apostrophe,
    Comma,
    Minus,
    Period,
    Slash,
    Semicolon,
    Equal,
    LeftBracket,
    Backslash,
    RightBracket,
    GraveAccent,
    CapsLock,
    ScrollLock,
    NumLock,
    PrintScreen,
    Pause,
    Keypad0,
    Keypad1,
    Keypad2,
    Keypad3,
    Keypad4,
    Keypad5,
    Keypad6,
    Keypad7,
    Keypad8,
    Keypad9,
    KeypadDecimal,
    KeypadDivide,
    KeypadMultiply,
    KeypadSubtract,
    KeypadAdd,
    KeypadEnter,
    LeftShift,
    RightShift,
    LeftCtrl,
    RightCtrl,
    LeftAlt,
    RightAlt,
    LeftSuper,
    RightSuper,
    Menu,
    D0,
    D1,
    D2,
    D3,
    D4,
    D5,
    D6,
    D7,
    D8,
    D9,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    ModCtrl,
    ModShift,
    ModAlt,
    ModSuper
};
enum class EventType
{
    Pointer,
    Button,
    Wheel,
    Keyboard,
    Text,
    Focus
};
struct Event
{
    EventType type{};
    Vec2 vector{};
    Key key = Key::None;
    int button = 0;
    bool down = false;
    std::string text;
};
// UI-thread queue. All events, including text, own their payload until the frame consumes it.
class InputQueue
{
  public:
    void Pointer(Vec2 pixels)
    {
        events_.push_back({EventType::Pointer, pixels});
    }
    void Button(int index, bool down);
    void Wheel(Vec2 delta)
    {
        events_.push_back({EventType::Wheel, delta});
    }
    void Keyboard(Key key, bool down);
    void Text(std::string_view utf8);
    // Focus loss cancels held input and pending engine events preceding it, including trickled text/clicks.
    void Focus(bool focused)
    {
        Event e;
        e.type = EventType::Focus;
        e.down = focused;
        events_.push_back(e);
    }
    std::vector<Event> Take();
    // Consume in order, exchanging storage with a caller-owned reusable buffer.
    // Previous destination events are discarded; their capacity returns to this queue.
    void Take(std::vector<Event> &destination);

  private:
    std::vector<Event> events_;
};
enum class Cursor
{
    Arrow,
    Text,
    ResizeAll,
    ResizeVertical,
    ResizeHorizontal,
    ResizeDiagonal1,
    ResizeDiagonal2,
    Hand,
    Forbidden,
    Hidden
};
struct HostEffects
{
    bool wantsPointer = false, wantsKeyboard = false, wantsText = false;
    bool bindingCapture = false, bindingInputBlocked = false;
    Cursor cursor = Cursor::Arrow;
    bool imeVisible = false;
    Vec2 imePositionPx{};
    float imeLineHeightPx = 0;
};
} // namespace meldra::input
```

## meldra/runtime/Runtime.h

```cpp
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
```

## meldra/runtime/PlatformServices.h

```cpp
#pragma once
#include <functional>
#include <string>
#include <string_view>
namespace meldra
{
// Callbacks execute synchronously on the Runtime thread.
// A missing callback is a no-op/empty read. Operational errors throw to the UI call boundary.
struct PlatformServices
{
    std::function<std::string()> readClipboard;
    std::function<void(std::string_view)> writeClipboard;
};
}
```

## meldra/input/Binding.h

```cpp
#pragma once
#include "Input.h"
#include <array>
#include <optional>
#include <variant>

namespace meldra::input
{
enum class MouseButton
{
    Left,
    Right,
    Middle,
    X1,
    X2
};
enum class Modifiers : unsigned
{
    None = 0,
    Ctrl = 1,
    Shift = 2,
    Alt = 4,
    Super = 8
};
constexpr Modifiers operator|(Modifiers a, Modifiers b)
{
    return static_cast<Modifiers>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}
constexpr bool Contains(Modifiers value, Modifiers flag)
{
    return (static_cast<unsigned>(value) & static_cast<unsigned>(flag)) != 0;
}
struct Binding
{
    std::variant<Key, MouseButton> trigger = Key::None;
    Modifiers modifiers = Modifiers::None;
    auto operator<=>(const Binding &) const = default;
};
// Snapshot of the engine's processed input, not the host queue. Never use Text events as keys.
struct State
{
    std::array<bool, static_cast<std::size_t>(Key::ModSuper) + 1> keys{};
    std::array<bool, 5> mouse{};
    bool focused = true;
    bool textEditing = false;
    bool bindingCapture = false;
    bool bindingInputBlocked = false; // Includes the release barrier after capture/clear/cancel.
    bool Down(Key key) const;
    bool Down(MouseButton button) const;
    bool AnyDown() const;
    Modifiers HeldModifiers() const;
};
Modifiers Modifier(Key key);
bool Valid(const Binding &binding);
// Strict modifier matching. Returns false while unfocused or capture input is being drained.
bool Matches(const Binding &binding, const State &state);
// Stable, locale-independent configuration identifiers; invalid/unknown input is rejected.
std::string_view KeyIdentifier(Key key);
std::string BindingIdentifier(const Binding &binding);
std::optional<Binding> ParseBinding(std::string_view identifier);
} // namespace meldra::input
```
