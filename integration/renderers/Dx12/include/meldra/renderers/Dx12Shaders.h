#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
namespace meldra::renderers
{
// Version 1 uses the standard UI vertex layout, projection buffer b0 and texture t0/sampler s0.
// Both empty spans select the built-in program. The renderer copies provided bytecode.
struct Dx12Shaders
{
    static constexpr std::uint32_t ContractVersion = 1;
    static constexpr std::string_view VertexProfile = "vs_5_0", PixelProfile = "ps_5_0";
    // Contract 1 accepts these exact baseline profiles with ISGN/OSGN/RDEF metadata retained.
    // Different layouts, bindings, optional capabilities or stripped reflection are rejected.
    std::uint32_t contractVersion = ContractVersion;
    std::span<const std::byte> vertex;
    std::span<const std::byte> pixel;
};
} // namespace meldra::renderers
