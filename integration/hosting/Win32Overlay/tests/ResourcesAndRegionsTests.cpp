#include "InteractiveRegions.h"
#include "Win32Support.h"
#include <array>
#include <cstdio>
#include <limits>

namespace
{
using namespace meldra::hosting;
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
void HandleUnwinding()
{
    HANDLE raw = nullptr;
    try
    {
        detail::UniqueHandle event(CreateEventW(nullptr, FALSE, FALSE, nullptr));
        Require(bool(event), "Cannot create test event");
        raw = event.get();
        throw std::runtime_error("Simulated failure after event acquisition");
    }
    catch (const std::runtime_error &)
    {
    }
    SetLastError(ERROR_SUCCESS);
    Require(raw && WaitForSingleObject(raw, 0) == WAIT_FAILED && GetLastError() == ERROR_INVALID_HANDLE,
            "Exception unwinding leaked the owned event");
}
void Regions()
{
    struct Window
    {
        HWND handle = CreateWindowExW(0, L"STATIC", L"Overlay region test", WS_POPUP, 0, 0, 300, 200, nullptr,
                                      nullptr, GetModuleHandleW(nullptr), nullptr);
        ~Window()
        {
            if (handle)
                DestroyWindow(handle);
        }
    } window;
    Require(window.handle != nullptr, "Cannot create region test window");
    detail::InteractiveRegions regions;
    const std::array<Win32OverlayRect, 2> first{{{10, 20, 50, 40}, {100, 80, 60, 50}}};
    const std::array<Win32OverlayRect, 1> next{{{120, 100, 40, 30}}};
    auto contains = [&](int x, int y) {
        detail::UniqueRegion actual(CreateRectRgn(0, 0, 0, 0));
        Require(actual && GetWindowRgn(window.handle, actual.get()) != ERROR, "Cannot read window region");
        return PtInRegion(actual.get(), x, y) != FALSE;
    };
    regions.Apply(window.handle, first);
    Require(contains(20, 30) && contains(130, 110) && !contains(80, 60),
            "Disjoint input regions did not preserve their union");
    for (const auto invalid : {Win32OverlayRect{std::numeric_limits<int>::max(), 0, 50, 20},
                               Win32OverlayRect{0, std::numeric_limits<int>::max(), 20, 50},
                               Win32OverlayRect{std::numeric_limits<int>::min(), 0, 50, 20}})
    {
        bool rejected = false;
        try
        {
            regions.Apply(window.handle, std::span(&invalid, 1));
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected && contains(20, 30), "Invalid region changed the applied window region");
    }
    auto rejectOsFailure = [&](std::span<const Win32OverlayRect> request) {
        bool rejected = false;
        try
        {
            // A rejected real Win32 call exercises cache rollback without a production injection seam.
            regions.Apply(nullptr, request);
        }
        catch (const std::system_error &)
        {
            rejected = true;
        }
        Require(rejected, "SetWindowRgn failure was silently ignored");
    };
    rejectOsFailure(next);
    Require(contains(20, 30), "Failed replacement changed the existing region");
    regions.Apply(window.handle, next);
    Require(!contains(20, 30) && contains(130, 110), "Retry after failed replacement was cached away");
    rejectOsFailure({});
    regions.Apply(window.handle, {});
    detail::UniqueRegion actual(CreateRectRgn(0, 0, 0, 0));
    Require(GetWindowRgn(window.handle, actual.get()) == ERROR,
            "Retry after failed clear did not clear region");
    regions.Apply(window.handle, first);
    const std::array<Win32OverlayRect, 1> empty{{{0, 0, 0, 30}}};
    regions.Apply(window.handle, empty);
    Require(GetWindowRgn(window.handle, actual.get()) == ERROR,
            "Nonpositive regions did not clear the region");
}
} // namespace
int main()
{
    try
    {
        HandleUnwinding();
        Regions();
        std::puts("Overlay resource and region tests passed");
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Overlay resource/region test failed: %s\n", error.what());
        return 1;
    }
}
