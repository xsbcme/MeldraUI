#pragma once
#include <Windows.h>
namespace meldra::hosting::detail
{
enum class NativeAffinityStatus
{
    Ready,
    ModuleUnavailable,
    EntryPointMissing,
    StubUnrecognized,
    ServiceOutOfRange,
    GateAllocationFailed,
};
// Resolution state of the win32k display-affinity syscall path. Only Ready allows the two calls
// below to succeed; every other value is a hard failure with a named reason. There is no user32 or
// win32u-export fallback: a build whose stubs do not match fails instead of silently degrading.
NativeAffinityStatus NativeDisplayAffinityStatus() noexcept;
const char *NativeDisplayAffinityStatusName(NativeAffinityStatus status) noexcept;
// x64 only (enforced at compile time). The service numbers come from the running build's win32u.dll
// stubs, never from a hard-coded table; the syscall instruction is issued from this module's gate.
// On failure these set LastError to the mapped resolution error (Ready resolves to the OS error).
bool SetWindowDisplayAffinityNative(HWND window, DWORD affinity) noexcept;
bool GetWindowDisplayAffinityNative(HWND window, DWORD *affinity) noexcept;
} // namespace meldra::hosting::detail
