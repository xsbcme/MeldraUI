#pragma once
#include <Windows.h>
#include <meldra/graphics/RenderFrame.h>
#include <memory>
#include <stdexcept>
#include <string>
namespace meldra::demo
{
inline void Check(HRESULT result, const char *action)
{
    if (FAILED(result))
        throw std::runtime_error(std::string(action) + " (HRESULT " + std::to_string(result) + ")");
}
// An internal strategy shared by the four real demo executables, never a product API.
class Renderer
{
  public:
    virtual ~Renderer() = default;
    virtual void Initialize(HWND window, bool software) = 0;
    virtual void Resize(unsigned width, unsigned height) = 0;
    virtual bool NewFrame() = 0;
    virtual void Render(const graphics::RenderFrame &frame) = 0;
};
// Each executable links exactly one implementation.
std::unique_ptr<Renderer> CreateRenderer();
} // namespace meldra::demo
