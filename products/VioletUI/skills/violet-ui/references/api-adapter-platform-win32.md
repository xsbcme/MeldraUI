# VioletUI 0.14.0 · Win32 平台输入与服务

**中文** | [English](api-adapter-platform-win32.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- 窗口消息、DPI、输入、剪贴板、IME 与光标；客户仍拥有窗口、设备和 Present。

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
