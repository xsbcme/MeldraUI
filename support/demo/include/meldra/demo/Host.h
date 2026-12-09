#pragma once
#include <cstdint>
#include <functional>
#include <meldra/runtime/Runtime.h>
namespace meldra::demo
{
struct Frame
{
    display::DisplayMetrics display;
    uint64_t index = 0;
    bool smokeTest = false;
    Runtime &runtime;
};
struct Callbacks
{
    std::function<void(Runtime &)> initialize;
    std::function<void(const Frame &)> draw;
    std::function<void()> shutdown;
};
// This is internal demo support. Products do not link this host.
int Run(int argc, char **argv, const wchar_t *title, const Callbacks &callbacks);
} // namespace meldra::demo
