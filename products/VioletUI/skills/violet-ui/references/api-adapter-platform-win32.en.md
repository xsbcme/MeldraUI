# VioletUI 0.14.0 · Win32 platform input and services

[中文](api-adapter-platform-win32.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Window messages, DPI, input, clipboard, IME and cursor; the customer still owns the window, device and Present.

## meldra/platforms/Win32.h

```cpp
#pragma once
#include <Windows.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
namespace meldra::platforms
{
class Win32
{
  public:
    Win32(Runtime &runtime, HWND window);
    ~Win32();
    Win32(const Win32 &) = delete;
    Win32 &operator=(const Win32 &) = delete;
    static void EnableDpiAwareness();
    // Forward messages before applying application input policy. true handles only platform service messages.
    // UI input capture requests are frame snapshots; they do not replace forwarding release/focus events.
    bool ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam);
    FrameInfo Frame();
    void Apply(const input::HostEffects &effects);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::platforms
```
