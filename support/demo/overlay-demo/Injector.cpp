#include <Windows.h>
#include <TlHelp32.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <string>
namespace
{
std::wstring ErrorText(DWORD error)
{
    wchar_t *buffer = nullptr;
    const DWORD length = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, error, 0, reinterpret_cast<wchar_t *>(&buffer), 0, nullptr);
    std::wstring text = length && buffer ? std::wstring(buffer, length) : L"unknown error";
    if (buffer)
        LocalFree(buffer);
    return text;
}
std::wstring ModuleDirectory()
{
    std::array<wchar_t, 32768> buffer{};
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        return {};
    std::wstring path(buffer.data(), length);
    const std::size_t separator = path.find_last_of(L"\\/");
    return separator == std::wstring::npos ? std::wstring{} : path.substr(0, separator + 1);
}
std::wstring FullPath(const std::wstring &path)
{
    std::array<wchar_t, 32768> buffer{};
    const DWORD length = GetFullPathNameW(path.c_str(), static_cast<DWORD>(buffer.size()), buffer.data(), nullptr);
    return length && length < buffer.size() ? std::wstring(buffer.data(), length) : path;
}
std::wstring FileName(const std::wstring &path)
{
    const std::size_t separator = path.find_last_of(L"\\/");
    return separator == std::wstring::npos ? path : path.substr(separator + 1);
}
bool FindRemoteModule(DWORD pid, const std::wstring &moduleName, std::uintptr_t &base)
{
    for (int attempt = 0; attempt < 40; ++attempt)
    {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snapshot != INVALID_HANDLE_VALUE)
        {
            MODULEENTRY32W entry{sizeof(entry)};
            for (BOOL ok = Module32FirstW(snapshot, &entry); ok; ok = Module32NextW(snapshot, &entry))
            {
                if (_wcsicmp(entry.szModule, moduleName.c_str()) == 0)
                {
                    base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
                    CloseHandle(snapshot);
                    return true;
                }
            }
            CloseHandle(snapshot);
        }
        Sleep(50);
    }
    return false;
}
bool ExportRva(const std::wstring &dllPath, const char *name, std::uintptr_t &rva, std::wstring &error)
{
    HMODULE local = LoadLibraryExW(dllPath.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!local)
    {
        error = L"Cannot read overlay DLL exports: " + ErrorText(GetLastError());
        return false;
    }
    FARPROC procedure = GetProcAddress(local, name);
    if (!procedure)
    {
        error = L"Overlay DLL does not export the requested function";
        FreeLibrary(local);
        return false;
    }
    rva = reinterpret_cast<std::uintptr_t>(procedure) - reinterpret_cast<std::uintptr_t>(local);
    FreeLibrary(local);
    return true;
}
bool RunRemoteThread(HANDLE process, std::uintptr_t start, void *parameter, DWORD &exitCode,
                     std::wstring &error)
{
    HANDLE thread = CreateRemoteThread(process, nullptr, 0,
                                       reinterpret_cast<LPTHREAD_START_ROUTINE>(start), parameter, 0, nullptr);
    if (!thread)
    {
        error = L"CreateRemoteThread failed: " + ErrorText(GetLastError());
        return false;
    }
    const DWORD wait = WaitForSingleObject(thread, 10000);
    if (wait != WAIT_OBJECT_0)
    {
        error = L"Remote thread timed out";
        CloseHandle(thread);
        return false;
    }
    if (!GetExitCodeThread(thread, &exitCode))
    {
        error = L"GetExitCodeThread failed: " + ErrorText(GetLastError());
        CloseHandle(thread);
        return false;
    }
    CloseHandle(thread);
    return true;
}
void Usage()
{
    std::wcerr << L"usage: VioletUI.Overlay.Injector <pid> [--stop] [--dll <path>]\n";
}
} // namespace
int wmain(int argc, wchar_t **argv)
{
    if (argc < 2)
    {
        Usage();
        return 2;
    }
    const DWORD pid = std::wcstoul(argv[1], nullptr, 10);
    if (!pid)
    {
        Usage();
        return 2;
    }
    bool stop = false;
    std::wstring dllPath;
    for (int i = 2; i < argc; ++i)
    {
        if (std::wcscmp(argv[i], L"--stop") == 0)
            stop = true;
        else if (std::wcscmp(argv[i], L"--dll") == 0 && i + 1 < argc)
            dllPath = argv[++i];
        else
        {
            Usage();
            return 2;
        }
    }
    if (dllPath.empty())
        dllPath = ModuleDirectory() + L"VioletUI.Overlay.Injected.dll";
    dllPath = FullPath(dllPath);
    if (GetFileAttributesW(dllPath.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        std::wcerr << L"Overlay DLL not found: " << dllPath << L"\n";
        return 1;
    }
    const std::wstring moduleName = FileName(dllPath);
    HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION |
                                     PROCESS_VM_WRITE | PROCESS_VM_READ,
                                 FALSE, pid);
    if (!process)
    {
        std::wcerr << L"OpenProcess failed: " << ErrorText(GetLastError()) << L"\n";
        return 1;
    }
    std::wstring error;
    int result = 1;
    if (stop)
    {
        std::uintptr_t base = 0;
        if (!FindRemoteModule(pid, moduleName, base))
            error = L"Overlay DLL is not loaded in the target process";
        else
        {
            std::uintptr_t rva = 0;
            DWORD exitCode = 0;
            if (ExportRva(dllPath, "MeldraOverlayStop", rva, error) &&
                RunRemoteThread(process, base + rva, nullptr, exitCode, error) && exitCode != 0)
            {
                std::wcout << L"Overlay stop requested in pid " << pid << L"\n";
                result = 0;
            }
            else if (error.empty())
                error = L"Overlay stop function failed in the target process";
        }
    }
    else
    {
        const SIZE_T bytes = (dllPath.size() + 1) * sizeof(wchar_t);
        void *remotePath = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remotePath)
            error = L"VirtualAllocEx failed: " + ErrorText(GetLastError());
        else if (!WriteProcessMemory(process, remotePath, dllPath.c_str(), bytes, nullptr))
            error = L"WriteProcessMemory failed: " + ErrorText(GetLastError());
        if (error.empty())
        {
            HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
            FARPROC loadLibrary = kernel32 ? GetProcAddress(kernel32, "LoadLibraryW") : nullptr;
            DWORD exitCode = 0;
            if (!loadLibrary)
                error = L"Cannot resolve LoadLibraryW";
            else if (!RunRemoteThread(process, reinterpret_cast<std::uintptr_t>(loadLibrary), remotePath,
                                      exitCode, error))
            {
            }
            else if (!exitCode)
                error = L"LoadLibraryW failed in the target process";
        }
        if (remotePath)
            VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        if (error.empty())
        {
            std::uintptr_t base = 0;
            if (!FindRemoteModule(pid, moduleName, base))
                error = L"Overlay DLL did not appear in the target module list";
            else
            {
                std::uintptr_t rva = 0;
                DWORD exitCode = 0;
                if (ExportRva(dllPath, "MeldraOverlayStart", rva, error) &&
                    RunRemoteThread(process, base + rva, nullptr, exitCode, error))
                {
                    if (exitCode == 0)
                        error = L"MeldraOverlayStart failed in the target process";
                    else
                    {
                        std::wcout << L"Injected overlay DLL into pid " << pid << L" at 0x" << std::hex
                                   << static_cast<unsigned long long>(base) << std::dec << L"\n";
                        result = 0;
                    }
                }
            }
        }
    }
    if (!error.empty())
        std::wcerr << error << L"\n";
    CloseHandle(process);
    return result;
}
