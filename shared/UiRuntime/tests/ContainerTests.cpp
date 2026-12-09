#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <meldra/containers/Container.h>
#include <meldra/engine/NativeAccess.h>
#include <meldra/layout/DrawLayout.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace
{
using namespace meldra;
using namespace meldra::containers;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.8f;
}
bool Near(geometry::Point a, geometry::Point b)
{
    return Near(a.x, b.x) && Near(a.y, b.y);
}
struct HitRect
{
    ImVec2 min, max;
    ImVec2 Center() const
    {
        return {(min.x + max.x) / 2, (min.y + max.y) / 2};
    }
};
HitRect LastRect()
{
    return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
}

void GeometryTests()
{
    for (float scale : {1.f, 1.25f, 1.5f, 2.f})
    {
        const geometry::Transform root{{-300, 70}, scale};
        const auto nested = root.At({20, 30}).At({4, 7});
        const auto screen = nested.ToScreen(geometry::Point{5, 6});
        Require(Near(screen, {-300 + 29 * scale, 70 + 43 * scale}), "Nested transform composition");
        Require(Near(nested.ToLocal(screen), {5, 6}), "Inverse uses the same scale and origins");
    }
    const auto clip = geometry::Intersect({20, 30, 100, 70}, {80, 10, 100, 60});
    Require(clip.x == 80 && clip.y == 30 && clip.width == 40 && clip.height == 40,
            "Nested effective clipping is an intersection");
    Require(!geometry::Contains(clip, {120, 40}) && geometry::Contains(clip, {80, 30}),
            "Hit rectangles use a consistent half-open edge");
    const auto empty = geometry::Intersect({0, 0, 20, 20}, {40, 40, 10, 10});
    Require(empty.width == 0 && empty.height == 0, "Disjoint clips are empty");
    Require(Near(geometry::Constrain({-80, 800}, {400, 300}, {20, 30, 900, 700}), {20, 430}),
            "Fitting root remains entirely inside the host");
    const auto oversized = geometry::Constrain({-900, 900}, {1000, 800}, {0, 0, 200, 100});
    Require(oversized.x + 1000 >= 32 && oversized.y <= 68, "Oversized content remains reachable");
    bool rejected = false;
    try
    {
        geometry::Transform{{0, 0}, 0}.ToLocal({10, 10});
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Invalid scale is rejected");
    rejected = false;
    try
    {
        geometry::Constrain({std::numeric_limits<float>::quiet_NaN(), 0}, {}, {});
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Non-finite placement is rejected");
}

class Fixture
{
  public:
    std::unique_ptr<Runtime> nativeRuntime;
    Fixture()
    {
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.DisplaySize = metrics.clientSizePx;
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        runtime = std::make_unique<ContainerRuntime>(*nativeRuntime);
        Frame();
        Frame();
    }
    ~Fixture()
    {
        runtime.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame()
    {
        auto &io = ImGui::GetIO();
        io.DisplaySize = metrics.clientSizePx;
        ImGui::NewFrame();
        if (!hideRoot)
        {
            const auto surface = Surface::FromDisplay(metrics, ImGui::GetMainViewport()->Pos);
            WindowContainer root(*runtime, "ContainerTest", placement, spec, surface);
            rootSnapshot = root.Snapshot();
            if (root)
            {
                ImGui::TextUnformatted("Ordinary root text");
                rootText = LastRect();
                const float scale = surface.toScreen.scale;
                if (showChild)
                {
                    ImGui::SetCursorPos({16 * scale, 50 * scale});
                    ChildContainer child(*runtime, "content", {360, 210}, ChildOptions{true});
                    childSnapshot = child.Snapshot();
                    if (child)
                    {
                        ImGui::TextUnformatted("Ordinary nested text");
                        nestedText = LastRect();
                        if (ImGui::Button("Action", {100 * scale, 24 * scale}))
                            ++clicks;
                        button = LastRect();
                        ImGui::SetNextItemWidth(160 * scale);
                        ImGui::InputText("##text", text.data(), text.size());
                        input = LastRect();
                        ImGui::SetNextItemWidth(160 * scale);
                        ImGui::SliderFloat("##slider", &value, 0, 1);
                        slider = LastRect();
                        ImGui::BeginDisabled();
                        ImGui::Button("Disabled");
                        disabled = LastRect();
                        ImGui::EndDisabled();
                        ImGui::Dummy({1, 500 * scale});
                        if (ImGui::Button("Clipped"))
                            ++clippedClicks;
                        clipped = LastRect();
                    }
                }
            }
        }
        if (cover)
        {
            ImGui::SetNextWindowPos({rootText.min.x - 4, rootText.min.y - 4});
            ImGui::SetNextWindowSize({240, 90});
            ImGui::Begin("Cover", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings);
            if (ImGui::Button("Cover action", {180, 35}))
                ++coverClicks;
            coverButton = LastRect();
            ImGui::End();
        }
        if (secondRoot)
        {
            const auto surface = Surface::FromDisplay(metrics, ImGui::GetMainViewport()->Pos);
            WindowContainer second(*runtime, "SecondContainer", secondPlacement, {{220, 140}}, surface);
            secondSnapshot = second.Snapshot();
            ImGui::TextUnformatted("Second root text");
            secondText = LastRect();
        }
        ImGui::Render();
        for (const auto &event : runtime->Events())
            history.push_back(event);
    }
    void Move(ImVec2 point)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame();
    }
    void Press(ImVec2 point)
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
    void Click(HitRect rect)
    {
        Press(rect.Center());
        Release();
    }
    bool Has(EventType type, CancelReason reason = CancelReason::None) const
    {
        return std::any_of(history.begin(), history.end(),
                           [=](const auto &event) { return event.type == type && event.reason == reason; });
    }
    std::unique_ptr<ContainerRuntime> runtime;
    display::DisplayMetrics metrics{96, {1200, 900}, {1920, 1080}};
    Placement placement;
    Placement secondPlacement{{40, 40}, true};
    WindowSpec spec{{400, 300}};
    ContainerSnapshot rootSnapshot, childSnapshot, secondSnapshot;
    HitRect rootText, nestedText, button, input, slider, disabled, clipped, coverButton, secondText;
    std::array<char, 64> text{"Editable text"};
    std::vector<ContainerEvent> history;
    float value = 0.25f;
    int clicks = 0, clippedClicks = 0, coverClicks = 0;
    bool hideRoot = false, showChild = true, cover = false, secondRoot = false;
};

void MovingAndRoutingTests()
{
    Fixture f;
    ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
    f.Frame();
    const auto before = f.placement.position;
    const auto localText =
        f.childSnapshot.geometry.localToScreen.ToLocal({f.nestedText.min.x, f.nestedText.min.y});
    const auto point = f.nestedText.Center();
    f.Press(point);
    f.Move({point.x + 70, point.y + 45});
    Require(Near(f.placement.position, {before.x + 70, before.y + 45}),
            "Dragging nested ordinary text moves the entire root without a title handle");
    Require(f.runtime->IsDragging(f.rootSnapshot.id), "Native move has one semantic drag owner");
    const auto afterLocal =
        f.childSnapshot.geometry.localToScreen.ToLocal({f.nestedText.min.x, f.nestedText.min.y});
    Require(Near(localText, afterLocal), "Moving the parent preserves descendant local layout");
    Require(f.Has(EventType::DragStarted) && f.Has(EventType::DragMoved), "Start and move are reported");
    const auto startEvent = *std::find_if(f.history.begin(), f.history.end(), [](const auto &event) {
        return event.type == EventType::DragStarted;
    });
    Require(startEvent.source == f.childSnapshot.id && startEvent.target == f.rootSnapshot.id,
            "Native nested source and the moving root have separate stable identities");
    f.Release();
    Require(f.Has(EventType::DragEnded), "Release reports semantic end");
    const auto moved = f.placement.position;
    for (int i = 0; i < 6; ++i)
        f.Frame();
    Require(Near(f.placement.position, moved), "Placement is retained instead of recentered each frame");
    Require(ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly, "Host configuration is not overwritten");

    ContainerEvent event{EventType::DragMoved, f.childSnapshot.id, f.childSnapshot.id};
    std::vector<ContainerId> receivers;
    f.runtime->Dispatch(event, [&](ContainerId receiver, const ContainerEvent &) {
        receivers.push_back(receiver);
        return EventReply::Continue;
    });
    Require(receivers == std::vector<ContainerId>{f.childSnapshot.id, f.rootSnapshot.id},
            "Notifications route from a registered target to its parent");
    receivers.clear();
    f.runtime->Dispatch(event, [&](ContainerId receiver, const ContainerEvent &) {
        receivers.push_back(receiver);
        return EventReply::Stop;
    });
    Require(receivers.size() == 1, "Stopping notification propagation is local to that route");

    f.Press(f.rootText.Center());
    f.Move({2000, 2000});
    Require(Near(f.placement.position, {800, 600}), "Capture continues outside and clamps to host bounds");
    f.Release();
    f.placement.Reset();
    f.Frame();
    Require(Near(f.placement.position, before), "Explicit reset recenters the root");
}

void ChildOwnershipTests()
{
    Fixture f;
    const auto before = f.placement.position;
    f.Click(f.button);
    Require(f.clicks == 1 && Near(f.placement.position, before), "Button release does not move parent");
    f.Press(f.slider.Center());
    f.Move({f.slider.max.x - 5, f.slider.Center().y});
    f.Release();
    Require(f.value > 0.8f && Near(f.placement.position, before), "Slider owns its drag");
    f.Click(f.input);
    auto &io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiKey_A, true);
    f.Frame();
    io.AddKeyEvent(ImGuiKey_A, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    io.AddInputCharactersUTF8("Changed");
    f.Frame();
    Require(std::string_view(f.text.data()) == "Changed" && Near(f.placement.position, before),
            "Text editing retains focus and never initiates parent movement");
    f.Press(f.input.Center());
    f.Move({f.input.min.x + 3, f.input.Center().y});
    f.Release();
    Require(Near(f.placement.position, before), "Text selection retains its pointer gesture");
    f.Press(f.disabled.Center());
    f.Move({f.disabled.Center().x + 40, f.disabled.Center().y + 20});
    f.Release();
    Require(Near(f.placement.position, before), "Disabled native items also block parent drag");
    f.Click(f.clipped);
    Require(f.clippedClicks == 0, "Content outside the native clip rejects input");
    Require(!f.Has(EventType::DragStarted), "Functional item operations do not emit container drags");

    const auto contentBefore = f.childSnapshot.geometry.contentToScreen.origin;
    f.Move({f.childSnapshot.geometry.localToScreen.origin.x + 250,
            f.childSnapshot.geometry.localToScreen.origin.y + 170});
    io.AddMouseWheelEvent(0, -3);
    f.Frame();
    f.Frame();
    Require(f.childSnapshot.geometry.contentToScreen.origin.y < contentBefore.y &&
                Near(f.placement.position, before),
            "Native scrolling changes the content origin once without moving its parent");

    f.cover = true;
    f.Frame();
    f.Frame();
    f.Click(f.coverButton);
    Require(f.coverClicks == 1 && Near(f.placement.position, before), "Foreign overlay retains priority");
}

void CancellationTests()
{
    {
        Fixture f;
        const auto p = f.nestedText.Center();
        f.Press(p);
        f.Move({p.x + 50, p.y + 20});
        f.showChild = false;
        f.Frame();
        Require(f.Has(EventType::DragCancelled, CancelReason::Disappeared),
                "Removing the initiating child cancels its root gesture");
        const auto stopped = f.placement.position;
        f.Move({p.x + 200, p.y + 100});
        Require(Near(stopped, f.placement.position), "Cancelled capture does not continue");
        f.Release();
    }
    {
        Fixture f;
        const auto p = f.rootText.Center();
        f.Press(p);
        f.Move({p.x + 30, p.y + 20});
        f.hideRoot = true;
        f.Frame();
        Require(f.Has(EventType::DragCancelled, CancelReason::Disappeared),
                "Omitting the entire menu cancels even without another product draw call");
        f.Release();
    }
    {
        Fixture f;
        const auto p = f.rootText.Center();
        f.Press(p);
        f.Move({p.x + 30, p.y + 20});
        const auto stopped = f.placement.position;
        ImGui::GetIO().AddFocusEvent(false);
        f.Frame();
        Require(f.Has(EventType::DragCancelled, CancelReason::FocusLost), "Application blur cancels drag");
        Require(Near(stopped, f.placement.position), "Blur retains the last accepted placement");
        ImGui::GetIO().AddFocusEvent(true);
        f.Frame();
    }
    {
        Fixture f;
        const auto p = f.rootText.Center();
        f.Press(p);
        f.Move({p.x + 30, p.y + 20});
        f.metrics.dpi = 144;
        f.Frame();
        Require(f.Has(EventType::DragCancelled, CancelReason::DisplayChanged),
                "DPI change cancels old-scale gesture anchors");
        const auto scaled = f.placement.position;
        for (int i = 0; i < 10; ++i)
            f.Frame();
        Require(Near(scaled, f.placement.position), "Stable DPI does not accumulate coordinate drift");
        f.Release();
        f.metrics.clientSizePx = {240, 180};
        f.Frame();
        Require(Near(f.placement.position, {0, 0}), "Host shrink clamps placement and fits the root");
    }
    {
        Fixture f;
        const auto p = f.rootText.Center();
        f.Press(p);
        f.Move({p.x + 30, p.y + 20});
        f.spec.movable = false;
        f.Frame();
        Require(f.Has(EventType::DragCancelled, CancelReason::Disabled), "Disabling movement cancels it");
        f.Release();
    }
}

void LayoutAndInstanceTests()
{
    Fixture f;
    Placement other;
    ImGui::NewFrame();
    const auto surface = Surface::FromDisplay(f.metrics, ImGui::GetMainViewport()->Pos);
    {
        WindowContainer root(*f.runtime, "LayoutTest", other, {{500, 350}}, surface);
        layout::Node tree;
        tree.kind = layout::Kind::Column;
        tree.spec.box.padding = {11, 13, 0, 0};
        layout::Node box;
        box.kind = layout::Kind::Column;
        box.spec.box.padding = {7, 9, 0, 0};
        layout::Node leaf;
        leaf.preferred = {60, 25};
        box.children.push_back(leaf);
        tree.children.push_back(box);
        layout::Arrange(tree, {40, 50, 200, 130});
        const auto origin = ImGui::GetCursorScreenPos();
        int draws = 0;
        layout::DrawLayout(
            display::ScaleContext(144), tree, [&](size_t i, const layout::Rect &, meldra::Vec2) {
                layout::DrawLayout(
                    display::ScaleContext(144), tree.children[i],
                    [&](size_t, const layout::Rect &, meldra::Vec2) {
                        const auto p = ImGui::GetCursorScreenPos();
                        Require(Near(p.x, origin.x + 18 * 1.5f) && Near(p.y, origin.y + 22 * 1.5f),
                                "Nested nonzero arranged roots are transformed exactly once");
                        ++draws;
                        ImGui::Button("Layout leaf");
                    },
                    meldra::layout::LayoutAnchor::Border);
            });
        Require(draws == 1, "Layout measurement never repeats an interactive callback");
        bool rejected = false;
        try
        {
            WindowContainer invalid(*f.runtime, "InvalidNestedRoot", other, {{50, 50}}, surface);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Nested content uses ChildContainer rather than another native root");
    }
    ImGui::Render();
    Require(Near(f.placement.position, {400, 300}) && Near(other.position, {350, 275}),
            "Distinct roots retain independent caller-owned placement");
}
void MultipleRootsTest()
{
    Fixture f;
    f.secondRoot = true;
    f.Frame();
    f.Frame();
    const auto first = f.placement.position;
    const auto second = f.secondPlacement.position;
    const auto p = f.secondText.Center();
    f.Press(p);
    f.Move({p.x + 30, p.y + 25});
    f.Release();
    Require(Near(f.placement.position, first) &&
                Near(f.secondPlacement.position, {second.x + 30, second.y + 25}),
            "Two simultaneous menu roots do not share placement or drag ownership");
    Require(f.history.back().target == f.secondSnapshot.id, "Events identify the actual moving instance");
}
void ResizeTests()
{
    for (bool movable : {false, true})
        for (bool resizable : {false, true})
        {
            Fixture f;
            f.spec.movable = movable;
            f.spec.resizable = resizable;
            f.spec.minimum = {300, 240};
            f.spec.maximum = {600, 450};
            f.Frame();
            const auto before = f.placement.position;
            auto p = f.rootText.Center();
            f.Press(p);
            f.Move({p.x + 35, p.y + 25});
            f.Release();
            Require(
                Near(f.placement.position, movable ? geometry::Point{before.x + 35, before.y + 25} : before),
                "Movement switch is independent of resize switch");
            const auto origin = f.rootSnapshot.geometry.localToScreen.origin;
            const auto size = f.placement.size;
            const ImVec2 grip{origin.x + size.width - 3, origin.y + size.height - 3};
            f.Press(grip);
            Require(f.runtime->IsResizing(f.rootSnapshot.id) == resizable,
                    "Resize switch owns native capture independently");
            f.Move({grip.x + 80, grip.y + 60});
            f.Release();
            Require(Near(f.placement.size.width, resizable ? 480.f : 400.f) &&
                        Near(f.placement.size.height, resizable ? 360.f : 300.f),
                    "Resize switch controls actual native geometry");
            const auto retained = f.placement.size;
            for (int i = 0; i < 4; ++i)
                f.Frame();
            Require(Near(f.placement.size.width, retained.width), "Resized size persists across frames");
            if (!resizable)
                continue;
            auto corner = [&] {
                const auto &g = f.rootSnapshot.geometry;
                return ImVec2{g.localToScreen.origin.x + g.size.width * g.localToScreen.scale - 3,
                              g.localToScreen.origin.y + g.size.height * g.localToScreen.scale - 3};
            };
            p = corner();
            f.Press(p);
            f.Move({p.x - 400, p.y - 300});
            f.Release();
            Require(Near(f.placement.size.width, 300) && Near(f.placement.size.height, 240),
                    "Native resize respects logical minimum");
            p = corner();
            f.Press(p);
            f.Move({p.x + 800, p.y + 600});
            f.Release();
            Require(Near(f.placement.size.width, 600) && Near(f.placement.size.height, 450),
                    "Native resize respects logical maximum");
            p = corner();
            f.Press(p);
            f.Move({p.x - 40, p.y - 30});
            f.spec.resizable = false;
            f.Frame();
            Require(!f.runtime->IsResizing(f.rootSnapshot.id), "Disabling resize cancels owned capture");
            const auto stopped = f.placement.size;
            f.Move({p.x - 100, p.y - 100});
            f.Release();
            Require(Near(stopped.width, f.placement.size.width), "Disabled resize stays at accepted size");
            f.metrics.dpi = 144;
            f.Frame();
            Require(Near(f.placement.size.width, stopped.width), "DPI changes preserve logical size");
            f.metrics.clientSizePx = {240, 180};
            f.Frame();
            Require(Near(f.placement.size.width, 160) && Near(f.placement.size.height, 120),
                    "Host bounds override minimum when host cannot fit it");
            f.metrics.clientSizePx = {1800, 1350};
            f.placement.Reset();
            f.Frame();
            Require(Near(f.placement.size.width, 400) && Near(f.placement.size.height, 300),
                    "Reset restores preferred logical size");
        }
}
void NeutralSurfaceTests()
{
    Fixture f;
    Placement placement;
    WindowSpec spec{{320, 220}};
    spec.resizable = true;
    ImGui::GetStyle().WindowBorderSize = 9;
    ImGui::GetStyle().ChildBorderSize = 9;
    ImGui::GetStyle().WindowRounding = 23;
    for (auto color : {ImGuiCol_WindowBg, ImGuiCol_ChildBg, ImGuiCol_Border, ImGuiCol_ResizeGrip,
                       ImGuiCol_ResizeGripHovered, ImGuiCol_ResizeGripActive})
        ImGui::GetStyle().Colors[color] = {1, 0, 1, 1};
    for (int i = 0; i < 4; ++i)
    {
        if (i > 0)
            ImGui::GetIO().AddMousePosEvent(placement.position.x + placement.size.width - 3 +
                                                (i == 3 ? 20 : 0),
                                            placement.position.y + placement.size.height - 3);
        if (i == 2)
            ImGui::GetIO().AddMouseButtonEvent(0, true);
        ImGui::NewFrame();
        const auto surface = Surface::FromDisplay(f.metrics, ImGui::GetMainViewport()->Pos);
        {
            WindowContainer root(*f.runtime, "Neutral", placement, spec, surface);
            Require(ImGui::GetWindowDrawList()->VtxBuffer.Size == 0,
                    "Empty shared root draws no background, border or grip under visible caller styles");
            Require(ImGui::GetStyle().WindowBorderSize == 9 && ImGui::GetStyle().WindowRounding == 23,
                    "Decoration suppression restores caller style before drawing content");
            ChildContainer child(*f.runtime, "neutral-child", {120, 80}, ChildOptions{});
            Require(ImGui::GetWindowDrawList()->VtxBuffer.Size == 0,
                    "Empty shared child remains visually neutral");
        }
        ImGui::Render();
    }
}
void ResizeOwnershipTests()
{
    for (int change = 0; change < 4; ++change)
    {
        Fixture f;
        f.spec.resizable = true;
        f.Frame();
        const auto p = f.rootSnapshot.geometry.localToScreen.origin;
        f.Press({p.x + 397, p.y + 297});
        f.Move({p.x + 377, p.y + 287});
        const auto accepted = f.placement.size;
        if (change == 0)
            f.hideRoot = true;
        else if (change == 1)
            ImGui::GetIO().AddFocusEvent(false);
        else if (change == 2)
            f.metrics.dpi = 144;
        else
            f.placement.size = {450, 330};
        f.Frame();
        Require(!f.runtime->IsResizing(f.rootSnapshot.id),
                "Omission, focus loss, DPI change and external resize cancel native ownership");
        Require(Near(f.placement.size.width, change == 3 ? 450.f : accepted.width),
                "Cancellation retains the accepted or externally assigned logical size");
        f.Release();
    }
    {
        Fixture f;
        f.spec.movable = false;
        f.spec.resizable = true;
        f.Frame();
        const auto before = f.placement.position;
        const float right = before.x + f.placement.size.width;
        f.Press({before.x, before.y + 150});
        f.Move({before.x - 40, before.y + 150});
        Require(Near(f.placement.position.x, before.x - 40) && Near(f.placement.size.width, 440),
                "Left edge resizes with opposite edge anchored while movement is disabled");
        f.Move({-1000, before.y + 150});
        f.Release();
        Require(Near(f.placement.position.x, 0) && Near(f.placement.size.width, right),
                "Edge constraints keep geometry inside host before descendants are drawn");
    }
    {
        Fixture f;
        f.spec.resizable = true;
        f.metrics.dpi = 144;
        f.placement.Reset();
        f.Frame();
        f.Frame();
        const auto p = f.rootSnapshot.geometry.localToScreen.origin;
        const auto size = f.placement.size;
        const ImVec2 grip{p.x + size.width * 1.5f - 3, p.y + size.height * 1.5f - 3};
        f.Press(grip);
        f.Move({grip.x + 60, grip.y + 45});
        f.Release();
        Require(Near(f.placement.size.width, size.width + 40) &&
                    Near(f.placement.size.height, size.height + 30),
                "Native resize converts physical pointer travel to logical size once at 144 DPI");
    }
}
} // namespace
int main()
{
    try
    {
        GeometryTests();
        MovingAndRoutingTests();
        ChildOwnershipTests();
        CancellationTests();
        LayoutAndInstanceTests();
        MultipleRootsTest();
        ResizeTests();
        NeutralSurfaceTests();
        ResizeOwnershipTests();
        std::cout
            << "Container geometry, native child ownership, routing, movement and cancellation passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
