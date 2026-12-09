#pragma once
#include <cstdint>
#include <string_view>
namespace violet_ui
{
struct BuildInfo
{
    std::string_view version;
    std::uint64_t revision;
    std::string_view label;
};
// Immutable identity of the compiled library; views remain valid for its lifetime.
BuildInfo GetBuildInfo() noexcept;
} // namespace violet_ui
