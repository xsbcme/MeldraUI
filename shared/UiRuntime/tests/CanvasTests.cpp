#include <array>
#include <iostream>
#include <meldra/containers/Container.h>
#include <meldra/runtime/Runtime.h>
#include <optional>
#include <stdexcept>

namespace
{
using namespace meldra;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool HasColor(const graphics::Mesh &mesh, Color color)
{
    for (const auto &vertex : mesh.vertices)
        if (vertex.color == color)
            return true;
    return false;
}
void PainterAndItemLifetimeTests()
{
    Runtime runtime;
    const FrameInfo info{{96, {640, 480}, {640, 480}}};
    std::optional<graphics::Canvas> retained;
    ItemRef old;
    {
        auto frame = runtime.BeginFrame(info);
        runtime.Draw().ReservePx({10, 10});
        auto painter = runtime.Painter();
        retained = runtime.Painter();
        painter.PushClipRect({0, 0}, {100, 100});
        retained->AddLine({1, 1}, {20, 20}, Rgba8(255, 0, 0));
        painter.PopClipRect();
        old = runtime.LastItem();
        Require(runtime.Valid(old), "Issued ItemRef is valid in its frame");
        auto forged = old;
        forged.id = 0;
        Require(!runtime.Valid(forged), "Zero ItemRef is never issued");
        forged.id = old.id + 1;
        Require(!runtime.Valid(forged), "An unissued reference is rejected");
        for (int i = 0; i < 10000; ++i)
            Require(runtime.Valid(runtime.LastItem()), "All issued references remain valid");
        Require(runtime.Valid(old), "Later references do not replace earlier ones");
        frame.End();
    }
    Require(!runtime.Valid(old), "References expire at End");
    {
        auto frame = runtime.BeginFrame(info);
        runtime.Draw().ReservePx({10, 10});
        auto current = runtime.LastItem();
        auto forged = old;
        forged.frame = current.frame;
        Require(!runtime.Valid(forged), "Old reference IDs cannot be relabeled into a new frame");
        bool rejected = false;
        try
        {
            retained->AddLine({0, 0}, {10, 10}, Rgba8(255, 0, 0));
        }
        catch (const std::logic_error &)
        {
            rejected = true;
        }
        Require(rejected, "Reusing a painter must not revive the preceding frame's Canvas");
    }
    Require(!runtime.Valid(old), "Cancel also invalidates references");
}
void ReferencedTextureTests()
{
    graphics::RenderFrame retained;
    ImageHandle first, last;
    std::weak_ptr<const std::vector<std::byte>> originalPixels;
    {
        Runtime runtime;
        containers::ContainerRuntime containers(runtime);
        containers::Placement placement;
        const FrameInfo info{{96, {640, 480}, {640, 480}}};
        std::array<std::byte, 4> pixels{};
        first = runtime.AddImage(1, 1, pixels);
        for (int i = 0; i < 2048; ++i)
        {
            const auto unused = runtime.AddImage(1, 1, pixels);
            if (i % 2)
                runtime.RemoveImage(unused);
        }
        last = runtime.AddImage(1, 1, pixels);
        const auto draw = [&] {
            auto scope = runtime.BeginFrame(info);
            auto canvas = runtime.BackgroundCanvas();
            for (int i = 0; i < 100; ++i)
                canvas.AddImage(i % 2 ? first : last, {0, 0}, {10, 10});
            {
                containers::WindowContainer window(containers, "images", placement, {{300, 200}},
                                                   containers::Surface::FromDisplay(info.display, {0, 0}));
                runtime.Painter().AddImage(last, {20, 20}, {30, 30});
            }
            return scope.End();
        };
        retained = draw();
        Require(retained.textures.size() == 2 && retained.textures[0].image == first &&
                    retained.textures[1].image == last,
                "Only referenced images must be retained, once each, in slot order across lists");
        originalPixels = retained.textures[0].pixels;
        pixels[0] = std::byte{127};
        runtime.UpdateImage(first, pixels);
        const auto updated = draw();
        Require(updated.textures[0].revision > retained.textures[0].revision &&
                    updated.textures[0].pixels != retained.textures[0].pixels &&
                    updated.textures[0].pixels->front() == std::byte{127} &&
                    retained.textures[0].pixels->front() == std::byte{0},
                "Frame snapshots must preserve independent immutable image revisions");
        runtime.RemoveImage(first);
        runtime.RemoveImage(last);
        auto empty = runtime.BeginFrame(info);
        const auto withoutImages = empty.End();
        Require(withoutImages.textures.empty(), "Empty frames must not inherit previous references");
    }
    Require(!originalPixels.expired() && retained.textures[1].image == last &&
                retained.textures[0].pixels->front() == std::byte{0},
            "Snapshots must retain resources after removal and Runtime destruction");
    retained = {};
    Require(originalPixels.expired(), "Last snapshot owner must release its immutable pixels");
}
void BackgroundCanvasTests()
{
    Runtime runtime;
    containers::ContainerRuntime containers(runtime);
    containers::Placement placement;
    FrameInfo info{{96, {640, 480}, {640, 480}}};
    Require(runtime.FrameRate() == 0, "Frame rate must be unavailable before samples");
    {
        Runtime rateRuntime;
        FrameInfo rateInfo = info;
        rateInfo.deltaSeconds = 0.125;
        for (int i = 0; i < 4; ++i)
        {
            auto sample = rateRuntime.BeginFrame(rateInfo);
            if (i < 3)
                Require(rateRuntime.FrameRate() == 0, "Frame rate sample published too early");
            sample.End();
        }
        Require(rateRuntime.FrameRate() == 8, "Frame rate must use elapsed time and frame count");
        Require(runtime.FrameRate() == 0, "Frame rate must be isolated per runtime");
    }
    const Color background = Rgba8(255, 0, 0);
    const Color windowColor = Rgba8(0, 255, 0);
    bool rejected = false;
    try
    {
        runtime.BackgroundCanvas();
    }
    catch (const std::logic_error &)
    {
        rejected = true;
    }
    Require(rejected, "Background canvas must require an active frame");

    const std::array<std::byte, 4> pixels{std::byte{255}, std::byte{0}, std::byte{0}, std::byte{255}};
    const auto image = runtime.AddImage(1, 1, pixels);
    info.framebufferScale = {2, 2};
    auto frame = runtime.BeginFrame(info);
    {
        containers::WindowContainer window(containers, "window", placement, {{300, 200}},
                                           containers::Surface::FromDisplay(info.display, {0, 0}));
        Require(bool(window), "Window unavailable");
        runtime.Painter().AddRectFilled({200, 150}, {300, 250}, windowColor);
    }
    auto canvas = runtime.BackgroundCanvas();
    canvas.AddRectFilled({0, 0}, {640, 480}, background);
    const std::array<Vec2, 3> points{{{10, 10}, {20, 20}, {30, 10}}};
    canvas.AddPolyline(points, Rgba8(0, 0, 255), true, 2);
    const auto measured = canvas.MeasureText("canvas");
    const auto explicitDefault = canvas.MeasureText({}, 0, "canvas");
    Require(measured.x > 0 && measured.y > 0 && measured == explicitDefault,
            "Default text measurement must match explicit default font and size");
    const auto larger = canvas.MeasureText({}, 30, "canvas");
    Require(larger.x > measured.x && larger.y > measured.y, "Text size must affect measurement");
    const auto wrapped = canvas.MeasureText({}, 20, "one two three four", nullptr, 55);
    const auto unwrapped = canvas.MeasureText({}, 20, "one two three four");
    Require(wrapped.y > unwrapped.y && wrapped.x < unwrapped.x, "Text wrapping must affect measurement");
    const char *range = "canvas suffix";
    Require(canvas.MeasureText(range, range + 6) == measured, "Text range must use the supplied end");
    Require(canvas.MeasureText("") == Vec2{}, "Empty text must have no drawn extent");
    bool invalidFont = false;
    try
    {
        canvas.MeasureText({runtime.Identity() + 1, 1, 1}, 20, "text");
    }
    catch (const std::invalid_argument &)
    {
        invalidFont = true;
    }
    Require(invalidFont, "Text measurement must reject a foreign font");
    canvas.AddText({20, 30}, Rgba8(255, 255, 255), "canvas");
    canvas.AddPolyline({}, background);
    canvas.PushClipRect({10, 10}, {40, 40});
    canvas.AddImage(image, {0, 0}, {50, 50});
    canvas.PopClipRect();
    auto output = frame.End();
    std::size_t backgroundIndex = output.meshes.size(), windowIndex = output.meshes.size();
    for (std::size_t i = 0; i < output.meshes.size(); ++i)
    {
        if (HasColor(output.meshes[i], background))
            backgroundIndex = i;
        if (HasColor(output.meshes[i], windowColor))
            windowIndex = i;
    }
    Require(backgroundIndex < windowIndex && windowIndex < output.meshes.size(),
            "Background must precede the window even when submitted later");
    Require(output.framebufferScale.x == 2 && output.framebufferScale.y == 2, "Framebuffer scale lost");
    bool imageRetained = false;
    bool clipFound = false;
    for (const auto &texture : output.textures)
        if (texture.image == image && texture.pixels && texture.pixels->size() == pixels.size())
            imageRetained = true;
    for (const auto &mesh : output.meshes)
        for (const auto &batch : mesh.batches)
            if (batch.image == image && batch.clipPx.x == 10 && batch.clipPx.width == 30)
                clipFound = true;
    Require(output.textures.size() >= 2 && imageRetained, "Canvas textures must be retained");
    Require(clipFound, "Canvas clipping must reach the renderer");
    rejected = false;
    try
    {
        canvas.AddLine({0, 0}, {1, 1}, background);
    }
    catch (const std::logic_error &)
    {
        rejected = true;
    }
    Require(rejected, "Canvas must expire when frame ends");
    rejected = false;
    try
    {
        canvas.MeasureText("canvas");
    }
    catch (const std::logic_error &)
    {
        rejected = true;
    }
    Require(rejected, "Text measurement must expire when frame ends");

    std::optional<graphics::Canvas> canceledCanvas;
    {
        auto canceledFrame = runtime.BeginFrame(info);
        canceledCanvas = runtime.BackgroundCanvas();
    }
    rejected = false;
    try
    {
        canceledCanvas->AddLine({0, 0}, {1, 1}, background);
    }
    catch (const std::logic_error &)
    {
        rejected = true;
    }
    Require(rejected, "Canvas must expire when its frame is canceled");

    auto run = [&](bool draw) {
        Runtime isolated;
        auto first = isolated.BeginFrame(info);
        first.End();
        auto second = isolated.BeginFrame(info);
        if (draw)
        {
            auto standalone = isolated.BackgroundCanvas();
            standalone.AddCircle({100, 100}, 20, background);
        }
        return second.End();
    };
    const auto baseline = run(false);
    const auto onlyCanvas = run(true);
    Require(onlyCanvas.VertexCount() > 0, "Canvas must draw without a window");
    Require(onlyCanvas.hostEffects.wantsPointer == baseline.hostEffects.wantsPointer &&
                onlyCanvas.hostEffects.wantsKeyboard == baseline.hostEffects.wantsKeyboard &&
                onlyCanvas.hostEffects.wantsText == baseline.hostEffects.wantsText,
            "Canvas must not capture input");
}
} // namespace
int main()
{
    try
    {
        ReferencedTextureTests();
        PainterAndItemLifetimeTests();
        BackgroundCanvasTests();
        std::cout << "PASS background canvas ordering, lifetime and input\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
