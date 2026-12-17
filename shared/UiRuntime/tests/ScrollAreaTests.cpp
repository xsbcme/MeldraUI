#include <algorithm>
#include <cmath>
#include <functional>
#include <imgui.h>
#include <meldra/containers/ScrollArea.h>
#include <meldra/containers/Scrollbar.h>
#include <meldra/engine/NativeAccess.h>
#include <meldra/layout/AutoResizer.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace
{
using namespace meldra;
using namespace meldra::containers;
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
bool Near(float a, float b, float tolerance = 1.1f)
{
    return std::abs(a - b) <= tolerance;
}
geometry::Point Center(geometry::Rect rect)
{
    return {rect.x + rect.width * .5f, rect.y + rect.height * .5f};
}
class Fixture
{
  public:
    std::unique_ptr<Runtime> nativeRuntime;
    Fixture()
    {
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1400, 1000};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        runtime = std::make_unique<ContainerRuntime>(*nativeRuntime);
    }
    ~Fixture()
    {
        runtime.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Body()
    {
        if (omitArea)
            return;
        const display::ScaleContext scale(dpi);
        ImGui::BeginDisabled(disabled);
        {
            ScrollArea area(*runtime, "area", viewport, scale, options);
            snapshot = area.Snapshot();
            area.PrepareBar(ScrollAxis::Horizontal, thickness, inset, minimum);
            area.PrepareBar(ScrollAxis::Vertical, thickness, inset, minimum);
            if (content)
                content(area);
            else
            {
                const auto start = ImGui::GetCursorScreenPos();
                if (overlapButton)
                {
                    ImGui::SetCursorScreenPos({ImGui::GetWindowPos().x + scale.Px(viewport.width - 32),
                                               ImGui::GetWindowPos().y + scale.Px(4)});
                    if (ImGui::Button("##underlay", scale.Px(32, 100)))
                        ++clicks;
                    ImGui::SetCursorScreenPos({ImGui::GetWindowPos().x + scale.Px(4),
                                               ImGui::GetWindowPos().y + scale.Px(viewport.height - 32)});
                    if (ImGui::Button("##horizontal-underlay", scale.Px(100, 32)))
                        ++clicks;
                    ImGui::SetCursorScreenPos(start);
                }
                ImGui::Dummy(scale.Px(contentSize.width, contentSize.height));
            }
            const auto cursor = ImGui::GetCursorScreenPos();
            const auto vertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
            const auto clipMin = ImGui::GetWindowDrawList()->GetClipRectMin();
            const auto clipMax = ImGui::GetWindowDrawList()->GetClipRectMax();
            if (!omitX)
                horizontal = area.Bar(ScrollAxis::Horizontal, thickness, inset, minimum);
            if (!omitY)
                vertical = area.Bar(ScrollAxis::Vertical, thickness, inset, minimum);
            Require(ImGui::GetCursorScreenPos().x == cursor.x && ImGui::GetCursorScreenPos().y == cursor.y,
                    "Bars add no cursor/layout occupation");
            Require(ImGui::GetWindowDrawList()->VtxBuffer.Size == vertices,
                    "Shared scrollbar adds no visible geometry");
            Require(ImGui::GetWindowDrawList()->GetClipRectMin().x == clipMin.x &&
                        ImGui::GetWindowDrawList()->GetClipRectMax().y == clipMax.y,
                    "Scrollbar suppression restores the draw clip");
            metrics = area.Metrics();
            if (scrollRequest)
            {
                area.ScrollTo(target);
                scrollRequest = false;
            }
        }
        ImGui::EndDisabled();
    }
    void Frame()
    {
        ImGui::NewFrame();
        const display::ScaleContext scale(dpi);
        if (foreign)
        {
            ImGui::SetNextWindowPos({40, 40});
            ImGui::SetNextWindowSize({1000, 850});
            ImGui::Begin("host", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoMove);
            if (draw)
                draw();
            else
                Body();
            ImGui::End();
        }
        else
        {
            WindowSpec spec{{800, 600}};
            spec.movable = false;
            WindowContainer root(
                *runtime, "root", placement, spec,
                {{0, 0, 1400 / scale.Factor(), 1000 / scale.Factor()}, {{0, 0}, scale.Factor()}});
            if (draw)
                draw();
            else
                Body();
        }
        if (cover)
        {
            ImGui::SetNextWindowPos({vertical.track.x - 25, vertical.track.y});
            ImGui::SetNextWindowSize({150, 160});
            ImGui::Begin("cover", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings);
            ImGui::Button("cover-button", {100, 100});
            ImGui::End();
        }
        ImGui::Render();
    }
    void Warm()
    {
        Frame();
        Frame();
    }
    void Move(geometry::Point point)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame();
    }
    void Press(geometry::Point point)
    {
        Move(point);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        Frame();
    }
    void Release()
    {
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        Frame();
    }
    void Wheel(float x, float y)
    {
        ImGui::GetIO().AddMouseWheelEvent(x, y);
        Frame();
    }
    void Scroll(geometry::Point offset)
    {
        target = offset;
        scrollRequest = true;
        Frame();
        Frame();
    }
    std::unique_ptr<ContainerRuntime> runtime;
    Placement placement;
    ContainerSnapshot snapshot;
    ScrollMetrics metrics;
    ScrollbarGeometry horizontal, vertical;
    ScrollAreaOptions options{true, true};
    geometry::Size viewport{240, 180}, contentSize{500, 700};
    geometry::Point target;
    float dpi = 96, thickness = 6, inset = 2, minimum = 24;
    bool foreign = false, disabled = false, omitArea = false, omitX = false, omitY = false;
    bool overlapButton = false, scrollRequest = false, cover = false;
    int clicks = 0;
    std::function<void(ScrollArea &)> content;
    std::function<void()> draw;
};

void MetricsAndScaleTests()
{
    for (bool foreign : {false, true})
    {
        Fixture f;
        f.foreign = foreign;
        f.Warm();
        Require(Near(f.metrics.viewport.width, 240) && Near(f.metrics.viewport.height, 180),
                "Overlay reserves no horizontal or vertical gutter");
        Require(Near(f.metrics.content.width, 500) && Near(f.metrics.content.height, 700),
                "Current CursorMaxPos measures content without duplicated ItemSpacing subtraction");
        Require(Near(f.metrics.maximum.x, 260) && Near(f.metrics.maximum.y, 520),
                "Both axes expose LU limits");
        f.Scroll({90, 120});
        Require(Near(f.metrics.offset.x, 90) && Near(f.metrics.offset.y, 120),
                "ScrollTo uses native next-frame targets");
        for (float dpi : {96.f, 144.f, 96.f})
        {
            f.dpi = dpi;
            f.Frame();
            Require(Near(f.snapshot.geometry.size.width, 240) && Near(f.metrics.content.width, 500) &&
                        Near(f.metrics.viewport.height, 180),
                    "96/144/96 uses LU exactly once");
            Require(Near(f.vertical.track.width, 6 * dpi / 96), "Track screen geometry follows DPI");
            Require(Near(f.metrics.offset.y, 120), "DPI roundtrip preserves logical native offset");
        }
        f.contentSize = {240, 180};
        f.Frame();
        Require(!f.horizontal.visible && !f.vertical.visible && f.metrics.maximum.x == 0 &&
                    f.metrics.maximum.y == 0 && f.metrics.offset.x == 0 && f.metrics.offset.y == 0,
                "Exact fit after shrinking hides bars and clamps both offsets in the same frame");
        f.contentSize = {239, 179};
        f.Frame();
        Require(!f.vertical.visible && !f.horizontal.visible, "Fitting content never gets phantom bars");
        f.contentSize = {241, 181};
        f.Frame();
        Require(f.vertical.visible && f.horizontal.visible && Near(f.metrics.maximum.y, 1),
                "One LU overflow is measured immediately without requiring previous-frame content");
    }
}
void OverlayInputTests()
{
    for (auto axis : {ScrollAxis::Horizontal, ScrollAxis::Vertical})
    {
        Fixture f;
        f.overlapButton = true;
        f.Warm();
        f.thickness = 18; // Change on the click frame; PrepareBar must reserve the expanded track.
        f.inset = 4;
        auto bar = axis == ScrollAxis::Vertical ? f.vertical : f.horizontal;
        auto point = Center(bar.thumb);
        if (axis == ScrollAxis::Vertical)
            point.x -= 8;
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        f.Frame();
        bar = axis == ScrollAxis::Vertical ? f.vertical : f.horizontal;
        Require(bar.held && ImGui::IsAnyItemActive(),
                "Native overlay claims active ID before overlapping content");
        if (axis == ScrollAxis::Vertical)
            f.Move({point.x + 350, point.y + 800});
        else
            f.Move({point.x + 800, point.y + 350});
        f.Frame();
        Require(axis == ScrollAxis::Vertical ? f.metrics.offset.y > 400 : f.metrics.offset.x > 200,
                "Scrollbar drag continues outside its native child using native capture");
        f.Release();
        Require(f.clicks == 0 && !ImGui::IsAnyItemActive(),
                "Overlay release does not activate underlying button");
    }
    Fixture f;
    f.overlapButton = true;
    f.Warm();
    f.Press(Center(f.vertical.thumb));
    f.Release();
    Require(f.clicks == 0, "A plain click over thumb never clicks through to native content");
    f.cover = true;
    f.Warm();
    f.Press(Center(f.vertical.thumb));
    Require(!f.vertical.held, "Foreign host window retains input priority over overlay scrollbar");
    f.Release();
}
void DpiOriginAndReadOnlyMetricsTests()
{
    for (bool foreign : {false, true})
    {
        Fixture f;
        f.foreign = foreign;
        f.Warm();
        f.Scroll({90, 520});
        geometry::Point first, second;
        geometry::Size availability;
        bool queryBeforeContent = true;
        f.content = [&](ScrollArea &area) {
            const display::ScaleContext scale(f.dpi);
            const auto start = ImGui::GetCursorScreenPos();
            if (queryBeforeContent)
                (void)area.Metrics();
            const auto available = ImGui::GetContentRegionAvail();
            availability = {scale.Lu(available.x), scale.Lu(available.y)};
            const auto origin = ImGui::GetWindowPos();
            first = {scale.Lu(start.x - origin.x), scale.Lu(start.y - origin.y)};
            ImGui::Dummy(scale.Px(500, 10));
            const auto next = ImGui::GetCursorScreenPos();
            second = {scale.Lu(next.x - origin.x), scale.Lu(next.y - origin.y)};
            ImGui::SetCursorScreenPos(start);
            ImGui::Dummy(scale.Px(500, 700));
        };
        for (float dpi : {96.f, 144.f, 96.f})
        {
            f.dpi = dpi;
            f.Frame();
            Require(Near(f.metrics.offset.x, 90) && Near(f.metrics.offset.y, 520),
                    "DPI roundtrip preserves the bottom offset before native Begin can clamp old pixels");
            Require(Near(first.x, -90) && Near(second.x, -90) && Near(availability.width, 240),
                    "DPI first-frame content origin, next-line indent and available width share one scroll "
                    "origin");
            Require(Near(f.metrics.content.width, 500) && Near(f.metrics.content.height, 700),
                    "DPI origin adjustment does not alter actual content metrics");
        }
        f.options.horizontal = false;
        f.Frame();
        Require(Near(first.x, 0) && Near(second.x, 0) && Near(availability.width, 240) &&
                    f.metrics.offset.x == 0 && Near(f.metrics.content.width, 500),
                "Disabling horizontal scrolling translates all native layout origins together");
        queryBeforeContent = false;
    }
}
void CancellationTests()
{
    for (int mode = 0; mode < 7; ++mode)
    {
        Fixture f;
        f.Warm();
        f.Press(Center(f.vertical.thumb));
        Require(f.vertical.held, "Test starts with native scrollbar capture");
        if (mode == 0)
            f.disabled = true;
        if (mode == 1)
            f.omitY = true;
        if (mode == 2)
            f.omitArea = true;
        if (mode == 3)
            ImGui::GetIO().AddFocusEvent(false);
        if (mode == 4)
            f.contentSize = {10, 10};
        if (mode == 5)
            f.options.vertical = false;
        if (mode == 6)
            f.dpi = 144;
        f.Frame();
        Require(!ImGui::IsAnyItemActive(),
                "Disable, bar/area omission, blur, fit, axis or DPI change clears native active ID");
        f.Release();
    }
}
void NestedWheelAndPriorityTests()
{
    for (bool foreign : {false, true})
    {
        Fixture f;
        f.foreign = foreign;
        ScrollMetrics innerMetrics;
        ScrollbarGeometry innerVertical;
        ContainerSnapshot innerSnapshot;
        bool seekBottom = false;
        f.content = [&](ScrollArea &) {
            const display::ScaleContext scale(f.dpi);
            const auto origin = ImGui::GetCursorScreenPos();
            {
                ScrollArea inner(*f.runtime, "inner", {140, 100}, scale, {true, true});
                innerSnapshot = inner.Snapshot();
                ImGui::Dummy(scale.Px(300, 400));
                innerVertical = inner.Bar(ScrollAxis::Vertical);
                inner.Bar(ScrollAxis::Horizontal);
                innerMetrics = inner.Metrics();
                if (seekBottom)
                    inner.ScrollTo({10000, 10000});
            }
            ImGui::SetCursorScreenPos(origin);
            ImGui::Dummy(scale.Px(500, 700));
        };
        f.Warm();
        auto origin = innerSnapshot.geometry.localToScreen.origin;
        f.Move({origin.x + 35, origin.y + 35});
        f.Wheel(0, -1);
        f.Frame();
        Require(innerMetrics.offset.y > 0 && f.metrics.offset.y == 0,
                "Nested child consumes wheel while it can scroll");
        seekBottom = true;
        f.Warm();
        seekBottom = false;
        Require(Near(innerMetrics.offset.y, innerMetrics.maximum.y),
                "Nested wheel test starts at lower edge");
        f.Wheel(0, -1);
        f.Frame();
        Require(f.metrics.offset.y > 0 && Near(innerMetrics.offset.y, innerMetrics.maximum.y),
                "Wheel bubbles to native parent immediately at the nested lower edge");
        // Native wheel locks must release when the pointer moves, so the opposite direction
        // can be consumed by the child again instead of remaining stuck on its parent.
        f.Move(Center(innerSnapshot.geometry.visibleScreen));
        f.Wheel(0, 1);
        f.Frame();
        Require(innerMetrics.offset.y < innerMetrics.maximum.y,
                "Reversing wheel after moving restores nested child ownership");
        (void)innerVertical;
    }

    Fixture f;
    int nestedClicks = 0;
    f.content = [&](ScrollArea &) {
        const display::ScaleContext scale(f.dpi);
        const auto origin = ImGui::GetCursorScreenPos();
        {
            // This child covers the parent's vertical bar. Its native hover window must yield
            // to the parent's overlay before the real button receives a press.
            ScrollArea child(*f.runtime, "covered-child", {240, 120}, scale);
            ImGui::SetCursorScreenPos({ImGui::GetWindowPos().x + 210, ImGui::GetWindowPos().y + 4});
            if (ImGui::Button("##nested-underlay", {30, 90}))
                ++nestedClicks;
            child.Bar(ScrollAxis::Vertical);
        }
        ImGui::SetCursorScreenPos(origin);
        ImGui::Dummy({500, 700});
    };
    f.Warm();
    const auto point = Center(f.vertical.thumb);
    f.Press(point);
    Require(f.vertical.held, "Parent overlay takes native hover priority over a nested child button");
    f.Release();
    Require(nestedClicks == 0, "Nested button beneath parent overlay never activates");
}
void NativeWheelAxisSelectionTests()
{
    Fixture f;
    ScrollMetrics innerMetrics;
    ContainerSnapshot innerSnapshot;
    bool seekInner = true;
    f.content = [&](ScrollArea &) {
        const auto origin = ImGui::GetCursorScreenPos();
        // Keep the nested viewport visible even while its parent is scrolled horizontally.
        ImGui::SetCursorScreenPos({origin.x + 120, origin.y});
        {
            ScrollArea inner(*f.runtime, "axis-inner", {140, 100}, display::ScaleContext(f.dpi),
                             {true, true});
            innerSnapshot = inner.Snapshot();
            ImGui::Dummy({400, 500});
            inner.Bar(ScrollAxis::Horizontal);
            inner.Bar(ScrollAxis::Vertical);
            if (seekInner)
                inner.ScrollTo({0, 100});
            innerMetrics = inner.Metrics();
        }
        ImGui::SetCursorScreenPos(origin);
        ImGui::Dummy({600, 700});
    };
    f.Warm();
    f.Scroll({90, 0});
    seekInner = false;
    f.Move(Center(innerSnapshot.geometry.visibleScreen));
    const auto before = f.metrics.offset;
    const auto innerBefore = innerMetrics.offset;
    f.Wheel(.1f, -1.f);
    f.Frame();
    Require(innerMetrics.offset.y > innerBefore.y && Near(f.metrics.offset.x, before.x) &&
                Near(f.metrics.offset.y, before.y),
            "Mixed wheel input forwards only the axis selected by native UpdateMouseWheel");
}
bool HasDrawColor(ImU32 color)
{
    const auto *data = ImGui::GetDrawData();
    for (const auto *draw : data->CmdLists)
        for (const auto &vertex : draw->VtxBuffer)
            if (vertex.col == color)
                return true;
    return false;
}
void SharedScrollbarTests()
{
    Fixture f;
    ScrollbarResult navigation, body;
    ScrollbarOptions options;
    options.visibility = ScrollbarVisibility::Always;
    ImU32 expected = 0;
    int calls = 0;
    f.draw = [&] {
        const display::ScaleContext scale(f.dpi);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, .5f);
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(.12f, .71f, .33f, .8f));
        expected = options.thumbColor ? ImGui::ColorConvertFloat4ToU32({.8f, .2f, .4f, .4f})
                                      : ImGui::GetColorU32(ImGuiCol_ScrollbarGrab);
        const auto content = [&] {
            ++calls;
            ImGui::Dummy(scale.Px(20, 600));
        };
        navigation = Scrollbar(*f.runtime, "navigation", {88, 150}, scale, content, options);
        ImGui::SameLine();
        body = Scrollbar(*f.runtime, "body", {360, 150}, scale, content, options);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    };
    for (float dpi : {96.f, 144.f, 96.f})
    {
        f.dpi = dpi;
        const int before = calls;
        f.Warm();
        Require(calls == before + 4, "Shared Scrollbar submits each content slot once per frame");
        Require(navigation.verticalShown && body.verticalShown &&
                    Near(navigation.vertical.track.width, 4 * dpi / 96, .01f) &&
                    Near(body.vertical.track.width, navigation.vertical.track.width, .01f),
                "Navigation and content share one 4 LU thickness across system DPI changes");
        Require(HasDrawColor(expected), "Shared Scrollbar inherits native colors and applies alpha once");
    }
    options.thumbColor = ImGui::ColorConvertFloat4ToU32({.8f, .2f, .4f, .8f});
    f.Warm();
    Require(HasDrawColor(expected), "Caller color overrides apply ancestor alpha exactly once");
    options.visibility = ScrollbarVisibility::Hover;
    f.Warm();
    Require(!navigation.verticalShown && !body.verticalShown && !HasDrawColor(expected),
            "The shared component defaults to hidden painting outside hovered areas");
}
void SafeScrollbarViewportTests()
{
    for (bool foreign : {false, true})
        for (float dpi : {96.f, 144.f, 192.f})
        {
            Fixture f;
            f.foreign = foreign;
            f.dpi = dpi;
            ScrollbarOptions options;
            ScrollbarResult result;
            geometry::Size available;
            geometry::Size allocation{240, 180};
            geometry::Rect control;
            float contentHeight = 600, clipRight = 0, clipBottom = 0;
            int calls = 0, clicks = 0;
            f.draw = [&] {
                const display::ScaleContext scale(dpi);
                result = Scrollbar(
                    *f.runtime, "safe", allocation, scale,
                    [&] {
                        ++calls;
                        const auto extent = ImGui::GetContentRegionAvail();
                        available = {scale.Lu(extent.x), scale.Lu(extent.y)};
                        clipRight = ImGui::GetWindowDrawList()->GetClipRectMax().x;
                        clipBottom = ImGui::GetWindowDrawList()->GetClipRectMax().y;
                        ImGui::BeginChild("control", {extent.x, scale.Px(35)}, ImGuiChildFlags_None,
                                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
                        clicks += ImGui::Button("##full-width", {extent.x, scale.Px(30)});
                        const auto min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
                        control = {min.x, min.y, max.x - min.x, max.y - min.y};
                        ImGui::EndChild();
                        ImGui::Dummy(scale.Px(options.horizontal ? 500.f : available.width, contentHeight));
                    },
                    options);
            };
            f.Frame();
            Require(calls == 1 && Near(available.width, 232, .01f) && Near(available.height, 180, .01f),
                    "First submission receives the safe viewport once, without caller padding");
            f.Warm();
            Require(result.vertical.visible && clipRight <= result.vertical.track.x &&
                        control.x + control.width <= result.vertical.track.x,
                    "Full-width control drawing and hit bounds end before the vertical rail");
            f.Press({control.x + control.width - dpi / 96 * 4, control.y + control.height / 2});
            f.Release();
            Require(clicks == 1, "The right edge of a full-width control remains clickable");
            f.Move({control.x + 30, control.y + 40});
            f.Wheel(0, -1);
            Require(result.metrics.offset.y > 0, "Wheel over content works without a consumer handler");
            const auto beforeRailWheel = result.metrics.offset.y;
            f.Move(Center(result.vertical.thumb));
            f.Wheel(0, -1);
            Require(result.metrics.offset.y > beforeRailWheel,
                    "Wheel over the reserved rail belongs to the same scrolling viewport");
            f.Press(Center(result.vertical.thumb));
            Require(result.vertical.held && result.verticalShown, "Rail receives native drag ownership");
            f.Move({result.vertical.track.x, result.vertical.track.y + result.vertical.track.height + 30});
            f.Release();
            Require(clicks == 1 && result.metrics.offset.y > beforeRailWheel,
                    "Dragging the rail scrolls without activating content");
            contentHeight = 1;
            f.Warm();
            Require(!result.vertical.visible && result.metrics.offset.y == 0 &&
                        Near(available.width, 232, .01f),
                    "Overflow removal clamps offset and preserves the same safe content width");
            options.horizontal = true;
            contentHeight = 600;
            f.Warm();
            Require(Near(available.width, 232, .01f) && Near(available.height, 172, .01f) &&
                        result.horizontal.visible && clipBottom <= result.horizontal.track.y &&
                        result.horizontal.track.x + result.horizontal.track.width <= result.vertical.track.x,
                    "Two axes reserve independent rails and a nonoverlapping corner");
            options.thickness = 10;
            options.inset = 3;
            f.Frame();
            Require(Near(available.width, 224, .01f) && Near(available.height, 164, .01f),
                    "Custom bar dimensions reserve their actual scaled clearance immediately");
            options.horizontal = options.vertical = false;
            f.Frame();
            Require(Near(available.width, 240, .01f) && Near(available.height, 180, .01f) &&
                        !result.horizontal.visible && !result.vertical.visible,
                    "Disabled axes return their complete allocation to content");
            options = {};
            allocation = {300, 200};
            f.Frame();
            Require(Near(available.width, 292, .01f) && Near(available.height, 200, .01f),
                    "Resizing recomputes safe layout before content in the same frame");
            for (float width : {1.f, 3.f, 8.f, 11.f, 12.f})
            {
                allocation.width = width;
                f.Frame();
                Require(std::isfinite(result.metrics.viewport.width) &&
                            (!result.vertical.visible || clipRight <= result.vertical.track.x),
                        "Tiny allocations clip content and omit rails that cannot fit beside it");
            }
        }
}
void NestedSharedScrollbarWheelTests()
{
    Fixture f;
    ScrollbarResult outer, inner;
    geometry::Point innerOrigin;
    bool seekBottom = false;
    f.draw = [&] {
        const display::ScaleContext scale(f.dpi);
        outer = Scrollbar(*f.runtime, "outer", {300, 240}, scale, [&] {
            const auto start = ImGui::GetCursorScreenPos();
            inner = Scrollbar(*f.runtime, "inner", {200, 110}, scale, [&] {
                const auto origin = ImGui::GetWindowPos();
                innerOrigin = {origin.x, origin.y};
                ImGui::Dummy({100, 600});
                if (seekBottom)
                    ImGui::SetScrollY(10000);
            });
            ImGui::SetCursorScreenPos(start);
            ImGui::Dummy({200, 900});
        });
    };
    f.Warm();
    f.Move({innerOrigin.x + 30, innerOrigin.y + 85});
    f.Wheel(0, -1);
    Require(inner.metrics.offset.y > 0 && outer.metrics.offset.y == 0,
            "Nested shared Scrollbar consumes the wheel in its inner viewport");
    seekBottom = true;
    f.Warm();
    seekBottom = false;
    f.Wheel(0, -1);
    Require(outer.metrics.offset.y > 0 && Near(inner.metrics.offset.y, inner.metrics.maximum.y),
            "Nested edge wheel crosses the non-scrolling shells and reaches its ancestor");
    f.Move({innerOrigin.x + 30, innerOrigin.y + 85});
    f.Wheel(0, 1);
    Require(inner.metrics.offset.y < inner.metrics.maximum.y,
            "Moving and reversing restores the nested viewport's wheel ownership");
}
void OverlayScopeTests()
{
    Fixture f;
    int calls = 0;
    f.content = [&](ScrollArea &area) {
        ImGui::Dummy({120, 400});
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto item = ImGui::GetItemRectMin();
        const auto metrics = area.Metrics();
        auto *draw = ImGui::GetWindowDrawList();
        bool caught = false;
        try
        {
            area.PaintOverlay([&](meldra::graphics::Canvas &overlay) {
                ++calls;
                Require(ImGui::GetWindowDrawList() != draw, "Overlay has its own local drawing layer");
                overlay.AddRectFilled({10, 10}, {50, 50}, IM_COL32_WHITE);
                throw std::runtime_error("paint failure");
            });
        }
        catch (const std::runtime_error &)
        {
            caught = true;
        }
        const auto after = area.Metrics();
        Require(caught && ImGui::GetWindowDrawList() == draw &&
                    Near(cursor.x, ImGui::GetCursorScreenPos().x) &&
                    Near(cursor.y, ImGui::GetCursorScreenPos().y) &&
                    Near(item.x, ImGui::GetItemRectMin().x) && Near(item.y, ImGui::GetItemRectMin().y) &&
                    Near(metrics.content.height, after.content.height) &&
                    Near(metrics.viewport.width, after.viewport.width),
                "Failed overlay painting restores the native child, item and layout extent");
    };
    f.Frame();
    Require(calls == 1, "Overlay paint callback executes once");
}
void AutoResizerAndExceptionTests()
{
    for (bool foreign : {false, true})
    {
        Fixture f;
        f.foreign = foreign;
        int calls = 0;
        f.draw = [&] {
            const display::ScaleContext scale(f.dpi);
            const auto available = ImGui::GetContentRegionAvail();
            const auto cursor = ImGui::GetCursorScreenPos();
            const auto id = ImGui::GetID("stable");
            layout::AutoResizer(scale, [&](geometry::Size size) {
                ++calls;
                Require(Near(size.width, scale.Lu(std::max(0.f, available.x))) &&
                            Near(size.height, scale.Lu(std::max(0.f, available.y))),
                        "AutoResizer reports current caller availability in LU");
            });
            layout::AutoResizer(scale, {});
            Require(ImGui::GetID("stable") == id && ImGui::GetCursorScreenPos().x == cursor.x &&
                        ImGui::GetCursorScreenPos().y == cursor.y,
                    "AutoResizer adds no ID or layout item");
            bool caught = false;
            try
            {
                layout::AutoResizer(scale, [&](geometry::Size) {
                    ScrollArea area(*f.runtime, "throw-area", {180, 120}, scale);
                    ImGui::Dummy(scale.Px(200, 400));
                    throw std::runtime_error("callback");
                });
            }
            catch (const std::runtime_error &)
            {
                caught = true;
            }
            Require(caught, "Callback exceptions unwind native child through RAII");
            ScrollArea sibling(*f.runtime, "after-throw", {180, 120}, scale);
            ImGui::Dummy(scale.Px(10, 10));
            Require(!sibling.Bar(ScrollAxis::Vertical).visible,
                    "Sibling after exception has valid native scope");
        };
        for (float dpi : {96.f, 144.f, 96.f})
        {
            f.dpi = dpi;
            f.Frame();
        }
        Require(calls == 3, "AutoResizer executes content once per submitted invocation/frame");
    }
}
} // namespace
int main()
{
    try
    {
        MetricsAndScaleTests();
        OverlayInputTests();
        DpiOriginAndReadOnlyMetricsTests();
        CancellationTests();
        NestedWheelAndPriorityTests();
        NativeWheelAxisSelectionTests();
        AutoResizerAndExceptionTests();
        OverlayScopeTests();
        SharedScrollbarTests();
        SafeScrollbarViewportTests();
        NestedSharedScrollbarWheelTests();
        std::cout << "ScrollArea native input, metrics, DPI, ownership and AutoResizer passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
