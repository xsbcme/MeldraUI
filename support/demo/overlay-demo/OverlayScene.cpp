#include "OverlayScene.h"
#include <Windows.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <meldra/hosting/Win32Overlay.h>
#include <optional>
#include <string>
#include <vector>
#include <violet_ui/Context.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
namespace meldra::demo::overlay
{
namespace
{
#ifdef MELDRA_OVERLAY_DEMO_D3D12
constexpr const char *BackendName = "D3D12";
#else
constexpr const char *BackendName = "D3D11";
#endif
void DrawBone(meldra::graphics::Canvas &canvas, meldra::Vec2 from, meldra::Vec2 to, meldra::Color color,
              float width)
{
    canvas.AddLine(from, to, color, width);
    canvas.AddCircleFilled(from, width * 1.15f, color);
    canvas.AddCircleFilled(to, width * 1.15f, color);
}
void DrawHud(meldra::Runtime &runtime, const meldra::display::DisplayMetrics &display, double seconds,
             bool menuVisible, bool captureExcluded)
{
    auto canvas = runtime.BackgroundCanvas();
    const meldra::Vec2 size = display.clientSizePx;
    if (size.x < 1.f || size.y < 1.f)
        return;
    const float t = static_cast<float>(seconds);
    const float cx = size.x - 150.f;
    const float radarY = 166.f;
    const meldra::Vec2 radar{cx, radarY};
    // Canvas API showcase: circles, cross lines, rotating sweep line and text.
    canvas.AddCircle(radar, 60.f, meldra::Rgba8(83, 225, 255, 165), 0, 2.f);
    canvas.AddCircle(radar, 42.f, meldra::Rgba8(83, 225, 255, 105), 0, 1.f);
    canvas.AddLine({radar.x - 60.f, radar.y}, {radar.x + 60.f, radar.y}, meldra::Rgba8(83, 225, 255, 80),
                   1.f);
    canvas.AddLine({radar.x, radar.y - 60.f}, {radar.x, radar.y + 60.f}, meldra::Rgba8(83, 225, 255, 80),
                   1.f);
    const float angle = t * 1.9f;
    const meldra::Vec2 sweep{radar.x + std::cos(angle) * 60.f, radar.y + std::sin(angle) * 60.f};
    canvas.AddLine(radar, sweep, meldra::Rgba8(125, 240, 255, 230), 2.5f);
    canvas.AddCircleFilled(sweep, 5.f, meldra::Rgba8(255, 230, 120, 245));
    canvas.AddCircleFilled({radar.x - 18.f, radar.y + 20.f}, 3.5f, meldra::Rgba8(140, 255, 180, 220));
    canvas.AddCircleFilled({radar.x + 26.f, radar.y - 14.f}, 3.f, meldra::Rgba8(255, 140, 170, 220));
    canvas.AddText({cx - 70.f, radarY + 74.f}, meldra::Rgba8(125, 240, 255, 240), "CANVAS HUD");
    canvas.AddText({cx - 78.f, radarY + 96.f}, meldra::Rgba8(175, 225, 240, 225), "circle / line / text");

    // Moving stick-figure skeleton: bones and joints are recomputed every frame from Canvas calls.
    const float ground = size.y - 122.f;
    const float s = 1.02f;
    const float sway = std::sin(t * 2.4f) * 6.f;
    const float step = std::sin(t * 4.6f);
    const meldra::Vec2 hip{cx + sway, ground - 126.f * s};
    const meldra::Vec2 neck{cx + sway + std::sin(t * 4.6f + 0.5f) * 5.f, ground - 242.f * s};
    const meldra::Vec2 head{neck.x + 2.f, neck.y - 29.f * s};
    const meldra::Vec2 shoulderL{neck.x - 27.f * s, neck.y + 7.f * s};
    const meldra::Vec2 shoulderR{neck.x + 27.f * s, neck.y + 7.f * s};
    const meldra::Vec2 elbowL{shoulderL.x - 18.f * s + step * 10.f, shoulderL.y + 34.f * s};
    const meldra::Vec2 handL{elbowL.x + step * 20.f, elbowL.y + 32.f * s - std::abs(step) * 8.f};
    const meldra::Vec2 elbowR{shoulderR.x + 18.f * s - step * 10.f, shoulderR.y + 34.f * s};
    const meldra::Vec2 handR{elbowR.x - step * 20.f, elbowR.y + 32.f * s - std::abs(step) * 8.f};
    const meldra::Vec2 hipL{hip.x - 15.f * s, hip.y + 4.f};
    const meldra::Vec2 hipR{hip.x + 15.f * s, hip.y + 4.f};
    const meldra::Vec2 kneeL{hipL.x - 12.f * s + step * 23.f * s, hipL.y + 62.f * s};
    const meldra::Vec2 ankleL{kneeL.x - step * 14.f * s, kneeL.y + 60.f * s - std::max(0.f, step) * 13.f};
    const meldra::Vec2 kneeR{hipR.x + 12.f * s - step * 23.f * s, hipR.y + 62.f * s};
    const meldra::Vec2 ankleR{kneeR.x + step * 14.f * s, kneeR.y + 60.f * s - std::max(0.f, -step) * 13.f};
    const meldra::Color bone = meldra::Rgba8(122, 255, 178, 235);
    const meldra::Color accent = meldra::Rgba8(255, 228, 112, 245);
    const meldra::Color boxColor = meldra::Rgba8(255, 198, 92, 205);
    canvas.AddRect({cx - 64.f + sway, neck.y - 58.f}, {cx + 66.f + sway, hip.y + 132.f}, boxColor, 4.f, 1.5f);
    canvas.AddLine(neck, hip, bone, 5.f);
    canvas.AddLine(neck, shoulderL, bone, 4.5f);
    canvas.AddLine(neck, shoulderR, bone, 4.5f);
    DrawBone(canvas, shoulderL, elbowL, bone, 4.f);
    DrawBone(canvas, elbowL, handL, bone, 3.5f);
    DrawBone(canvas, shoulderR, elbowR, bone, 4.f);
    DrawBone(canvas, elbowR, handR, bone, 3.5f);
    DrawBone(canvas, hip, hipL, bone, 4.5f);
    DrawBone(canvas, hip, hipR, bone, 4.5f);
    DrawBone(canvas, hipL, kneeL, bone, 4.5f);
    DrawBone(canvas, kneeL, ankleL, bone, 4.f);
    DrawBone(canvas, hipR, kneeR, bone, 4.5f);
    DrawBone(canvas, kneeR, ankleR, bone, 4.f);
    canvas.AddCircle(head, 18.f * s, accent, 0, 3.f);
    canvas.AddCircleFilled(head, 11.f * s, meldra::Rgba8(255, 228, 112, 45));
    canvas.AddCircleFilled({head.x - 6.f, head.y - 2.f}, 2.2f, accent);
    canvas.AddCircleFilled({head.x + 7.f, head.y - 3.f}, 2.2f, accent);
    canvas.AddText({cx - 86.f, neck.y - 112.f}, accent, "DYNAMIC TARGET SKELETON");
    canvas.AddText({cx - 58.f, neck.y - 90.f}, meldra::Rgba8(255, 215, 150, 230), "moving bones / joints");

    // Non-interactive HUD hints sit under the centered menu in the bottom margin.
    canvas.AddText({24.f, size.y - 62.f}, meldra::Rgba8(255, 231, 150, 245),
                   "INSERT: show / hide function menu   |   HUD graphics are click-through; only the menu "
                   "captures input");
    char state[256];
    std::snprintf(state, sizeof(state), "%s   |   Capture exclusion: %s   |   %s",
                  menuVisible ? "Menu: visible" : "Menu: hidden", captureExcluded ? "ON" : "OFF",
                  menuVisible ? "drag the menu to move it inside the target" : "INSERT shows the menu again");
    canvas.AddText({24.f, size.y - 38.f}, meldra::Rgba8(180, 220, 240, 235), state);
}
} // namespace
int RunOverlayScene(const SceneOptions &options)
{
    try
    {
        // Each overlay owns a platform/input binding. Give them independent Runtimes so the HUD
        // frame cannot overwrite the menu's focus and pointer state between menu frames.
        meldra::Runtime menuRuntime;
        meldra::Runtime hudRuntime;
        violet_ui::Context ui(menuRuntime);
        violet_ui::MenuState menu;
        bool enabled = true;
        unsigned applied = 0;
        bool menuVisible = true;
        const violet_ui::Page pages[] = {
            {"overlay", "Overlay", "VioletUI hosted by MeldraUI.Hosting.Win32Overlay"}};
        const HWND target = FindWindowW(L"MeldraUI.OverlayDemo.Target", nullptr);
        auto makeOptions = [&](const std::wstring &title, bool clickThrough) {
            meldra::hosting::Win32OverlayOptions value;
            value.title = title;
            value.x = options.x;
            value.y = options.y;
            value.width = options.width;
            value.height = options.height;
            value.clickThrough = clickThrough;
            value.excludeFromCapture = options.excludeFromCapture;
            value.draggable = options.draggable;
            value.topMost = target == nullptr;
            value.activateOnClick = target == nullptr;
            if (target)
            {
                value.targetWindow = reinterpret_cast<std::uintptr_t>(target);
                value.targetBinding = meldra::hosting::Win32OverlayTargetBinding::ClientArea;
                value.hideWithTarget = true;
                value.draggable = false;
            }
            return value;
        };
        // The HUD is always zero-touch; the menu layer above it is interactive only inside its own region.
        meldra::hosting::Win32Overlay hud(hudRuntime, makeOptions(options.title + L" - HUD", true));
        meldra::hosting::Win32Overlay overlay(menuRuntime, makeOptions(options.title, options.clickThrough));
        bool excludeFromCapture = options.excludeFromCapture;
        meldra::hosting::Win32Overlay *captureLayers[]{&hud, &overlay};
        meldra::hosting::Win32OverlayCaptureGroup captureGroup(captureLayers);
        overlay.SetStateProvider([&]() -> std::optional<meldra::hosting::Win32OverlaySurfaceState> {
            if (menuVisible)
                return std::nullopt;
            return meldra::hosting::Win32OverlaySurfaceState{0, 0, 0, 0, false};
        });
        if (options.ready)
            options.ready(overlay.NativeWindowHandle());
        const unsigned toggleKey = options.toggleVirtualKey == 0 ? 0x2D : options.toggleVirtualKey;
        bool toggleDown = (GetAsyncKeyState(static_cast<int>(toggleKey)) & 0x8000) != 0;
        auto pollToggle = [&]() {
            const bool down = (GetAsyncKeyState(static_cast<int>(toggleKey)) & 0x8000) != 0;
            if (down && !toggleDown)
                menuVisible = !menuVisible;
            toggleDown = down;
        };
        const auto started = std::chrono::steady_clock::now();
        bool hudAlive = true;
        bool menuAlive = true;
        while (hudAlive && menuAlive)
        {
            pollToggle();
            hudAlive = hud.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
                const double seconds =
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
                DrawHud(frame.runtime, frame.display, seconds, menuVisible, excludeFromCapture);
            });
            if (!hudAlive)
                break;
            pollToggle();
            menuAlive = overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
                if (menuVisible)
                {
                    violet_ui::DrawMenu(
                        ui, "overlay-demo", pages, menu, frame.display,
                        [&](violet_ui::Context &context, int) {
                            const std::string backend =
                                std::string("Painted by ") + BackendName +
                                "; composed by DirectComposition in an independent HWND.";
                            violet_ui::Text(context, backend);
                            if (const auto state = overlay.TargetState())
                            {
                                const char *geometry = "monitor geometry unknown";
                                if (state->geometry ==
                                    meldra::hosting::Win32OverlayTargetGeometry::CoversMonitor)
                                    geometry = "client covers monitor (display mode unknown)";
                                else if (state->geometry ==
                                         meldra::hosting::Win32OverlayTargetGeometry::PartialMonitor)
                                    geometry = "client partially covers monitor";
                                const char *foreground =
                                    !state->foreground ? "unknown" : (*state->foreground ? "yes" : "no");
                                const std::string status =
                                    std::string("Target: ") + geometry + "; foreground: " + foreground;
                                violet_ui::Text(context, status);
                            }
                            violet_ui::Text(context, excludeFromCapture
                                                         ? "Display affinity: capture exclusion enabled."
                                                         : "Display affinity: visible in screen capture.");
                            if (violet_ui::Switch(context, "exclude-capture", excludeFromCapture))
                            {
                                if (!captureGroup.Apply(excludeFromCapture))
                                    excludeFromCapture = !excludeFromCapture;
                            }
                            if (!target)
                                violet_ui::Text(context, "Alt + left-drag moves this overlay window.");
                            violet_ui::Text(context, "INSERT: show / hide this function menu.");
                            violet_ui::Switch(context, "enabled", enabled);
                            if (violet_ui::Button(context, "apply", enabled ? "Apply" : "Disabled"))
                                ++applied;
                            const std::string count = "Apply requests: " + std::to_string(applied);
                            violet_ui::Text(context, count);
                            if (violet_ui::Button(context, "close", "Close overlay"))
                                overlay.RequestClose();
                        });
                }
                if (menuVisible && !options.clickThrough)
                {
                    const float scale = ui.Scale().Factor();
                    const int clientWidth = static_cast<int>(frame.display.clientSizePx.x);
                    const int clientHeight = static_cast<int>(frame.display.clientSizePx.y);
                    int x = static_cast<int>(std::floor(menu.placement.position.x * scale));
                    int y = static_cast<int>(std::floor(menu.placement.position.y * scale));
                    int width = static_cast<int>(std::ceil(menu.placement.size.width * scale));
                    int height = static_cast<int>(std::ceil(menu.placement.size.height * scale));
                    x = std::clamp(x, 0, std::max(0, clientWidth - 1));
                    y = std::clamp(y, 0, std::max(0, clientHeight - 1));
                    width = std::clamp(width, 0, clientWidth - x);
                    height = std::clamp(height, 0, clientHeight - y);
                    std::vector<meldra::hosting::Win32OverlayRect> regions;
                    if (width > 0 && height > 0)
                        regions.push_back({x, y, width, height});
                    overlay.SetInteractiveRegions(regions);
                }
            });
            if (options.holdSeconds > 0 &&
                std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count() >=
                    options.holdSeconds)
            {
                overlay.RequestClose();
                hud.RequestClose();
            }
        }
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Overlay scene failed: %s\n", error.what());
        OutputDebugStringA("MeldraUI overlay scene failed: ");
        OutputDebugStringA(error.what());
        OutputDebugStringA("\n");
        return 1;
    }
}
} // namespace meldra::demo::overlay
