#include "NativeDisplayAffinity.h"
#include <cstdint>
#include <cstring>
#if !defined(_M_X64)
#error "MeldraUI.Hosting.Win32Overlay capture exclusion issues the x64 win32k syscall; no other architecture is implemented"
#endif
namespace meldra::hosting::detail
{
namespace
{
// On x64 win32k NtUser* service numbers live above ntdll's; the kernel's win32k table starts at
// 0x1000 and currently ends well below 0x2000. Anything outside is a misread stub, not a service.
constexpr DWORD FirstWin32kService = 0x1000;
constexpr DWORD LastWin32kService = 0x1FFF;
// The longest prefix examined when locating the syscall instruction: the OS stubs are 24 bytes and
// a hooked or different-family stub must not contribute a plausible-looking immediate.
constexpr std::size_t StubPrefix = 24;
// Our own x64 syscall gate, same shape as the OS Nt* stub with the service number passed in:
//   mov r10, rdx                                   ; first argument -> r10
//   mov rdx, r8                                    ; second argument -> rdx
//   mov eax, ecx                                   ; service number
//   test byte ptr [KUSER_SHARED_DATA + 0x308], 1   ; OS selects int 2Eh when this byte is set
//   jne  +3
//   syscall
//   ret
//   int  2Eh
//   ret
// The KUSER_SHARED_DATA check mirrors the OS stub instead of assuming `syscall` is always taken.
constexpr unsigned char SyscallGateImage[] = {
    0x4C, 0x8B, 0xD2, 0x4C, 0x89, 0xC2, 0x89, 0xC8,
    0xF6, 0x04, 0x25, 0x08, 0x03, 0xFE, 0x7F, 0x01,
    0x75, 0x03, 0x0F, 0x05, 0xC3, 0xCD, 0x2E, 0xC3,
};
static_assert(sizeof(SyscallGateImage) == 24);
static_assert(SyscallGateImage[0] == 0x4C && SyscallGateImage[1] == 0x8B && SyscallGateImage[2] == 0xD2 &&
              SyscallGateImage[3] == 0x4C && SyscallGateImage[4] == 0x89 && SyscallGateImage[5] == 0xC2 &&
              SyscallGateImage[6] == 0x89 && SyscallGateImage[7] == 0xC8);
static_assert(SyscallGateImage[8] == 0xF6 && SyscallGateImage[9] == 0x04 && SyscallGateImage[10] == 0x25 &&
              SyscallGateImage[15] == 0x01);
static_assert(SyscallGateImage[16] == 0x75 && SyscallGateImage[17] == 0x03 &&
              SyscallGateImage[18] == 0x0F && SyscallGateImage[19] == 0x05 && SyscallGateImage[20] == 0xC3);
static_assert(SyscallGateImage[21] == 0xCD && SyscallGateImage[22] == 0x2E && SyscallGateImage[23] == 0xC3);
using GateFunction = DWORD (*)(DWORD number, ULONG_PTR first, ULONG_PTR second);

struct ResolvedAffinity
{
    GateFunction gate = nullptr;
    DWORD setService = 0;
    DWORD getService = 0;
    NativeAffinityStatus status = NativeAffinityStatus::ModuleUnavailable;
    DWORD failureError = ERROR_MOD_NOT_FOUND;
};

constexpr DWORD ErrorForStatus(NativeAffinityStatus status, DWORD systemError) noexcept
{
    switch (status)
    {
    case NativeAffinityStatus::ModuleUnavailable:
        return ERROR_MOD_NOT_FOUND;
    case NativeAffinityStatus::EntryPointMissing:
        return ERROR_PROC_NOT_FOUND;
    case NativeAffinityStatus::StubUnrecognized:
    case NativeAffinityStatus::ServiceOutOfRange:
        return ERROR_INVALID_DATA;
    case NativeAffinityStatus::GateAllocationFailed:
        return systemError != ERROR_SUCCESS ? systemError : ERROR_NOT_ENOUGH_MEMORY;
    case NativeAffinityStatus::Ready:
    default:
        return ERROR_SUCCESS;
    }
}

// Reads the service number encoded in an intact win32u x64 stub:
//   4C 8B D1        mov r10, rcx
//   B8 xx xx xx xx  mov eax, imm32
//   ...             0F 05 syscall within the short stub
// A jmp hook at the entry, a different stub family, a missing syscall instruction or an immediate
// outside the win32k table range is rejected with its own status instead of being guessed around.
NativeAffinityStatus ParseServiceNumber(const unsigned char *stub, DWORD &number) noexcept
{
    number = 0;
    if (stub[0] != 0x4C || stub[1] != 0x8B || stub[2] != 0xD1 || stub[3] != 0xB8)
        return NativeAffinityStatus::StubUnrecognized;
    bool hasSyscall = false;
    for (std::size_t index = 8; index + 1 < StubPrefix; ++index)
    {
        if (stub[index] == 0x0F && stub[index + 1] == 0x05)
        {
            hasSyscall = true;
            break;
        }
    }
    if (!hasSyscall)
        return NativeAffinityStatus::StubUnrecognized;
    DWORD value = 0;
    std::memcpy(&value, stub + 4, sizeof(value));
    if (value < FirstWin32kService || value > LastWin32kService)
        return NativeAffinityStatus::ServiceOutOfRange;
    number = value;
    return NativeAffinityStatus::Ready;
}

GateFunction BuildGate(DWORD &failureError) noexcept
{
    failureError = ERROR_SUCCESS;
    void *memory =
        VirtualAlloc(nullptr, sizeof(SyscallGateImage), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!memory)
    {
        failureError = GetLastError();
        return nullptr;
    }
    std::memcpy(memory, SyscallGateImage, sizeof(SyscallGateImage));
    DWORD previous = 0;
    if (!VirtualProtect(memory, sizeof(SyscallGateImage), PAGE_EXECUTE_READ, &previous))
    {
        failureError = GetLastError();
        VirtualFree(memory, 0, MEM_RELEASE);
        return nullptr;
    }
    // The gate lives for the process lifetime: it is a read-only page shared by every call and
    // freeing it during shutdown could race a thread still inside the resolver's call path.
    return reinterpret_cast<GateFunction>(memory);
}

const ResolvedAffinity &ResolveNativeAffinity() noexcept
{
    static const ResolvedAffinity resolved = [] {
        ResolvedAffinity result{};
        HMODULE win32u = GetModuleHandleW(L"win32u.dll");
        if (!win32u)
            win32u = LoadLibraryW(L"win32u.dll");
        if (!win32u)
        {
            result.status = NativeAffinityStatus::ModuleUnavailable;
            result.failureError = ErrorForStatus(result.status, GetLastError());
            return result;
        }
        const auto *setStub = reinterpret_cast<const unsigned char *>(
            GetProcAddress(win32u, "NtUserSetWindowDisplayAffinity"));
        const auto *getStub = reinterpret_cast<const unsigned char *>(
            GetProcAddress(win32u, "NtUserGetWindowDisplayAffinity"));
        if (!setStub || !getStub)
        {
            result.status = NativeAffinityStatus::EntryPointMissing;
            result.failureError = ErrorForStatus(result.status, ERROR_SUCCESS);
            return result;
        }
        result.status = ParseServiceNumber(setStub, result.setService);
        if (result.status == NativeAffinityStatus::Ready)
            result.status = ParseServiceNumber(getStub, result.getService);
        if (result.status != NativeAffinityStatus::Ready)
        {
            result.failureError = ErrorForStatus(result.status, ERROR_SUCCESS);
            return result;
        }
        result.gate = BuildGate(result.failureError);
        if (!result.gate)
        {
            result.status = NativeAffinityStatus::GateAllocationFailed;
            result.failureError = ErrorForStatus(result.status, result.failureError);
            return result;
        }
        result.status = NativeAffinityStatus::Ready;
        result.failureError = ERROR_SUCCESS;
        return result;
    }();
    return resolved;
}
} // namespace

NativeAffinityStatus NativeDisplayAffinityStatus() noexcept
{
    return ResolveNativeAffinity().status;
}

const char *NativeDisplayAffinityStatusName(NativeAffinityStatus status) noexcept
{
    switch (status)
    {
    case NativeAffinityStatus::Ready:
        return "ready";
    case NativeAffinityStatus::ModuleUnavailable:
        return "win32u.dll unavailable";
    case NativeAffinityStatus::EntryPointMissing:
        return "win32u NtUser* affinity entry point missing";
    case NativeAffinityStatus::StubUnrecognized:
        return "win32u stub shape unrecognized (hooked or changed build)";
    case NativeAffinityStatus::ServiceOutOfRange:
        return "win32u stub service number outside the win32k range";
    case NativeAffinityStatus::GateAllocationFailed:
        return "syscall gate page allocation failed";
    }
    return "unknown";
}

bool SetWindowDisplayAffinityNative(HWND window, DWORD affinity) noexcept
{
    const ResolvedAffinity &native = ResolveNativeAffinity();
    if (native.status != NativeAffinityStatus::Ready)
    {
        SetLastError(native.failureError);
        return false;
    }
    return native.gate(native.setService, reinterpret_cast<ULONG_PTR>(window),
                       static_cast<ULONG_PTR>(affinity)) != 0;
}

bool GetWindowDisplayAffinityNative(HWND window, DWORD *affinity) noexcept
{
    if (!affinity)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    const ResolvedAffinity &native = ResolveNativeAffinity();
    if (native.status != NativeAffinityStatus::Ready)
    {
        SetLastError(native.failureError);
        return false;
    }
    DWORD value = 0;
    if (native.gate(native.getService, reinterpret_cast<ULONG_PTR>(window),
                    reinterpret_cast<ULONG_PTR>(&value)) == 0)
        return false;
    *affinity = value;
    return true;
}
} // namespace meldra::hosting::detail
