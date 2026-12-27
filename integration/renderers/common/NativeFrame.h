#pragma once
#include <algorithm>
#include <cstring>
#include <imgui.h>
#include <limits>
#include <map>
#include <meldra/graphics/RenderFrame.h>
#include <memory>
#include <stdexcept>
#include <tuple>
namespace meldra::integration::detail
{
class NativeScope
{
  public:
    explicit NativeScope(ImGuiContext *context) : previous_(ImGui::GetCurrentContext())
    {
        ImGui::SetCurrentContext(context);
    }
    ~NativeScope()
    {
        ImGui::SetCurrentContext(previous_);
    }
    NativeScope(const NativeScope &) = delete;

  private:
    ImGuiContext *previous_;
};
// Official submission code is a private implementation detail. Its context owns no product/UI state.
class NativeFrame
{
  public:
    using Upload = void (*)(ImTextureData *);
    NativeFrame()
    {
        auto *previous = ImGui::GetCurrentContext();
        context_ = ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().LogFilename = nullptr;
        ImGui::SetCurrentContext(previous);
    }
    ~NativeFrame()
    {
        lists_.clear();
        textures_.clear();
        auto *previous = ImGui::GetCurrentContext();
        ImGui::DestroyContext(context_);
        ImGui::SetCurrentContext(previous == context_ ? nullptr : previous);
    }
    ImGuiContext *Context() const
    {
        return context_;
    }
    ImDrawData *Prepare(const graphics::RenderFrame &frame, Upload upload)
    {
        data_.Clear();
        const auto key = [](ImageHandle h) { return std::tuple(h.owner, h.slot, h.generation); };
        for (const auto &source : frame.textures)
        {
            if (!source.pixels || !source.width || !source.height || source.width > 16384 ||
                source.height > 16384 ||
                source.pixels->size() != static_cast<std::size_t>(source.width) * source.height * 4)
                throw std::invalid_argument("Invalid RenderFrame texture snapshot");
            auto &entry = textures_[key(source.image)];
            if (!entry.texture)
            {
                entry.texture = std::make_unique<ImTextureData>();
                entry.texture->Create(ImTextureFormat_RGBA32, source.width, source.height);
                entry.texture->UniqueID = static_cast<int>(textures_.size());
                entry.texture->UseColors = true;
            }
            auto &t = *entry.texture;
            if (t.Width != static_cast<int>(source.width) || t.Height != static_cast<int>(source.height))
                throw std::invalid_argument("Texture dimensions cannot change within an image generation");
            if (entry.revision != source.revision || t.Status != ImTextureStatus_OK)
            {
                std::memcpy(t.Pixels, source.pixels->data(), source.pixels->size());
                if (t.TexID != ImTextureID_Invalid)
                {
                    t.Updates.resize(1);
                    t.Updates[0] = {0, 0, static_cast<unsigned short>(t.Width),
                                    static_cast<unsigned short>(t.Height)};
                    t.UpdateRect = t.Updates[0];
                    t.SetStatus(ImTextureStatus_WantUpdates);
                }
                else
                    t.SetStatus(ImTextureStatus_WantCreate);
                upload(&t);
                entry.revision = source.revision;
            }
        }
        data_.DisplayPos = frame.displayOriginPx;
        data_.DisplaySize = frame.displaySizePx;
        data_.FramebufferScale = frame.framebufferScale;
        data_.OwnerViewport = ImGui::GetMainViewport();
        if (frame.meshes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::invalid_argument("RenderFrame exceeds the renderer's mesh count limit");
        data_.CmdLists.reserve(static_cast<int>(frame.meshes.size()));
        std::size_t activeLists = 0;
        for (const auto &mesh : frame.meshes)
        {
            if (mesh.vertices.size() >
                    static_cast<std::size_t>(std::numeric_limits<int>::max() - data_.TotalVtxCount) ||
                mesh.indices.size() >
                    static_cast<std::size_t>(std::numeric_limits<int>::max() - data_.TotalIdxCount) ||
                mesh.batches.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
                throw std::invalid_argument("RenderFrame exceeds the renderer's buffer count limit");
            if (activeLists == lists_.size())
                lists_.push_back(std::make_unique<ImDrawList>(nullptr));
            auto &list = lists_[activeLists++];
            // These are submission-only lists: retain CPU capacity, not active drawing state.
            list->VtxBuffer.resize(0);
            list->IdxBuffer.resize(0);
            list->CmdBuffer.resize(0);
            list->VtxBuffer.reserve(static_cast<int>(mesh.vertices.size()));
            list->IdxBuffer.reserve(static_cast<int>(mesh.indices.size()));
            list->CmdBuffer.reserve(static_cast<int>(mesh.batches.size()));
            for (const auto &v : mesh.vertices)
                list->VtxBuffer.push_back({v.position, v.uv, v.color});
            for (auto index : mesh.indices)
            {
                if (index > static_cast<std::uint32_t>(std::numeric_limits<ImDrawIdx>::max()))
                    throw std::invalid_argument("Mesh index exceeds the renderer's index width");
                list->IdxBuffer.push_back(static_cast<ImDrawIdx>(index));
            }
            for (const auto &batch : mesh.batches)
            {
                auto texture = textures_.find(key(batch.image));
                if (texture == textures_.end() || !texture->second.texture->TexID)
                    throw std::invalid_argument("DrawBatch references a missing texture");
                if (static_cast<std::size_t>(batch.indexOffset) + batch.indexCount > mesh.indices.size())
                    throw std::invalid_argument("DrawBatch index range exceeds the mesh");
                for (std::size_t i = batch.indexOffset;
                     i < static_cast<std::size_t>(batch.indexOffset) + batch.indexCount; ++i)
                    if (static_cast<std::size_t>(mesh.indices[i]) + batch.vertexOffset >=
                        mesh.vertices.size())
                        throw std::invalid_argument("DrawBatch vertex range exceeds the mesh");
                ImDrawCmd cmd;
                cmd.ClipRect = {batch.clipPx.x, batch.clipPx.y, batch.clipPx.x + batch.clipPx.width,
                                batch.clipPx.y + batch.clipPx.height};
                cmd.TexRef = ImTextureRef(texture->second.texture->TexID);
                cmd.IdxOffset = batch.indexOffset;
                cmd.ElemCount = batch.indexCount;
                cmd.VtxOffset = batch.vertexOffset;
                list->CmdBuffer.push_back(cmd);
            }
            data_.TotalIdxCount += list->IdxBuffer.Size;
            data_.TotalVtxCount += list->VtxBuffer.Size;
            data_.CmdLists.push_back(list.get());
        }
        data_.CmdListsCount = data_.CmdLists.Size;
        data_.Valid = true;
        return &data_;
    }
    // Host must have completed GPU submissions before reset/shutdown.
    void Reset(Upload upload)
    {
        for (auto &[key, entry] : textures_)
        {
            auto &t = *entry.texture;
            if (t.TexID != ImTextureID_Invalid)
            {
                t.WantDestroyNextFrame = true;
                t.UnusedFrames = 100;
                t.SetStatus(ImTextureStatus_WantDestroy);
                upload(&t);
            }
        }
        textures_.clear();
        data_.Clear();
        lists_.clear();
    }

  private:
    struct Texture
    {
        std::unique_ptr<ImTextureData> texture;
        std::uint64_t revision = 0;
    };
    ImGuiContext *context_;
    ImDrawData data_;
    std::vector<std::unique_ptr<ImDrawList>> lists_;
    std::map<std::tuple<std::uint64_t, std::uint32_t, std::uint32_t>, Texture> textures_;
};
} // namespace meldra::integration::detail
