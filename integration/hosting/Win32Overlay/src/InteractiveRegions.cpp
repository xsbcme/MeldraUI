#include "InteractiveRegions.h"
#include "Win32Support.h"

namespace meldra::hosting::detail
{
void InteractiveRegions::Apply(HWND window, std::span<const Win32OverlayRect> regions)
{
    std::vector<Win32OverlayRect> next;
    next.reserve(regions.size());
    // Win32 regions use signed 27-bit coordinates. Validate in 64 bits before narrowing or allocating GDI.
    constexpr std::int64_t minimum = -(std::int64_t{1} << 26);
    constexpr std::int64_t maximum = (std::int64_t{1} << 26) - 1;
    for (const auto &rect : regions)
    {
        if (rect.width <= 0 || rect.height <= 0)
            continue;
        const auto right = static_cast<std::int64_t>(rect.x) + rect.width;
        const auto bottom = static_cast<std::int64_t>(rect.y) + rect.height;
        if (rect.x < minimum || rect.y < minimum || right > maximum || bottom > maximum)
            throw std::invalid_argument("Overlay region exceeds the Win32 region coordinate range");
        next.push_back(rect);
    }
    if (next == applied_)
        return;
    UniqueRegion combined;
    if (!next.empty())
    {
        combined.reset(CreateRectRgn(0, 0, 0, 0));
        if (!combined)
            throw std::runtime_error("CreateRectRgn failed for overlay input regions");
        for (const auto &rect : next)
        {
            UniqueRegion piece(CreateRectRgn(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height));
            if (!piece)
                throw std::runtime_error("CreateRectRgn failed for an overlay input rectangle");
            if (CombineRgn(combined.get(), combined.get(), piece.get(), RGN_OR) == ERROR)
                throw std::runtime_error("CombineRgn failed for overlay input regions");
        }
    }
    SetLastError(ERROR_SUCCESS);
    if (!SetWindowRgn(window, combined.get(), TRUE))
        ThrowLastError("SetWindowRgn");
    // Only the successful OS call transfers the GDI object and commits the cache.
    (void)combined.release();
    applied_ = std::move(next);
}
} // namespace meldra::hosting::detail
