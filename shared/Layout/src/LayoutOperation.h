#pragma once
#include <cstddef>
#include <meldra/layout/Layout.h>
#include <memory_resource>
#include <optional>
#include <unordered_map>

namespace meldra::layout::detail
{
// Reuse pure content measurements only within one Measure/Arrange operation. Effective content
// width is the constraint: fixed and allocated border widths may resolve to the same content width.
struct MeasurementContext
{
    explicit MeasurementContext(const Node &node) : root(&node)
    {
    }
    const Node *root;
    struct Key
    {
        const Node *node;
        float width;
        bool operator==(const Key &) const = default;
    };
    struct Hash
    {
        std::size_t operator()(Key key) const
        {
            const auto node = std::hash<const Node *>{}(key.node);
            return node ^ (std::hash<float>{}(key.width) + (node << 6) + (node >> 2));
        }
    };
    struct Cache
    {
        Cache()
        {
        } // Leave arena bytes uninitialized; only allocated entries are read.
        alignas(std::max_align_t) std::byte buffer[2048];
        std::pmr::monotonic_buffer_resource memory{buffer, sizeof(buffer)};
        std::pmr::unordered_map<Key, Size, Hash> contents{&memory};
    };
    // Leaf-only and constant-content operations need no cache initialization.
    std::optional<Cache> cache;
};
// The context belongs to one pure grid construction/arrangement only.
Size Measure(const Node &node, float width, MeasurementContext &context);
// Grid roots have fixed widths; moving their vectors keeps descendant addresses stable.
void RelocateFixedRoot(const Node &from, const Node &to, MeasurementContext &context);
void ArrangeNaturalHeight(Node &node, float width, MeasurementContext &context);
} // namespace meldra::layout::detail
