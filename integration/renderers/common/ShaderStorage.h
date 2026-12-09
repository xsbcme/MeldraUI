#pragma once
#include "DxbcContract.h"
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>
namespace meldra::renderers::detail
{
struct ShaderStorage
{
    std::vector<std::byte> vertex, pixel;
    template <class Program> ShaderStorage(Program provided, Program builtin, std::uint32_t model)
    {
        if (provided.contractVersion != 1)
            throw std::invalid_argument("Unsupported UI shader contract version");
        if (provided.vertex.empty() && provided.pixel.empty())
            provided = builtin;
        ValidateDxbcContract(provided.vertex, 0x10000 | model);
        ValidateDxbcContract(provided.pixel, model);
        vertex.assign(provided.vertex.begin(), provided.vertex.end());
        pixel.assign(provided.pixel.begin(), provided.pixel.end());
    }
};
} // namespace meldra::renderers::detail
