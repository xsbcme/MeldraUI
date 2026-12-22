#pragma once
#include <cstdint>
#include <functional>
#include <string>
namespace meldra::demo::overlay
{
struct SceneOptions
{
    std::wstring title = L"MeldraUI Overlay";
    int x = 180;
    int y = 160;
    int width = 1020;
    int height = 700;
    bool excludeFromCapture = true;
    bool clickThrough = false;
    bool draggable = true;
    double holdSeconds = 0;
    std::function<void(std::uintptr_t)> ready;
};
// Blocking overlay loop on the calling thread. Runtime and Context live only on this thread.
int RunOverlayScene(const SceneOptions &options);
} // namespace meldra::demo::overlay
