#pragma once
#include <Windows.h>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <type_traits>

namespace meldra::hosting::detail
{
inline void Check(HRESULT result, const char *operation)
{
    if (SUCCEEDED(result))
        return;
    std::ostringstream message;
    message << operation << " failed (HRESULT 0x" << std::hex << std::setw(8) << std::setfill('0')
            << static_cast<unsigned long>(result) << ')';
    throw std::runtime_error(message.str());
}
[[noreturn]] inline void ThrowLastError(const char *operation)
{
    const DWORD error = GetLastError();
    throw std::system_error(static_cast<int>(error ? error : ERROR_GEN_FAILURE), std::system_category(),
                            operation);
}
struct HandleCloser
{
    void operator()(HANDLE handle) const noexcept
    {
        CloseHandle(handle);
    }
};
struct RegionDeleter
{
    void operator()(HRGN region) const noexcept
    {
        DeleteObject(region);
    }
};
using UniqueHandle = std::unique_ptr<std::remove_pointer_t<HANDLE>, HandleCloser>;
using UniqueRegion = std::unique_ptr<std::remove_pointer_t<HRGN>, RegionDeleter>;
} // namespace meldra::hosting::detail
