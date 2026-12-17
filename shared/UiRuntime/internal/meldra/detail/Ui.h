#pragma once
#include <array>
#include <cstdint>
#include <meldra/runtime/Runtime.h>
#include <string_view>
#include <vector>
namespace meldra::ui
{
// These are private implementation capabilities, not a second public widget library.
// The active session is bound by the selected engine's FrameScope; no runtime registry exists.
struct Vec4
{
    float x = 0, y = 0, z = 0, w = 0;
    constexpr Vec4() = default;
    constexpr Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d)
    {
    }
};
inline Vec4 Unpack(Color color)
{
    const auto c = Channels(color);
    return {c.r, c.g, c.b, c.a};
}
inline Color Pack(Vec4 c)
{
    return meldra::Pack({c.x, c.y, c.z, c.w});
}
enum ColorRole
{
    Border,
    Button,
    ButtonActive,
    ButtonHovered,
    CheckMark,
    ChildBg,
    FrameBg,
    FrameBgActive,
    FrameBgHovered,
    Header,
    HeaderActive,
    HeaderHovered,
    NavCursor,
    PopupBg,
    ScrollbarBg,
    ScrollbarGrab,
    ScrollbarGrabActive,
    ScrollbarGrabHovered,
    Separator,
    SeparatorActive,
    SeparatorHovered,
    SliderGrab,
    SliderGrabActive,
    Text,
    TextDisabled,
    TextSelectedBg,
    WindowBg,
    ColorRoleCount
};
enum Metric
{
    FramePadding,
    GrabMinSize,
    ItemInnerSpacing,
    ItemSpacing,
    PopupBorderSize,
    PopupRounding,
    WindowPadding
};
struct Style
{
    float Alpha = 1, DisabledAlpha = .6f;
    float WindowBorderSize = 1, ChildBorderSize = 1, FrameBorderSize = 0, PopupBorderSize = 1;
    float WindowRounding = 0, ChildRounding = 0, FrameRounding = 0, PopupRounding = 0, ScrollbarSize = 14;
    Vec2 WindowPadding{8, 8}, FramePadding{4, 3}, ItemSpacing{8, 4}, ItemInnerSpacing{4, 4};
    std::array<Vec4, ColorRoleCount> Colors{};
    void ScaleSizes(float factor);
};
struct Viewport
{
    Vec2 Pos, WorkSize;
};
struct FrameState
{
    Vec2 MousePos;
    float DeltaTime = 0;
    bool AppFocusLost = false;
};
namespace session
{
int FrameIndex();
double Time();
FrameState State();
// Managed Runtime retains application focus between events; borrowed native hosts own their frame signal.
bool AppFocused(Runtime &runtime);
} // namespace session
namespace flow
{
// Local flow at the current cursor. No extra window, clipping, or input item.
class AllocationScope
{
  public:
    explicit AllocationScope(Vec2 sizePx);
    ~AllocationScope();
    AllocationScope(const AllocationScope &) = delete;
    AllocationScope &operator=(const AllocationScope &) = delete;

  private:
    Vec2 workMax_, contentMax_;
    float indent_, groupOffset_;
};
// A positioned child still participates in input, but must not enlarge its scroll owner.
class OverlayExtentScope
{
  public:
    OverlayExtentScope();
    ~OverlayExtentScope();
    OverlayExtentScope(const OverlayExtentScope &) = delete;
    OverlayExtentScope &operator=(const OverlayExtentScope &) = delete;

  private:
    Vec2 maximum_;
};
Vec2 Available();
Vec2 Cursor();
Vec2 ItemMin();
Vec2 ItemMax();
Vec2 ItemSize();
Vec2 SurfaceOrigin();
Vec2 SurfaceSize();
Viewport RootViewport();
Viewport CurrentViewport();
void Cursor(Vec2 screenPx);
void LocalCursor(Vec2 localPx);
void LocalX(float px);
void LocalY(float px);
void Reserve(Vec2 sizePx);
void Inline(float offset = 0, float gap = -1);
void Indent(float px);
void Unindent(float px);
void BeginGroup();
void EndGroup();
void BeginDisabled(bool disabled = true);
void EndDisabled();
void PushWrap(float localX = 0);
void PopWrap();
void PushId(const char *key);
void PushId(int key);
void PushInstance(const void *instance);
void PopId();
ControlId Id(const char *key);
void ScrollX(float px);
void ScrollY(float px);
void NextScroll(Vec2 px);
void NextWidth(float px);
void Text(const char *begin, const char *end = nullptr);
void Separator();
Vec2 MeasureText(const char *begin, const char *end = nullptr, bool hideId = false, float wrap = -1);
// Pure, borrowed line ranges for independently aligned text; uses the current font's wrapping rules.
std::vector<std::string_view> TextLines(std::string_view text, float wrapWidthPx = 0);
float TextHeight();
float FontSize();
float FieldHeight();
} // namespace flow
namespace appearance
{
Style Current();
Style Capture(Runtime &runtime);
void Apply(const Style &style);
Style Defaults(bool dark);
void Push(Metric metric, float value);
void Push(Metric metric, Vec2 value);
void Pop(int count = 1);
void PushColor(ColorRole role, Vec4 color);
void PushColor(ColorRole role, Color color);
void PopColor(int count = 1);
Vec4 GetColor(ColorRole role);
Color ColorWithAlpha(ColorRole role);
Color ColorWithAlpha(Vec4 color);
void PushFont(Runtime &runtime, FontHandle font, float sizePx);
void PopFont();
} // namespace appearance
namespace interaction
{
enum HoverOption : unsigned
{
    Default = 0,
    Tooltip = 1,
    Instant = 2,
    AllowDisabled = 4
};
enum EditOption : unsigned
{
    ReadOnly = 1,
    Password = 2,
    SubmitOnEnter = 4,
    Decimal = 8,
    Scientific = 16
};
bool Activate(const char *id, Vec2 size);
bool Select(const char *id, bool selected, Vec2 size);
bool Visible();
bool Active();
bool Disabled(); // Current inherited item policy; query before submitting an editor.
// Last text editor was deactivated by Escape; query immediately after Edit/EditHint.
bool EditCancelled();
// Visible keyboard/gamepad focus, not the remembered navigation destination after a mouse click.
// Never visible while the application is unfocused. Editing feedback uses Active() separately.
bool FocusVisible(Runtime &runtime);
bool Hovered(unsigned options = 0);
bool PointerDown(int button = 0);
void DefaultFocus();
bool Edit(const char *id, char *buffer, std::size_t capacity, unsigned options = 0);
bool EditHint(const char *id, const char *hint, char *buffer, std::size_t capacity, unsigned options = 0);
bool EditMultiline(const char *id, char *buffer, std::size_t capacity, Vec2 size, unsigned options = 0);
struct SliderResult
{
    bool changed = false;
    float start = 0, end = 0;
};
SliderResult Slider(const char *id, std::int64_t &value, std::int64_t minimum, std::int64_t maximum);
SliderResult Slider(const char *id, double &value, double minimum, double maximum);
// Low-level pointer plane: product owns all visual/color semantics.
Vec2 Pointer();
bool DragPlane(const char *id, Vec2 size, Vec2 &normalized);
} // namespace interaction
namespace overlay
{
bool BeginHint();
void EndHint();
} // namespace overlay
namespace paint
{
graphics::Canvas Current();
}
} // namespace meldra::ui
