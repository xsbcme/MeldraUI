#include <imgui.h>
#include <imgui_internal.h>
#include <meldra/detail/Engine.h>
#include <meldra/detail/Ui.h>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>
namespace meldra::ui
{
namespace
{
ImVec4 Native(Vec4 v)
{
    return {v.x, v.y, v.z, v.w};
}
Vec4 Neutral(ImVec4 v)
{
    return {v.x, v.y, v.z, v.w};
}
ImGuiCol Native(ColorRole role)
{
    switch (role)
    {
    case ColorRole::Border:
        return ImGuiCol_Border;
    case ColorRole::Button:
        return ImGuiCol_Button;
    case ColorRole::ButtonActive:
        return ImGuiCol_ButtonActive;
    case ColorRole::ButtonHovered:
        return ImGuiCol_ButtonHovered;
    case ColorRole::CheckMark:
        return ImGuiCol_CheckMark;
    case ColorRole::ChildBg:
        return ImGuiCol_ChildBg;
    case ColorRole::FrameBg:
        return ImGuiCol_FrameBg;
    case ColorRole::FrameBgActive:
        return ImGuiCol_FrameBgActive;
    case ColorRole::FrameBgHovered:
        return ImGuiCol_FrameBgHovered;
    case ColorRole::Header:
        return ImGuiCol_Header;
    case ColorRole::HeaderActive:
        return ImGuiCol_HeaderActive;
    case ColorRole::HeaderHovered:
        return ImGuiCol_HeaderHovered;
    case ColorRole::NavCursor:
        return ImGuiCol_NavCursor;
    case ColorRole::PopupBg:
        return ImGuiCol_PopupBg;
    case ColorRole::ScrollbarBg:
        return ImGuiCol_ScrollbarBg;
    case ColorRole::ScrollbarGrab:
        return ImGuiCol_ScrollbarGrab;
    case ColorRole::ScrollbarGrabActive:
        return ImGuiCol_ScrollbarGrabActive;
    case ColorRole::ScrollbarGrabHovered:
        return ImGuiCol_ScrollbarGrabHovered;
    case ColorRole::Separator:
        return ImGuiCol_Separator;
    case ColorRole::SeparatorActive:
        return ImGuiCol_SeparatorActive;
    case ColorRole::SeparatorHovered:
        return ImGuiCol_SeparatorHovered;
    case ColorRole::SliderGrab:
        return ImGuiCol_SliderGrab;
    case ColorRole::SliderGrabActive:
        return ImGuiCol_SliderGrabActive;
    case ColorRole::Text:
        return ImGuiCol_Text;
    case ColorRole::TextDisabled:
        return ImGuiCol_TextDisabled;
    case ColorRole::TextSelectedBg:
        return ImGuiCol_TextSelectedBg;
    case ColorRole::WindowBg:
        return ImGuiCol_WindowBg;
    default:
        throw std::invalid_argument("Unknown color role");
    }
}
ImGuiStyleVar Native(Metric metric)
{
    switch (metric)
    {
    case Metric::FramePadding:
        return ImGuiStyleVar_FramePadding;
    case Metric::GrabMinSize:
        return ImGuiStyleVar_GrabMinSize;
    case Metric::ItemInnerSpacing:
        return ImGuiStyleVar_ItemInnerSpacing;
    case Metric::ItemSpacing:
        return ImGuiStyleVar_ItemSpacing;
    case Metric::PopupBorderSize:
        return ImGuiStyleVar_PopupBorderSize;
    case Metric::PopupRounding:
        return ImGuiStyleVar_PopupRounding;
    case Metric::WindowPadding:
        return ImGuiStyleVar_WindowPadding;
    default:
        throw std::invalid_argument("Unknown style metric");
    }
}
Style Read(const ImGuiStyle &source)
{
    Style result;
    result.Alpha = source.Alpha;
    result.DisabledAlpha = source.DisabledAlpha;
    result.WindowBorderSize = source.WindowBorderSize;
    result.ChildBorderSize = source.ChildBorderSize;
    result.FrameBorderSize = source.FrameBorderSize;
    result.PopupBorderSize = source.PopupBorderSize;
    result.WindowRounding = source.WindowRounding;
    result.ChildRounding = source.ChildRounding;
    result.FrameRounding = source.FrameRounding;
    result.PopupRounding = source.PopupRounding;
    result.ScrollbarSize = source.ScrollbarSize;
    result.WindowPadding = source.WindowPadding;
    result.FramePadding = source.FramePadding;
    result.ItemSpacing = source.ItemSpacing;
    result.ItemInnerSpacing = source.ItemInnerSpacing;
    for (unsigned i = 0; i < ColorRoleCount; ++i)
        result.Colors[i] = Neutral(source.Colors[Native(static_cast<ColorRole>(i))]);
    return result;
}
ImGuiInputTextFlags EditFlags(unsigned options)
{
    using namespace interaction;
    return ((options & ReadOnly) ? ImGuiInputTextFlags_ReadOnly : 0) |
           ((options & Password) ? ImGuiInputTextFlags_Password : 0) |
           ((options & SubmitOnEnter) ? ImGuiInputTextFlags_EnterReturnsTrue : 0) |
           ((options & Decimal) ? ImGuiInputTextFlags_CharsDecimal : 0) |
           ((options & Scientific) ? ImGuiInputTextFlags_CharsScientific : 0);
}
} // namespace
void Style::ScaleSizes(float f)
{
    WindowBorderSize *= f;
    ChildBorderSize *= f;
    FrameBorderSize *= f;
    PopupBorderSize *= f;
    WindowRounding *= f;
    ChildRounding *= f;
    FrameRounding *= f;
    PopupRounding *= f;
    ScrollbarSize *= f;
    for (auto *v : {&WindowPadding, &FramePadding, &ItemSpacing, &ItemInnerSpacing})
    {
        v->x *= f;
        v->y *= f;
    }
}
namespace session
{
int FrameIndex()
{
    return ImGui::GetFrameCount();
}
double Time()
{
    return ImGui::GetTime();
}
FrameState State()
{
    const auto &io = ImGui::GetIO();
    return {io.MousePos, io.DeltaTime, io.AppFocusLost};
}
bool AppFocused(Runtime &runtime)
{
    return engine::AppFocused(runtime);
}
} // namespace session
namespace flow
{
AllocationScope::AllocationScope(Vec2 sizePx)
{
    auto &window = *ImGui::GetCurrentWindow();
    auto &dc = window.DC;
    workMax_ = window.WorkRect.Max;
    contentMax_ = window.ContentRegionRect.Max;
    indent_ = dc.Indent.x;
    groupOffset_ = dc.GroupOffset.x;
    // Native flow reads WorkRect in a grid and ContentRegionRect elsewhere. Both must
    // describe the same assigned space, including when a child starts another grid.
    window.WorkRect.Max = window.ContentRegionRect.Max = {dc.CursorPos.x + sizePx.x, dc.CursorPos.y + sizePx.y};
    dc.Indent.x = dc.CursorPos.x - window.Pos.x - dc.ColumnsOffset.x;
    dc.GroupOffset.x = dc.Indent.x + window.Scroll.x;
}
AllocationScope::~AllocationScope()
{
    auto &window = *ImGui::GetCurrentWindow();
    window.WorkRect.Max = workMax_;
    window.ContentRegionRect.Max = contentMax_;
    window.DC.Indent.x = indent_;
    window.DC.GroupOffset.x = groupOffset_;
}
OverlayExtentScope::OverlayExtentScope() : maximum_(ImGui::GetCurrentWindow()->DC.CursorMaxPos)
{
}
OverlayExtentScope::~OverlayExtentScope()
{
    ImGui::GetCurrentWindow()->DC.CursorMaxPos = maximum_;
}
Vec2 Available()
{
    return ImGui::GetContentRegionAvail();
}
Vec2 Cursor()
{
    return ImGui::GetCursorScreenPos();
}
Vec2 ItemMin()
{
    return ImGui::GetItemRectMin();
}
Vec2 ItemMax()
{
    return ImGui::GetItemRectMax();
}
Vec2 ItemSize()
{
    return ImGui::GetItemRectSize();
}
Vec2 SurfaceOrigin()
{
    return ImGui::GetWindowPos();
}
Vec2 SurfaceSize()
{
    return ImGui::GetWindowSize();
}
Viewport RootViewport()
{
    auto *v = ImGui::GetMainViewport();
    return {v->Pos, v->WorkSize};
}
Viewport CurrentViewport()
{
    auto *v = ImGui::GetWindowViewport();
    return {v->Pos, v->WorkSize};
}
void Cursor(Vec2 v)
{
    ImGui::SetCursorScreenPos(v);
}
void LocalCursor(Vec2 v)
{
    ImGui::SetCursorPos(v);
}
void LocalX(float v)
{
    ImGui::SetCursorPosX(v);
}
void LocalY(float v)
{
    ImGui::SetCursorPosY(v);
}
void Reserve(Vec2 v)
{
    ImGui::Dummy(v);
}
void Inline(float x, float gap)
{
    ImGui::SameLine(x, gap);
}
void Indent(float v)
{
    ImGui::Indent(v);
}
void Unindent(float v)
{
    ImGui::Unindent(v);
}
void BeginGroup()
{
    ImGui::BeginGroup();
}
void EndGroup()
{
    ImGui::EndGroup();
}
void BeginDisabled(bool v)
{
    ImGui::BeginDisabled(v);
}
void EndDisabled()
{
    ImGui::EndDisabled();
}
void PushWrap(float v)
{
    ImGui::PushTextWrapPos(v);
}
void PopWrap()
{
    ImGui::PopTextWrapPos();
}
void PushId(const char *v)
{
    ImGui::PushID(v);
}
void PushId(int v)
{
    ImGui::PushID(v);
}
void PushInstance(const void *v)
{
    ImGui::PushID(v);
}
void PopId()
{
    ImGui::PopID();
}
ControlId Id(const char *v)
{
    return ImGui::GetID(v);
}
void ScrollX(float v)
{
    ImGui::SetScrollX(v);
}
void ScrollY(float v)
{
    ImGui::SetScrollY(v);
}
void NextScroll(Vec2 v)
{
    ImGui::SetNextWindowScroll(v);
}
void NextWidth(float v)
{
    ImGui::SetNextItemWidth(v);
}
void Text(const char *a, const char *b)
{
    ImGui::TextUnformatted(a, b);
}
void Separator()
{
    ImGui::Separator();
}
Vec2 MeasureText(const char *a, const char *b, bool hide, float wrap)
{
    return ImGui::CalcTextSize(a, b, hide, wrap);
}
std::vector<std::string_view> TextLines(std::string_view text, float wrapWidthPx)
{
    std::vector<std::string_view> lines;
    while (!text.empty())
    {
        const char *begin = text.data(), *end = begin + text.size();
        const auto newline = text.find('\n');
        const char *lineEnd = newline == std::string_view::npos ? end : begin + newline;
        const char *next = lineEnd == end ? end : lineEnd + 1;
        if (wrapWidthPx > 0)
        {
            const char *wrap =
                ImGui::GetFont()->CalcWordWrapPosition(ImGui::GetFontSize(), begin, end, wrapWidthPx);
            // A width below one glyph still consumes one complete UTF-8 code point.
            while (wrap < end && (static_cast<unsigned char>(*wrap) & 0xc0) == 0x80)
                ++wrap;
            if (wrap < lineEnd)
            {
                lineEnd = wrap;
                next = lineEnd;
                while (next < end && (*next == ' ' || *next == '\t'))
                    ++next;
                if (next < end && *next == '\n')
                    ++next;
            }
        }
        lines.emplace_back(begin, lineEnd);
        text.remove_prefix(static_cast<size_t>(next - begin));
    }
    return lines;
}
float TextHeight()
{
    return ImGui::GetTextLineHeight();
}
float FontSize()
{
    return ImGui::GetFontSize();
}
float FieldHeight()
{
    return ImGui::GetFrameHeight();
}
} // namespace flow
namespace appearance
{
Style Current()
{
    return Read(ImGui::GetStyle());
}
Style Capture(Runtime &runtime)
{
    if (!meldra::detail::RuntimeAccess::Get(runtime).InFrame())
        throw std::logic_error("Draw components inside their Runtime frame");
    return Current();
}
void Apply(const Style &source)
{
    auto &target = ImGui::GetStyle();
    target.Alpha = source.Alpha;
    target.DisabledAlpha = source.DisabledAlpha;
    target.WindowBorderSize = source.WindowBorderSize;
    target.ChildBorderSize = source.ChildBorderSize;
    target.FrameBorderSize = source.FrameBorderSize;
    target.PopupBorderSize = source.PopupBorderSize;
    target.WindowRounding = source.WindowRounding;
    target.ChildRounding = source.ChildRounding;
    target.FrameRounding = source.FrameRounding;
    target.PopupRounding = source.PopupRounding;
    target.ScrollbarSize = source.ScrollbarSize;
    target.WindowPadding = source.WindowPadding;
    target.FramePadding = source.FramePadding;
    target.ItemSpacing = source.ItemSpacing;
    target.ItemInnerSpacing = source.ItemInnerSpacing;
    for (unsigned i = 0; i < ColorRoleCount; ++i)
        target.Colors[Native(static_cast<ColorRole>(i))] = Native(source.Colors[i]);
}
Style Defaults(bool dark)
{
    ImGuiStyle s;
    if (dark)
        ImGui::StyleColorsDark(&s);
    else
        ImGui::StyleColorsLight(&s);
    return Read(s);
}
void Push(Metric m, float v)
{
    ImGui::PushStyleVar(Native(m), v);
}
void Push(Metric m, Vec2 v)
{
    ImGui::PushStyleVar(Native(m), v);
}
void Pop(int n)
{
    ImGui::PopStyleVar(n);
}
void PushColor(ColorRole r, Vec4 c)
{
    ImGui::PushStyleColor(Native(r), Native(c));
}
void PushColor(ColorRole r, Color c)
{
    ImGui::PushStyleColor(Native(r), static_cast<ImU32>(c));
}
void PopColor(int n)
{
    ImGui::PopStyleColor(n);
}
Vec4 GetColor(ColorRole r)
{
    return Neutral(ImGui::GetStyleColorVec4(Native(r)));
}
Color ColorWithAlpha(ColorRole r)
{
    return ImGui::GetColorU32(Native(r));
}
Color ColorWithAlpha(Vec4 c)
{
    return ImGui::GetColorU32(Native(c));
}
void PushFont(Runtime &runtime, FontHandle font, float size)
{
    ImGui::PushFont(engine::NativeFont(runtime, font), size);
}
void PopFont()
{
    ImGui::PopFont();
}
} // namespace appearance
namespace interaction
{
bool Activate(const char *id, Vec2 size)
{
    return ImGui::Button(id, size);
}
bool Select(const char *id, bool selected, Vec2 size)
{
    return ImGui::Selectable(id, selected, ImGuiSelectableFlags_NoAutoClosePopups, size);
}
bool Visible()
{
    return ImGui::IsItemVisible();
}
bool Active()
{
    return ImGui::IsItemActive();
}
bool EditCancelled()
{
    return ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
}
bool Disabled()
{
    return (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
}
bool FocusVisible(Runtime &runtime)
{
    const auto &g = *GImGui;
    return session::AppFocused(runtime) && ImGui::IsItemFocused() && g.NavCursorVisible &&
           !g.CurrentWindow->DC.NavHideHighlightOneFrame &&
           !(g.LastItemData.ItemFlags & (static_cast<int>(ImGuiItemFlags_NoNav) | static_cast<int>(ImGuiItemFlags_Disabled)));
}
bool Hovered(unsigned o)
{
    const auto flags = ((o & Tooltip) ? ImGuiHoveredFlags_ForTooltip : 0) |
                       ((o & Instant) ? ImGuiHoveredFlags_DelayNone : 0) |
                       ((o & AllowDisabled) ? ImGuiHoveredFlags_AllowWhenDisabled : 0);
    return ImGui::IsItemHovered(flags);
}
bool PointerDown(int b)
{
    return ImGui::IsMouseDown(b);
}
void DefaultFocus()
{
    ImGui::SetItemDefaultFocus();
}
bool Edit(const char *id, char *b, std::size_t n, unsigned o)
{
    return ImGui::InputText(id, b, n, EditFlags(o));
}
bool EditHint(const char *id, const char *hint, char *b, std::size_t n, unsigned o)
{
    return ImGui::InputTextWithHint(id, hint, b, n, EditFlags(o));
}
bool EditMultiline(const char *id, char *b, std::size_t n, Vec2 size, unsigned o)
{
    return ImGui::InputTextMultiline(id, b, n, size, EditFlags(o));
}
namespace
{
SliderResult Axis(bool changed, bool discrete, double range)
{
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    // Native slider behaviour reserves two physical pixels and a half grab at each end.
    const float length = std::max(0.f, b.x - a.x - 4);
    float grab = ImGui::GetStyle().GrabMinSize;
    if (discrete)
        grab = std::max(grab, length / (static_cast<float>(range) + 1));
    grab = std::min(grab, length);
    return {changed, a.x + 2 + grab / 2, b.x - 2 - grab / 2};
}
} // namespace
SliderResult Slider(const char *id, std::int64_t &v, std::int64_t a, std::int64_t b)
{
    const bool changed = ImGui::SliderScalar(id, ImGuiDataType_S64, &v, &a, &b, "%lld",
                                             ImGuiSliderFlags_NoInput | ImGuiSliderFlags_NoRoundToFormat);
    return Axis(changed, true, static_cast<double>(b) - static_cast<double>(a));
}
SliderResult Slider(const char *id, double &v, double a, double b)
{
    const bool changed = ImGui::SliderScalar(id, ImGuiDataType_Double, &v, &a, &b, "%.2f",
                                             ImGuiSliderFlags_NoInput | ImGuiSliderFlags_NoRoundToFormat);
    return Axis(changed, false, b - a);
}
Vec2 Pointer()
{
    return ImGui::GetIO().MousePos;
}
bool DragPlane(const char *id, Vec2 size, Vec2 &value)
{
    // Registered item/active ownership preserve root dragging, clipping, navigation and disabled semantics.
    ImGui::InvisibleButton(id, size);
    if (!ImGui::IsItemActive() || !ImGui::IsMouseDown(0))
        return false;
    const auto min = ImGui::GetItemRectMin();
    const auto p = ImGui::GetIO().MousePos;
    value = {std::clamp((p.x - min.x) / std::max(1.f, size.x), 0.f, 1.f),
             std::clamp((p.y - min.y) / std::max(1.f, size.y), 0.f, 1.f)};
    return true;
}
} // namespace interaction
namespace overlay
{
bool BeginHint()
{
    return ImGui::BeginTooltip();
}
void EndHint()
{
    ImGui::EndTooltip();
}
} // namespace overlay
namespace paint
{
graphics::Canvas Current()
{
    return engine::NativeCanvas(*ImGui::GetWindowDrawList());
}
} // namespace paint
} // namespace meldra::ui
