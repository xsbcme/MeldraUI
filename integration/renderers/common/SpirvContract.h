#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace meldra::renderers::detail
{
// Narrow interface reader for contract 1, not a replacement for spirv-val or driver validation.
class SpirvContract
{
    struct Type
    {
        std::uint32_t opcode;
        std::vector<std::uint32_t> operands;
    };
    using Decorations = std::vector<std::vector<std::uint32_t>>;
    std::map<std::uint32_t, Type> types_;
    std::map<std::uint32_t, Decorations> decorations_;
    std::map<std::pair<std::uint32_t, std::uint32_t>, Decorations> members_;
    std::uint32_t bound_ = 0;
    static void Require(bool value, const char *message)
    {
        if (!value)
            throw std::invalid_argument(message);
    }
    static std::string Text(std::span<const std::uint32_t> words)
    {
        const auto *bytes = reinterpret_cast<const char *>(words.data());
        const auto size = words.size_bytes();
        const auto *end = static_cast<const char *>(std::memchr(bytes, 0, size));
        Require(end != nullptr, "Vulkan shader contains an unterminated string");
        return {bytes, static_cast<std::size_t>(end - bytes)};
    }
    static std::string Qualifiers(Decorations decorations)
    {
        std::sort(decorations.begin(), decorations.end());
        std::string result;
        for (const auto &decoration : decorations)
        {
            result += '[';
            for (std::size_t i = 0; i < decoration.size(); ++i)
            {
                if (i)
                    result += ':';
                result += std::to_string(decoration[i]);
            }
            result += ']';
        }
        return result;
    }
    const Type &Get(std::uint32_t id) const
    {
        auto found = types_.find(id);
        Require(id && id < bound_ && found != types_.end(),
                "Vulkan shader references an unknown interface type");
        return found->second;
    }
    std::string Describe(std::uint32_t id, unsigned depth = 0)
    {
        Require(depth < 16, "Vulkan shader interface type nesting is unsupported");
        const auto &type = Get(id);
        const auto &args = type.operands;
        const auto qualifier = Qualifiers(decorations_[id]);
        switch (type.opcode)
        {
        case 22:
            Require(args.size() == 1 && args[0] == 32, "Vulkan UI requires 32-bit float interfaces");
            return "f32" + qualifier;
        case 23:
            Require(args.size() == 2, "Vulkan shader vector type is malformed");
            return "vec" + std::to_string(args[1]) + qualifier + '(' + Describe(args[0], depth + 1) + ')';
        case 25: {
            Require(args.size() == 7, "Vulkan shader image type is unsupported");
            std::string result = "image" + qualifier + '(' + Describe(args[0], depth + 1);
            for (std::size_t i = 1; i < args.size(); ++i)
                result += ',' + std::to_string(args[i]);
            return result + ')';
        }
        case 27:
            Require(args.size() == 1, "Vulkan shader sampled-image type is malformed");
            return "sampled" + qualifier + '(' + Describe(args[0], depth + 1) + ')';
        case 30: {
            std::string result = "struct" + qualifier + '(';
            for (std::size_t i = 0; i < args.size(); ++i)
            {
                if (i)
                    result += ',';
                result +=
                    Qualifiers(members_[{id, static_cast<std::uint32_t>(i)}]) + Describe(args[i], depth + 1);
            }
            return result + ')';
        }
        default:
            throw std::invalid_argument("Vulkan shader interface type is outside UI contract 1");
        }
    }

  public:
    void Validate(std::span<const std::uint32_t> words, std::uint32_t apiVersion, bool vertex)
    {
        Require(words.size() >= 5 && words[0] == 0x07230203 && words[4] == 0 && words[3] > 0,
                "Vulkan shader SPIR-V header is invalid");
        // Core Vulkan 1.0/1.1/1.2/1.3 provide SPIR-V 1.0/1.3/1.5/1.6 respectively.
        const auto apiMajor = (apiVersion >> 22) & 0x7f, apiMinor = (apiVersion >> 12) & 0x3ff;
        Require((apiVersion >> 29) == 0 && apiMajor == 1, "Unsupported Vulkan API variant/version");
        const unsigned maxMinor = apiMinor == 0 ? 0 : apiMinor == 1 ? 3 : apiMinor == 2 ? 5 : 6;
        Require((words[1] & 0xffff00ffu) == 0x00010000 && ((words[1] >> 8) & 0xff) <= maxMinor,
                "Vulkan shader SPIR-V version exceeds the selected API baseline");
        bound_ = words[3];
        std::vector<std::array<std::uint32_t, 3>> variables;
        bool shader = false, memory = false, entry = false, origin = false;
        for (std::size_t offset = 5; offset < words.size();)
        {
            const auto count = words[offset] >> 16, opcode = words[offset] & 0xffff;
            Require(count && count <= words.size() - offset, "Vulkan shader instruction stream is truncated");
            const auto args = words.subspan(offset + 1, count - 1);
            if (opcode == 17)
            {
                Require(args.size() == 1 && args[0] <= 1,
                        "Vulkan shader requests optional capabilities outside contract 1");
                shader |= args[0] == 1;
            }
            if (opcode == 10 || opcode == 73 || opcode == 74 || opcode == 75 || opcode == 332)
                throw std::invalid_argument(
                    "Vulkan shader extensions/grouped decorations require a different contract");
            if (opcode == 11)
                Require(args.size() >= 2 && Text(args.subspan(1)) == "GLSL.std.450",
                        "Vulkan shader extended instruction set is unsupported");
            if (opcode == 14)
            {
                Require(!memory && args.size() == 2 && args[0] == 0 && args[1] == 1,
                        "Vulkan shader requires Logical GLSL450 memory model");
                memory = true;
            }
            if (opcode == 15)
            {
                Require(!entry && args.size() >= 3 && args[0] == (vertex ? 0u : 4u) &&
                            Text(args.subspan(2)) == "main",
                        "Vulkan shader requires one main entry point matching its stage");
                entry = true;
            }
            if (opcode == 16)
            {
                Require(!vertex && !origin && args.size() == 2 && args[1] == 7,
                        "Vulkan shader execution mode is outside UI contract 1");
                origin = true;
            }
            if (opcode >= 19 && opcode <= 33)
            {
                Require(!args.empty() && args[0] && args[0] < bound_ && !types_.contains(args[0]),
                        "Vulkan shader type ID is invalid or duplicated");
                types_.emplace(args[0], Type{opcode, {args.begin() + 1, args.end()}});
            }
            if (opcode == 71)
            {
                Require(args.size() >= 2 && args[0] && args[0] < bound_,
                        "Vulkan shader decoration is malformed");
                decorations_[args[0]].emplace_back(args.begin() + 1, args.end());
            }
            if (opcode == 72)
            {
                Require(args.size() >= 3 && args[0] && args[0] < bound_,
                        "Vulkan shader member decoration is malformed");
                members_[{args[0], args[1]}].emplace_back(args.begin() + 2, args.end());
            }
            if (opcode == 59)
            {
                Require(args.size() >= 3 && args[1] && args[1] < bound_,
                        "Vulkan shader variable is malformed");
                if (args[2] != 6 && args[2] != 7)
                    variables.push_back({args[0], args[1], args[2]});
            }
            offset += count;
        }
        Require(shader && memory && entry && (vertex || origin),
                "Vulkan shader module declarations are incomplete");
        std::vector<std::string> actual;
        for (const auto &[typeId, id, storage] : variables)
        {
            const auto &pointer = Get(typeId);
            Require(pointer.opcode == 32 && pointer.operands.size() == 2 && pointer.operands[0] == storage,
                    "Vulkan shader variable pointer is incompatible");
            actual.push_back(std::to_string(storage) + Qualifiers(decorations_[id]) +
                             Describe(pointer.operands[1]));
        }
        std::vector<std::string> expected =
            vertex ? std::vector<std::string>{"1[30:0]vec2(f32)",
                                              "1[30:1]vec2(f32)",
                                              "1[30:2]vec4(f32)",
                                              "3[30:0]struct(vec4(f32),vec2(f32))",
                                              "3struct[2]([11:0]vec4(f32))",
                                              "9struct[2]([35:0]vec2(f32),[35:8]vec2(f32))"}
                   : std::vector<std::string>{"0[33:0][34:0]sampled(image(f32,1,0,0,0,1,0))",
                                              "1[30:0]struct(vec4(f32),vec2(f32))", "3[30:0]vec4(f32)"};
        std::sort(actual.begin(), actual.end());
        std::sort(expected.begin(), expected.end());
        Require(actual == expected,
                "Vulkan shader interface mismatch: locations, descriptors, builtins or push constants");
    }
};
inline void ValidateSpirvContract(std::span<const std::uint32_t> words, std::uint32_t apiVersion, bool vertex)
{
    SpirvContract{}.Validate(words, apiVersion, vertex);
}
} // namespace meldra::renderers::detail
