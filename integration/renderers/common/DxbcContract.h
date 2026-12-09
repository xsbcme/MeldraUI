#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <compare>
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace meldra::renderers::detail
{
// A bounded reader for the legacy FXC containers supported by UI contract 1.
// This checks interface compatibility, not shader semantics or untrusted program safety.
class DxbcBytes
{
  public:
    explicit DxbcBytes(std::span<const std::byte> bytes) : bytes_(bytes)
    {
    }
    std::size_t Size() const
    {
        return bytes_.size();
    }
    DxbcBytes Slice(std::size_t offset, std::size_t size) const
    {
        if (offset > Size() || size > Size() - offset)
            throw std::invalid_argument("UI shader DXBC contains an out-of-range record");
        return DxbcBytes(bytes_.subspan(offset, size));
    }
    std::uint32_t U32(std::size_t offset) const
    {
        const auto word = Slice(offset, 4);
        std::uint32_t value;
        std::memcpy(&value, word.bytes_.data(), 4);
        return value;
    }
    std::string Name(std::size_t offset) const
    {
        const auto text = Slice(offset, Size() - std::min(offset, Size()));
        const auto end = std::find(text.bytes_.begin(), text.bytes_.end(), std::byte{});
        if (end == text.bytes_.end())
            throw std::invalid_argument("UI shader DXBC contains an unterminated name");
        std::string result(reinterpret_cast<const char *>(text.bytes_.data()),
                           static_cast<std::size_t>(end - text.bytes_.begin()));
        for (char &c : result)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return result;
    }
    void Records(std::size_t offset, std::size_t count, std::size_t stride) const
    {
        if (offset > Size() || count > (Size() - offset) / stride)
            throw std::invalid_argument("UI shader DXBC record table is truncated");
    }

  private:
    std::span<const std::byte> bytes_;
};
constexpr std::uint32_t DxbcTag(char a, char b, char c, char d)
{
    return static_cast<std::uint32_t>(a) | (static_cast<std::uint32_t>(b) << 8) |
           (static_cast<std::uint32_t>(c) << 16) | (static_cast<std::uint32_t>(d) << 24);
}
struct DxbcParameter
{
    std::string name;
    std::array<std::uint32_t, 5> fields; // semantic index, system value, type, register, component mask
    auto operator<=>(const DxbcParameter &) const = default;
};
struct DxbcVariable
{
    std::uint32_t offset, size;
    std::array<std::uint32_t, 3> type; // packed class/type, rows/columns, elements/members
    auto operator<=>(const DxbcVariable &) const = default;
};
struct DxbcBuffer
{
    std::uint32_t size, type;
    std::vector<DxbcVariable> variables;
    auto operator<=>(const DxbcBuffer &) const = default;
};
struct DxbcInterface
{
    std::vector<DxbcParameter> inputs, outputs;
    std::vector<std::array<std::uint32_t, 7>> resources;
    std::vector<DxbcBuffer> buffers;
    bool operator==(const DxbcInterface &) const = default;
};
inline std::vector<DxbcParameter> ReadSignature(DxbcBytes data)
{
    const auto count = data.U32(0);
    // Contract 1 uses legacy ISGN/OSGN (24-byte records). New signature forms require review.
    if (data.U32(4) != 8)
        throw std::invalid_argument("UI shader signature record format is unsupported");
    data.Records(8, count, 24);
    std::vector<DxbcParameter> result;
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto offset = 8 + i * 24;
        result.push_back({data.Name(data.U32(offset)),
                          {data.U32(offset + 4), data.U32(offset + 8), data.U32(offset + 12),
                           data.U32(offset + 16), data.U32(offset + 20) & 0xff}});
    }
    std::sort(result.begin(), result.end());
    return result;
}
inline void ReadResources(DxbcBytes data, std::uint32_t model, DxbcInterface &result)
{
    const auto bufferCount = data.U32(0), bufferOffset = data.U32(4);
    const auto resourceCount = data.U32(8), resourceOffset = data.U32(12);
    if (model == 0x50 &&
        (data.U32(28) != DxbcTag('R', 'D', '1', '1') || data.U32(32) != 60 || data.U32(36) != 24 ||
         data.U32(40) != 32 || data.U32(44) != 40 || data.U32(48) != 36))
        throw std::invalid_argument("UI shader reflection record format is unsupported");
    data.Records(resourceOffset, resourceCount, 32);
    for (std::size_t i = 0; i < resourceCount; ++i)
    {
        const auto offset = resourceOffset + i * 32;
        data.Name(data.U32(offset));
        std::array<std::uint32_t, 7> resource{};
        for (std::size_t field = 0; field < resource.size(); ++field)
            resource[field] = data.U32(offset + 4 + field * 4);
        resource[6] &= ~1u; // Explicit register naming does not change the binding contract.
        result.resources.push_back(resource);
    }
    std::sort(result.resources.begin(), result.resources.end());
    data.Records(bufferOffset, bufferCount, 24);
    for (std::size_t i = 0; i < bufferCount; ++i)
    {
        const auto offset = bufferOffset + i * 24;
        data.Name(data.U32(offset));
        DxbcBuffer buffer{data.U32(offset + 12), data.U32(offset + 20), {}};
        const auto count = data.U32(offset + 4), variables = data.U32(offset + 8);
        const std::size_t stride = model >= 0x50 ? 40 : 24;
        data.Records(variables, count, stride);
        for (std::size_t variable = 0; variable < count; ++variable)
        {
            const auto v = variables + variable * stride;
            data.Name(data.U32(v));
            const std::size_t type = data.U32(v + 16);
            if (data.U32(type + 8) >> 16)
                throw std::invalid_argument("UI shader contract does not support constant-buffer structs");
            buffer.variables.push_back(
                {data.U32(v + 4), data.U32(v + 8), {data.U32(type), data.U32(type + 4), data.U32(type + 8)}});
        }
        std::sort(buffer.variables.begin(), buffer.variables.end());
        result.buffers.push_back(std::move(buffer));
    }
    // Buffer order follows resource declaration order; contract 1 has only one vertex buffer.
}
inline DxbcInterface ReadDxbcContract(std::span<const std::byte> code, std::uint32_t expectedProgram)
{
    DxbcBytes data(code);
    if (data.U32(0) != DxbcTag('D', 'X', 'B', 'C') || data.U32(20) != 1 || data.U32(24) != code.size())
        throw std::invalid_argument("UI shader requires a complete legacy DXBC container");
    const auto count = data.U32(28);
    data.Records(32, count, 4);
    const std::size_t headerEnd = 32 + std::size_t(count) * 4;
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    std::vector<std::uint32_t> tags;
    DxbcBytes inputs({}), outputs({}), resources({});
    bool hasInputs = false, hasOutputs = false, hasResources = false, hasProgram = false;
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto offset = data.U32(32 + i * 4);
        if (offset < headerEnd || offset % 4)
            throw std::invalid_argument("UI shader DXBC chunk overlaps its header or is unaligned");
        const auto tag = data.U32(offset), size = data.U32(std::size_t(offset) + 4);
        const auto chunk = data.Slice(std::size_t(offset) + 8, size);
        ranges.emplace_back(offset, std::size_t(offset) + 8 + size);
        if (std::find(tags.begin(), tags.end(), tag) != tags.end())
            throw std::invalid_argument("UI shader DXBC has duplicate chunks");
        tags.push_back(tag);
        if (tag == DxbcTag('I', 'S', 'G', 'N'))
        {
            inputs = chunk;
            hasInputs = true;
        }
        if (tag == DxbcTag('O', 'S', 'G', 'N'))
        {
            outputs = chunk;
            hasOutputs = true;
        }
        if (tag == DxbcTag('R', 'D', 'E', 'F'))
        {
            resources = chunk;
            hasResources = true;
        }
        if (tag == DxbcTag('S', 'H', 'D', 'R') || tag == DxbcTag('S', 'H', 'E', 'X'))
        {
            if (hasProgram || chunk.U32(0) != expectedProgram || chunk.U32(4) != size / 4 || size % 4)
                throw std::invalid_argument(
                    "UI shader stage/profile does not match this renderer's baseline");
            hasProgram = true;
            for (std::size_t word = 2; word < size / 4;)
            {
                const auto token = chunk.U32(word * 4);
                const auto opcode = token & 0x7ff;
                // Custom-data blocks carry their full word count in the following word.
                const auto length = opcode == 53 ? chunk.U32((word + 1) * 4) : (token >> 24) & 0x7f;
                if (!length || length > size / 4 - word)
                    throw std::invalid_argument("UI shader instruction stream is truncated");
                // Allow only refactoring/skip-optimization hints, no optional shader feature flags.
                if (opcode == 106 && (token & 0x00fff800u & ~0x8800u))
                    throw std::invalid_argument("UI shader requests features outside its baseline profile");
                word += length;
            }
        }
        if (tag == DxbcTag('S', 'F', 'I', '0') && (size != 8 || chunk.U32(0) || chunk.U32(4)))
            throw std::invalid_argument("UI shader requests optional features outside contract 1");
        if (tag != DxbcTag('I', 'S', 'G', 'N') && tag != DxbcTag('O', 'S', 'G', 'N') &&
            tag != DxbcTag('R', 'D', 'E', 'F') && tag != DxbcTag('S', 'H', 'D', 'R') &&
            tag != DxbcTag('S', 'H', 'E', 'X') && tag != DxbcTag('S', 'F', 'I', '0') &&
            tag != DxbcTag('S', 'T', 'A', 'T') && tag != DxbcTag('S', 'D', 'B', 'G') &&
            tag != DxbcTag('S', 'P', 'D', 'B') && tag != DxbcTag('P', 'R', 'I', 'V'))
            throw std::invalid_argument("UI shader DXBC chunk format is unsupported by contract 1");
    }
    std::sort(ranges.begin(), ranges.end());
    for (std::size_t i = 1; i < ranges.size(); ++i)
        if (ranges[i].first < ranges[i - 1].second)
            throw std::invalid_argument("UI shader DXBC chunks overlap");
    if (!hasProgram || !hasInputs || !hasOutputs || !hasResources)
        throw std::invalid_argument(
            "UI shader requires program, signatures and unstripped reflection metadata");
    // RDEF encodes stage differently from SHDR, but its model must agree.
    if ((resources.U32(16) & 0xffff) != (((expectedProgram >> 4) & 0xf) << 8 | (expectedProgram & 0xf)))
        throw std::invalid_argument("UI shader reflection profile disagrees with its program");
    DxbcInterface result;
    result.inputs = ReadSignature(inputs);
    result.outputs = ReadSignature(outputs);
    ReadResources(resources, expectedProgram & 0xff, result);
    return result;
}
inline DxbcInterface UiDxbcContract(bool vertex)
{
    DxbcInterface result;
    const std::vector<DxbcParameter> varying{
        {"COLOR", {0, 0, 3, 1, 15}}, {"SV_POSITION", {0, 1, 3, 0, 15}}, {"TEXCOORD", {0, 0, 3, 2, 3}}};
    if (vertex)
    {
        result.inputs = {
            {"COLOR", {0, 0, 3, 1, 15}}, {"POSITION", {0, 0, 3, 0, 3}}, {"TEXCOORD", {0, 0, 3, 2, 3}}};
        result.outputs = varying;
        result.resources = {{{0, 0, 0, 0, 0, 1, 0}}};
        result.buffers = {{64, 0, {{0, 64, {0x00030003, 0x00040004, 0}}}}};
    }
    else
    {
        result.inputs = varying;
        result.outputs = {{"SV_TARGET", {0, 0, 3, 0, 15}}};
        result.resources = {{{2, 5, 4, 0xffffffff, 0, 1, 12}}, {{3, 0, 0, 0, 0, 1, 0}}};
    }
    return result;
}
inline void ValidateDxbcContract(std::span<const std::byte> supplied, std::uint32_t program)
{
    // An explicit schema prevents builtins and an accidentally changed adapter from silently drifting.
    if (ReadDxbcContract(supplied, program) != UiDxbcContract((program >> 16) == 1))
        throw std::invalid_argument(
            "UI shader interface mismatch: signatures, projection buffer or resource bindings");
}
} // namespace meldra::renderers::detail
