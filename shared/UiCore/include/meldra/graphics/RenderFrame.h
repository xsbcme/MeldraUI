#pragma once
#include <cstddef>
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
#include <meldra/input/Input.h>
#include <memory>
#include <vector>
namespace meldra::graphics
{
struct Vertex
{
    Vec2 position, uv;
    Color color;
};
struct TextureSnapshot
{
    ImageHandle image;
    std::uint64_t revision = 0;
    unsigned width = 0, height = 0;
    // Immutable RGBA8 CPU storage retained by the frame, including after Runtime destruction.
    std::shared_ptr<const std::vector<std::byte>> pixels;
};
struct DrawBatch
{
    geometry::Rect clipPx;
    ImageHandle image;
    std::uint32_t indexOffset = 0, indexCount = 0, vertexOffset = 0;
};
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<DrawBatch> batches;
};
// Complete, owning snapshot. No native UI/GPU pointers or callbacks; may outlive the next frame.
struct RenderFrame
{
    std::uint64_t owner = 0, number = 0;
    Vec2 displayOriginPx{}, displaySizePx{}, framebufferScale{1, 1};
    std::vector<Mesh> meshes;
    std::vector<TextureSnapshot> textures;
    input::HostEffects hostEffects;
    std::size_t VertexCount() const;
};
} // namespace meldra::graphics
