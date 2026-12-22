# VioletUI 0.14.0 · DX9 renderer

[中文](api-adapter-renderer-dx9.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Optional source renderer consuming neutral RenderFrame; it creates no customer swap chain.

## meldra/renderers/Dx9.h

```cpp
#pragma once
#include <d3d9.h>
#include <meldra/graphics/RenderFrame.h>
#include <memory>
namespace meldra::renderers
{
class Dx9
{
  public:
    explicit Dx9(IDirect3DDevice9 *device);
    ~Dx9();
    Dx9(const Dx9 &) = delete;
    Dx9 &operator=(const Dx9 &) = delete;
    void Render(const graphics::RenderFrame &frame);
    // Call only after this device has completed all UI submissions.
    void ResetResources();
    void Invalidate();
    void Recreate();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace meldra::renderers
```
