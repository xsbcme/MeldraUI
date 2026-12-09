#include <meldra/graphics/RenderFrame.h>
namespace meldra::graphics
{
std::size_t RenderFrame::VertexCount() const
{
    std::size_t count = 0;
    for (const auto &mesh : meshes)
        count += mesh.vertices.size();
    return count;
}
} // namespace meldra::graphics
