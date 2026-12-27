#include <cstring>
#include <imgui_internal.h>
#include <iostream>
#include <meldra/engine/NativeAccess.h>
#include <stdexcept>

namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
void Snapshots(ImTextureFormat format)
{
    meldra::graphics::RenderFrame retained;
    std::vector<std::byte> original;
    {
        meldra::Runtime runtime;
        auto *context = meldra::engine::NativeContext(runtime);
        context->IO.Fonts->Clear();
        context->IO.Fonts->TexDesiredFormat = format;
        context->IO.Fonts->AddFontDefault();
        const meldra::FrameInfo info{{96, {640, 480}, {640, 480}}};
        const auto draw = [&] {
            auto frame = runtime.BeginFrame(info);
            runtime.BackgroundCanvas().AddText({10, 10}, 0xffffffff, "Atlas snapshot");
            return frame.End();
        };
        retained = draw();
        Require(retained.textures.size() == 1 && retained.textures[0].pixels,
                "Text retains its atlas snapshot");
        original = *retained.textures[0].pixels;
        auto *texture = context->IO.Fonts->TexData;
        Require(texture->Format == format, "Test uses the requested native format");
        if (format == ImTextureFormat_Alpha8)
            texture->Pixels[0] ^= 0x7f;
        else
            for (int i = 0; i < 4; ++i)
                texture->Pixels[i] ^= 0x7f;
        texture->SetStatus(ImTextureStatus_WantUpdates);
        const auto updated = draw();
        Require(updated.textures.size() == 1 && updated.textures[0].image == retained.textures[0].image &&
                    updated.textures[0].revision > retained.textures[0].revision &&
                    updated.textures[0].pixels != retained.textures[0].pixels,
                "Atlas updates replace the immutable pixel version without replacing its handle");
        Require(*retained.textures[0].pixels == original,
                "Updating the atlas never changes a retained frame");
        const auto &pixels = *updated.textures[0].pixels;
        if (format == ImTextureFormat_Alpha8)
            Require(pixels[0] == std::byte{255} && pixels[1] == std::byte{255} &&
                        pixels[2] == std::byte{255} && pixels[3] == std::byte{texture->Pixels[0]},
                    "Alpha atlases convert directly to owned RGBA snapshots");
        else
            Require(std::memcmp(pixels.data(), texture->Pixels, pixels.size()) == 0,
                    "RGBA atlases copy their native pixels exactly once into the snapshot");
        const auto stable = draw();
        Require(stable.textures[0].pixels == updated.textures[0].pixels &&
                    stable.textures[0].revision == updated.textures[0].revision,
                "An unchanged atlas shares its immutable pixel snapshot");
    }
    Require(*retained.textures[0].pixels == original, "Atlas snapshots outlive their Runtime");
}
} // namespace
int main()
{
    try
    {
        Snapshots(ImTextureFormat_RGBA32);
        Snapshots(ImTextureFormat_Alpha8);
        std::cout << "Atlas snapshot tests passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
