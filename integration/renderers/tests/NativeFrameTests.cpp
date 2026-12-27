#include <NativeFrame.h>
#include <array>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace meldra;
std::size_t allocations = 0, uploads = 0, destroys = 0;
bool countAllocations = false;
void *Allocate(std::size_t bytes, void *)
{
    if (countAllocations)
        ++allocations;
    return std::malloc(bytes);
}
void Free(void *memory, void *)
{
    std::free(memory);
}
void Upload(ImTextureData *texture)
{
    if (texture->Status == ImTextureStatus_WantDestroy)
    {
        ++destroys;
        texture->SetTexID(ImTextureID_Invalid);
        texture->SetStatus(ImTextureStatus_Destroyed);
    }
    else
    {
        ++uploads;
        texture->SetTexID(uploads);
        texture->SetStatus(ImTextureStatus_OK);
    }
}
void Require(bool value, const char *reason)
{
    if (!value)
        throw std::runtime_error(reason);
}
graphics::RenderFrame Frame(std::size_t meshes)
{
    graphics::RenderFrame frame;
    frame.owner = 1;
    frame.displayOriginPx = {4, 8};
    frame.displaySizePx = {640, 480};
    frame.framebufferScale = {2, 2};
    const ImageHandle image{1, 1, 1};
    frame.textures.push_back(
        {image, 1, 1, 1, std::make_shared<const std::vector<std::byte>>(4, std::byte{255})});
    graphics::Mesh mesh;
    mesh.vertices = {
        {{0, 0}, {0, 0}, 0xffffffff}, {{10, 0}, {1, 0}, 0xffffffff}, {{0, 10}, {0, 1}, 0xffffffff}};
    mesh.indices = {0, 1, 2};
    mesh.batches.push_back({{0, 0, 640, 480}, image, 0, 3, 0});
    frame.meshes.assign(meshes, mesh);
    return frame;
}
void Tests()
{
    integration::detail::NativeFrame consumer;
    integration::detail::NativeScope scope(consumer.Context());
    auto frame = Frame(8);
    auto *data = consumer.Prepare(frame, Upload);
    const auto *list = data->CmdLists[0];
    const auto *vertices = list->VtxBuffer.Data;
    const auto *indices = list->IdxBuffer.Data;
    const auto *commands = list->CmdBuffer.Data;
    Require(data->Valid && data->CmdListsCount == 8 && data->TotalVtxCount == 24 &&
                data->TotalIdxCount == 24 && uploads == 1,
            "Initial conversion or texture upload failed");
    allocations = 0;
    countAllocations = true;
    for (int i = 0; i < 10; ++i)
        data = consumer.Prepare(frame, Upload);
    countAllocations = false;
    Require(allocations == 0 && uploads == 1, "Stable frames must reuse native buffers and textures");
    Require(data->CmdLists[0] == list && list->VtxBuffer.Data == vertices &&
                list->IdxBuffer.Data == indices && list->CmdBuffer.Data == commands,
            "Stable frames must retain submission list capacity");
    Require(data->DisplayPos.x == 4 && data->DisplayPos.y == 8 && data->FramebufferScale.x == 2,
            "Display metadata must survive reuse");
    frame.meshes.resize(1);
    frame.meshes[0].vertices[1].position.x = 25;
    frame.meshes[0].batches[0].clipPx = {5, 6, 20, 30};
    data = consumer.Prepare(frame, Upload);
    Require(data->CmdListsCount == 1 && data->TotalVtxCount == 3 && data->TotalIdxCount == 3 &&
                data->CmdLists[0]->VtxBuffer[1].pos.x == 25 &&
                data->CmdLists[0]->CmdBuffer[0].ClipRect.z == 25,
            "Shrinking frames must submit only current data");
    frame.meshes.clear();
    data = consumer.Prepare(frame, Upload);
    Require(data->Valid && data->CmdListsCount == 0 && data->TotalIdxCount == 0 && data->TotalVtxCount == 0,
            "Empty frames must not submit retained lists");
    frame = Frame(16);
    data = consumer.Prepare(frame, Upload);
    Require(data->CmdListsCount == 16 && data->TotalVtxCount == 48, "Lists must grow after reuse");
    frame.meshes[0].vertices.resize(128);
    frame.meshes[0].indices.resize(192, 1);
    frame.meshes[0].batches.resize(64, frame.meshes[0].batches[0]);
    data = consumer.Prepare(frame, Upload);
    Require(data->CmdLists[0]->VtxBuffer.Size == 128 && data->CmdLists[0]->IdxBuffer.Size == 192 &&
                data->CmdLists[0]->CmdBuffer.Size == 64,
            "Individual buffers must grow");
    allocations = 0;
    countAllocations = true;
    consumer.Prepare(Frame(1), Upload);
    consumer.Prepare(frame, Upload);
    countAllocations = false;
    Require(allocations == 0, "Shrinking then regrowing within retained capacity must not allocate");

    auto invalid = Frame(1);
    const auto reject = [&] {
        bool rejected = false;
        try
        {
            consumer.Prepare(invalid, Upload);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Malformed frame must be rejected");
        Require(consumer.Prepare(frame, Upload)->CmdListsCount == 16,
                "A rejected frame must not poison later submission");
    };
    invalid.meshes[0].indices[0] = 1000000;
    reject();
    invalid = Frame(1);
    invalid.meshes[0].batches[0].indexCount = 4;
    reject();
    invalid = Frame(1);
    invalid.meshes[0].batches[0].vertexOffset = 1;
    reject();
    invalid = Frame(1);
    invalid.meshes[0].batches[0].image.owner = 2;
    reject();
    invalid = Frame(1);
    invalid.textures[0].width = 2;
    reject();

    frame.textures[0].revision = 2;
    frame.textures[0].pixels = std::make_shared<const std::vector<std::byte>>(4, std::byte{127});
    consumer.Prepare(frame, Upload);
    Require(uploads == 2, "New immutable texture revision must upload once");
    consumer.Prepare(Frame(1), Upload);
    Require(uploads == 3, "Retained old frames must be able to restore their texture revision");
    consumer.Reset(Upload);
    Require(destroys == 1 && !data->Valid, "Explicit reset must release resources and clear draw data");
    consumer.Prepare(frame, Upload);
    Require(uploads == 4, "Explicit reset must allow subsequent reuse");
    consumer.Reset(Upload);
}
} // namespace
int main()
{
    ImGui::SetAllocatorFunctions(Allocate, Free);
    try
    {
        Tests();
        std::cout << "PASS shared native conversion reuse and validation\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
