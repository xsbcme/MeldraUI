#include "OverlayScene.h"
#include <Windows.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <meldra/hosting/Win32Overlay.h>
#include <string>
#include <vector>
#include <violet_ui/Context.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
namespace meldra::demo::overlay
{
int RunOverlayScene(const SceneOptions &options)
{
    try
    {
        meldra::Runtime runtime;
        violet_ui::Context ui(runtime);
        violet_ui::MenuState menu;
        bool enabled = true;
        unsigned applied = 0;
        constexpr violet_ui::Page pages[] = {
            {"overlay", "Overlay", "VioletUI hosted by MeldraUI.Hosting.Win32Overlay"}};
        meldra::hosting::Win32OverlayOptions overlayOptions;
        overlayOptions.title = options.title;
        overlayOptions.x = options.x;
        overlayOptions.y = options.y;
        overlayOptions.width = options.width;
        overlayOptions.height = options.height;
        overlayOptions.clickThrough = options.clickThrough;
        overlayOptions.excludeFromCapture = options.excludeFromCapture;
        overlayOptions.draggable = options.draggable;
        const HWND target = FindWindowW(L"MeldraUI.OverlayDemo.Target", nullptr);
        if (target)
        {
            overlayOptions.targetWindow = reinterpret_cast<std::uintptr_t>(target);
            overlayOptions.targetBinding = meldra::hosting::Win32OverlayTargetBinding::ClientArea;
            overlayOptions.hideWithTarget = true;
            overlayOptions.draggable = false;
        }
        meldra::hosting::Win32Overlay overlay(runtime, overlayOptions);
        if (options.ready)
            options.ready(overlay.NativeWindowHandle());
        const auto started = std::chrono::steady_clock::now();
        while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
            violet_ui::DrawMenu(ui, "overlay-demo", pages, menu, frame.display,
                                [&](violet_ui::Context &context, int) {
                                    violet_ui::Text(
                                        context,
                                        "Painted by D3D11; composed by DirectComposition in an independent HWND.");
                                    violet_ui::Text(context,
                                                    options.excludeFromCapture
                                                        ? "Display affinity: capture exclusion enabled."
                                                        : "Display affinity: visible in screen capture.");
                                    if (!target)
                                        violet_ui::Text(context, "Alt + left-drag moves this overlay window.");
                                    violet_ui::Switch(context, "enabled", enabled);
                                    if (violet_ui::Button(context, "apply",
                                                          enabled ? "Apply" : "Disabled"))
                                        ++applied;
                                    const std::string count =
                                        "Apply requests: " + std::to_string(applied);
                                    violet_ui::Text(context, count);
                                    if (violet_ui::Button(context, "close", "Close overlay"))
                                        overlay.RequestClose();
                                });
            if (!options.clickThrough)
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
            if (options.holdSeconds > 0 &&
                std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count() >=
                    options.holdSeconds)
                overlay.RequestClose();
        }))
        {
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
