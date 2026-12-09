#pragma once
#include <functional>
#include <string>
#include <string_view>
namespace meldra
{
// Callbacks execute synchronously on the Runtime thread.
// A missing callback is a no-op/empty read. Operational errors throw to the UI call boundary.
struct PlatformServices
{
    std::function<std::string()> readClipboard;
    std::function<void(std::string_view)> writeClipboard;
};
}
