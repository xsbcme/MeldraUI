# VioletUI 0.14.0 · DX9 提交器

**中文** | [English](api-adapter-renderer-dx9.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- 可选源码提交器；只消费中立 RenderFrame，不创建客户交换链。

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
