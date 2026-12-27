// This translation unit deliberately receives only the product's public usage requirements.
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <meldra/layout/AutoResizer.h>
#include <optional>
#include <stdexcept>
#include <thread>
#include <violet_ui/Layout.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Version.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Dialog.h>
#include <violet_ui/components/Popover.h>
#include <violet_ui/components/Select.h>
#include <violet_ui/containers/Scrollbar.h>
#ifdef IMGUI_VERSION
#error The product leaks its private UI engine into customer headers.
#endif
namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
template <class F> void Reject(F &&f, const char *message)
{
    bool rejected = false;
    try
    {
        f();
    }
    catch (const std::exception &)
    {
        rejected = true;
    }
    Require(rejected, message);
}
// Example of a custom consumer: validates the renderer-neutral frame without any GPU/UI API.
std::size_t Consume(const meldra::graphics::RenderFrame &frame)
{
    Require(frame.VertexCount() > 0, "A customer receives renderable geometry");
    std::size_t triangles = 0;
    for (const auto &mesh : frame.meshes)
        for (const auto &batch : mesh.batches)
        {
            Require(batch.indexCount % 3 == 0, "Batches contain triangles");
            Require(batch.indexOffset + batch.indexCount <= mesh.indices.size(), "Index range valid");
            bool found = false;
            for (const auto &texture : frame.textures)
                if (texture.image == batch.image)
                {
                    found = true;
                    Require(texture.pixels &&
                                texture.pixels->size() == std::size_t(texture.width) * texture.height * 4,
                            "Texture bytes remain owned by the frame");
                }
            Require(found, "Every batch has an immutable texture snapshot");
            for (std::size_t n = batch.indexOffset; n < batch.indexOffset + batch.indexCount; ++n)
            {
                Require(mesh.indices[n] + batch.vertexOffset < mesh.vertices.size(), "Vertex range valid");
                const auto &v = mesh.vertices[mesh.indices[n] + batch.vertexOffset];
                Require(std::isfinite(v.position.x) && std::isfinite(v.position.y), "Finite vertex");
            }
            triangles += batch.indexCount / 3;
        }
    return triangles;
}
struct Client
{
    meldra::Runtime runtime;
    violet_ui::Context ui{runtime};
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"controls", "Controls", "Public API"}}};
    meldra::graphics::RenderFrame Frame(const std::function<void()> &content,
                                        const std::function<void()> &overlay = {})
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(
            ui, "client", pages, state, info.display, [&](auto &, int) { content(); }, {},
            [&](auto &) {
                if (overlay)
                    overlay();
            });
        return frame.End();
    }
};
void PublicInteraction()
{
    Client c;
    meldra::Vec2 a, b;
    int clicks = 0;
    std::array<char, 64> text{};
    const auto draw = [&] {
        clicks += violet_ui::Button(c.ui, "button", "Run", 130);
        auto drawing = c.runtime.Draw();
        a = drawing.ItemMinPx();
        b = drawing.ItemMaxPx();
        violet_ui::Input(c.ui, "input", text, 180);
    };
    Consume(c.Frame(draw));
    c.Frame(draw);
    c.runtime.Input().Pointer({(a.x + b.x) / 2, (a.y + b.y) / 2});
    c.Frame(draw);
    c.runtime.Input().Button(0, true);
    c.Frame(draw);
    c.runtime.Input().Button(0, false);
    c.Frame(draw);
    Require(clicks == 1, "Public input queue activates a product button once");
    const auto input = [&] {
        violet_ui::Input(c.ui, "input", text, 180);
        auto d = c.runtime.Draw();
        a = d.ItemMinPx();
        b = d.ItemMaxPx();
    };
    c.Frame(input);
    c.Frame(input);
    c.runtime.Input().Pointer({(a.x + b.x) / 2, (a.y + b.y) / 2});
    c.Frame(input);
    c.runtime.Input().Button(0, true);
    c.Frame(input);
    c.runtime.Input().Button(0, false);
    c.Frame(input);
    c.runtime.Input().Text("hello");
    c.Frame(input);
    Require(std::string_view(text.data()) == "hello", "Public UTF-8 input reaches text editing");
    violet_ui::DialogState dialog;
    dialog.open = true;
    const auto overlay = [&] {
        violet_ui::Dialog(c.ui, "dialog", "Dialog", dialog,
                          {.content = [&](auto &) { violet_ui::Text(c.ui, "Content"); }});
    };
    c.Frame(draw, overlay);
    c.runtime.Input().Focus(false);
    c.Frame(draw, overlay);
    Require(dialog.open, "Losing application focus preserves modal state");
    c.runtime.Input().Focus(true);
    c.Frame(draw, overlay);
    Require(dialog.open, "Regaining focus preserves modal state");
}
void PublicScrolling()
{
    for (float dpi : {96.f, 144.f, 192.f})
    {
        Client c;
        c.info.display.dpi = dpi;
        violet_ui::ScrollbarResult result;
        meldra::Vec2 contentPoint, fieldMax, sliderMax;
        std::array<char, 32> text{};
        int value = 250, calls = 0;
        const auto draw = [&] {
            result = violet_ui::Scrollbar(c.ui, "scrolling", {300, 160}, [&] {
                ++calls;
                meldra::layout::AutoResizer(c.ui.Scale(), [&](meldra::geometry::Size size) {
                    Require(std::abs(size.width - 292) < .01f,
                            "Customer layout receives safe width without extra padding");
                    const auto cursor = c.runtime.Draw().CursorPx();
                    contentPoint = {cursor.x + 20, cursor.y + 20};
                    violet_ui::Slider(c.ui, "interval", value, 0, 500, size.width);
                    sliderMax = c.runtime.Draw().ItemMaxPx();
                    violet_ui::Input(c.ui, "rightmost-field", text, size.width);
                    fieldMax = c.runtime.Draw().ItemMaxPx();
                    for (int i = 0; i < 40; ++i)
                        violet_ui::Text(c.ui, "Scrollable content");
                });
            });
        };
        c.Frame(draw);
        Require(calls == 1 && result.vertical.visible && sliderMax.x <= result.vertical.track.x &&
                    fieldMax.x <= result.vertical.track.x,
                "First public frame keeps slider badge and input outside the scrollbar");
        c.Frame(draw);
        c.runtime.Input().Pointer(contentPoint);
        c.Frame(draw);
        c.runtime.Input().Wheel({0, -1});
        c.Frame(draw);
        Require(result.metrics.offset.y > 0, "Public input queue scrolls content without a wheel callback");
        const float before = result.metrics.offset.y;
        c.runtime.Input().Pointer({result.vertical.thumb.x + result.vertical.thumb.width / 2,
                                   result.vertical.thumb.y + result.vertical.thumb.height / 2});
        c.Frame(draw);
        c.runtime.Input().Wheel({0, -1});
        c.Frame(draw);
        Require(result.metrics.offset.y > before,
                "Public input queue also scrolls while the pointer is over the rail");
    }
}
void PublicFocusFeedback()
{
    Client c, other;
    constexpr auto focus = meldra::Rgba8(237, 21, 113, 255);
    auto theme = c.ui.GetTheme();
    theme.colors.focus = focus;
    c.ui.SetTheme(theme);
    other.ui.SetTheme(theme);
    std::array<char, 32> text{}, otherText{};
    meldra::Vec2 point, otherPoint;
    const auto draw = [&] {
        violet_ui::Input(c.ui, "field", text, 180);
        const auto d = c.runtime.Draw();
        const auto min = d.ItemMinPx(), max = d.ItemMaxPx();
        point = {(min.x + max.x) / 2, (min.y + max.y) / 2};
    };
    const auto drawOther = [&] {
        violet_ui::Input(other.ui, "field", otherText, 180);
        const auto d = other.runtime.Draw();
        const auto min = d.ItemMinPx(), max = d.ItemMaxPx();
        otherPoint = {(min.x + max.x) / 2, (min.y + max.y) / 2};
    };
    const auto hasFocus = [&](const meldra::graphics::RenderFrame &frame) {
        for (const auto &mesh : frame.meshes)
            for (const auto &vertex : mesh.vertices)
                if (vertex.color == focus)
                    return true;
        return false;
    };
    c.Frame(draw);
    c.Frame(draw);
    c.runtime.Input().Pointer(point);
    c.Frame(draw);
    c.runtime.Input().Button(0, true);
    c.Frame(draw);
    c.runtime.Input().Button(0, false);
    Require(hasFocus(c.Frame(draw)), "Public pointer input visibly focuses an editing field");
    c.runtime.Input().Text("value");
    c.Frame(draw);
    c.runtime.Input().Focus(false);
    for (int i = 0; i < 4; ++i)
        Require(!hasFocus(c.Frame(draw)), "Application focus stays hidden without repeated focus events");
    Require(std::string_view(text.data()) == "value", "Application focus loss preserves field data");
    other.Frame(drawOther);
    other.Frame(drawOther);
    other.runtime.Input().Pointer(otherPoint);
    other.Frame(drawOther);
    other.runtime.Input().Button(0, true);
    other.Frame(drawOther);
    other.runtime.Input().Button(0, false);
    Require(hasFocus(other.Frame(drawOther)), "Application focus is isolated between runtime instances");
    Require(!hasFocus(c.Frame(draw)), "Drawing another runtime does not restore an unfocused runtime");
    c.runtime.Input().Focus(true);
    c.Frame(draw);
    c.runtime.Input().Pointer(point);
    c.Frame(draw);
    c.runtime.Input().Button(0, true);
    c.Frame(draw);
    c.runtime.Input().Button(0, false);
    Require(hasFocus(c.Frame(draw)), "Restoring application focus permits field editing feedback again");
}
void BoxLayoutIntegration()
{
    namespace l = meldra::layout;
    Client c;
    meldra::Vec2 min, max;
    int clicks = 0;
    const auto draw = [&] {
        const auto buttonSize = violet_ui::MeasureButton(c.ui, "Box button").preferred;
        l::Node button;
        button.spec.width = l::Dimension::Fixed(100);
        button.spec.height = l::Dimension::Fixed(buttonSize.height);
        button.spec.box.margin = {4, 5, 6, 7};
        auto inner = l::Box(button, {.box = {{7, 8, 9, 10}, l::Insets::Uniform(2), {5, 6, 7, 8}}});
        auto root = l::Box(std::move(inner), {.box = {{3, 4, 5, 6}, l::Insets::Uniform(1), {11, 13, 7, 9}}});
        l::Arrange(root, {37, 41, 200, 120});
        Require(!root.overflow, "Nested public layout fits");
        auto drawing = c.runtime.Draw();
        const auto origin = drawing.CursorPx();
        int submissions = 0;
        violet_ui::DrawLayout(c.ui, root, [&](size_t, const l::Rect &, meldra::Vec2) {
            violet_ui::DrawLayout(
                c.ui, root.children[0],
                [&](size_t, const l::Rect &rect, meldra::Vec2 size) {
                    ++submissions;
                    clicks += violet_ui::Button(c.ui, "box-button", "Box button", rect.width);
                    min = drawing.ItemMinPx();
                    max = drawing.ItemMaxPx();
                    Require(std::abs(min.x - origin.x - c.ui.Scale().Px(33)) < 1 &&
                                std::abs(min.y - origin.y - c.ui.Scale().Px(39)) < 1,
                            "Nested nonzero roots apply each margin, border and padding once");
                    Require(std::abs(max.x - min.x - size.x) < 1,
                            "Control hit box matches border allocation");
                },
                l::LayoutAnchor::Border);
        });
        Require(submissions == 1, "Layout composition submits each control once");
        const auto usedMin = drawing.ItemMinPx(), usedMax = drawing.ItemMaxPx();
        Require(std::abs(usedMax.x - usedMin.x - c.ui.Scale().Px(200)) < 1 &&
                    std::abs(usedMax.y - usedMin.y - c.ui.Scale().Px(120)) < 1,
                "Root reserves its margin extent once");
    };
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
    {
        c.info.display.dpi = dpi;
        Consume(c.Frame(draw));
        c.Frame(draw);
    }
    for (float dpi : {96.f, 120.f, 144.f, 192.f})
    {
        c.info.display.dpi = dpi;
        c.Frame([&] {
            auto row = l::Row({l::Node{}, l::Node{}}, {.gap = 12});
            for (auto &child : row.children)
                child.spec.width = l::Dimension::Fill();
            l::Arrange(row, {0, 0, 292, 96});
            auto d = c.runtime.Draw();
            const float parentWidth = d.AvailablePx().x;
            violet_ui::DrawLayout(c.ui, row, [&](size_t i, const l::Rect &rect, meldra::Vec2 size) {
                const auto start = d.CursorPx();
                meldra::layout::AutoResizer(c.ui.Scale(), [&](meldra::geometry::Size available) {
                    Require(std::abs(available.width - rect.width) < .01f &&
                                std::abs(available.height - rect.height) < .01f,
                            "AutoResizer observes the child allocation, not the remaining parent");
                });
                std::optional<int> selected;
                violet_ui::Select(c.ui, i ? "right" : "left", {}, selected);
                Require(std::abs(d.ItemMaxPx().x - start.x - size.x) < 1.1f &&
                            std::abs(d.CursorPx().x - start.x) < 1.1f,
                        "A filling field and its following line stay in the same column");
            });
            Require(std::abs(d.AvailablePx().x - parentWidth) < 1.1f, "Sibling layout restores parent width");
        });
    }
    c.info.display.dpi = 96.f;
    c.Frame(draw);
    const auto click = [&](meldra::Vec2 point) {
        c.runtime.Input().Pointer(point);
        c.Frame(draw);
        c.runtime.Input().Button(0, true);
        c.Frame(draw);
        c.runtime.Input().Button(0, false);
        c.Frame(draw);
    };
    click({min.x - 2, (min.y + max.y) / 2});
    Require(clicks == 0, "Margin occupation does not activate the control");
    click({(min.x + max.x) / 2, (min.y + max.y) / 2});
    Require(clicks == 1, "Nested box control remains clickable after margin and DPI changes");
    c.Frame([&] {
        auto root = l::Row({l::Node{}});
        root.visible = false;
        l::Arrange(root, {0, 0, 200, 120});
        const auto before = c.runtime.Draw().CursorPx();
        const auto parent = c.runtime.Draw().AvailablePx();
        violet_ui::DrawLayout(c.ui, root, [](auto, const auto &, auto) {
            throw std::runtime_error("Hidden root must not draw children");
        });
        const auto after = c.runtime.Draw().CursorPx();
        Require(before.x == after.x && before.y == after.y, "Hidden root occupies no flow space");
        root.visible = true;
        l::Arrange(root, {17, 23, 200, 120});
        Reject(
            [&] {
                violet_ui::DrawLayout(c.ui, root, [](auto, const auto &, auto) {
                    throw std::runtime_error("Expected content failure");
                });
            },
            "Content exceptions propagate");
        const auto restored = c.runtime.Draw().CursorPx();
        Require(before.x == restored.x && before.y == restored.y, "Failed layout restores the caller cursor");
        const auto available = c.runtime.Draw().AvailablePx();
        Require(parent.x == available.x && parent.y == available.y, "Failed layout restores parent bounds");
        violet_ui::Button(c.ui, "after-box-failure", "Recovered");
    });
}
void ResourcesAndLifecycle()
{
    meldra::graphics::RenderFrame retained;
    std::optional<meldra::graphics::Canvas> oldCanvas;
    {
        Client c;
        meldra::Runtime other;
        violet_ui::Context second(other);
        // Theme and queued messages do not depend on whichever engine was last active.
        c.ui.SetTheme(c.ui.GetTheme());
        const auto id = c.ui.Messages().Info("queued outside frame");
        Require(c.ui.Messages().Contains(id), "Messages can be queued outside UI frames");
        const std::array<std::byte, 4> white{std::byte{255}, std::byte{255}, std::byte{255}, std::byte{255}};
        const auto image = c.runtime.AddImage(1, 1, white);
        Require(c.runtime.Valid(image) && !other.Valid(image), "Images are instance scoped");
        Require(!c.runtime.Valid(meldra::FontHandle{99, 0, 0}), "Malformed empty font handle rejected");
        meldra::ItemRef reference;
        retained = c.Frame([&] {
            violet_ui::Avatar(c.ui, "avatar", "A", {.texture = image});
            reference = c.runtime.LastItem();
            Require(c.runtime.Valid(reference), "A non-interactive item has a frame reference");
            auto forged = reference;
            forged.id += 1000;
            Require(!c.runtime.Valid(forged) && !other.Valid(reference),
                    "Unknown and foreign references rejected");
            oldCanvas = c.runtime.Painter();
            Reject([&] { other.BeginFrame(c.info); }, "Overlapping Runtime frames rejected");
        });
        Consume(retained);
        Require(!c.runtime.Valid(reference), "Item reference expires at frame end");
        Reject([&] { oldCanvas->AddLine({0, 0}, {2, 2}, meldra::Rgba8(255, 255, 255)); },
               "Canvas expires at frame end");
        const auto pixels = retained.textures.back().pixels;
        c.runtime.UpdateImage(image, std::array<std::byte, 4>{});
        Require(pixels != nullptr, "Frame storage retained");
        c.runtime.RemoveImage(image);
        Require(!c.runtime.Valid(image), "Removed image invalidated");
        Reject([&] { c.runtime.RemoveImage(image); }, "Repeated removal rejected");
        auto frame = c.runtime.BeginFrame(c.info);
        Reject([&] { c.runtime.BeginFrame(c.info); }, "Nested frames rejected");
        frame.End();
        Reject([&] { frame.End(); }, "Double End rejected");
        try
        {
            auto abandoned = c.runtime.BeginFrame(c.info);
            throw std::runtime_error("user callback");
        }
        catch (const std::runtime_error &)
        {
        }
        Require(!c.runtime.IsDrawing(), "Stack unwinding cancels a frame");
        try
        {
            c.Frame([&] {
                c.runtime.Draw().PushId("interrupted");
                c.runtime.Draw().BeginDisabled();
                throw std::runtime_error("nested callback");
            });
        }
        catch (const std::runtime_error &)
        {
        }
        Require(!c.runtime.IsDrawing(), "Interrupted nested drawing cancels safely");
        Reject([&] { c.Frame([&] { c.runtime.Draw().BeginDisabled(); }); },
               "Unbalanced scope reported at End");
        Consume(c.Frame([&] { violet_ui::Button(c.ui, "after", "After recovery"); }));
        bool rejected = false;
        std::thread worker([&] {
            try
            {
                c.runtime.Identity();
            }
            catch (const std::logic_error &)
            {
                rejected = true;
            }
        });
        worker.join();
        Require(rejected, "Runtime rejects another thread");
    }
    Consume(retained);
    Reject([&] { oldCanvas->AddLine({0, 0}, {2, 2}, meldra::Rgba8(255, 255, 255)); },
           "Canvas rejects destroyed Runtime");
    std::optional<meldra::FrameScope> abandoned;
    {
        auto runtime = std::make_unique<meldra::Runtime>();
        abandoned.emplace(runtime->BeginFrame({{96, {100, 100}, {100, 100}}}));
    }
    Reject([&] { abandoned->End(); }, "Frame owner destruction is detected safely");
}
} // namespace
int main()
{
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    try
    {
        const auto build = violet_ui::GetBuildInfo();
        const meldra::display::ScaleContext measureScale(120);
        const auto allocation = meldra::containers::MeasureChildSize({100.3f, 50.1f}, measureScale);
        const auto content = meldra::containers::MeasureScrollbarContent(allocation, measureScale);
        Require(std::abs(allocation.width - 100.f) < .01f && std::abs(content.width - 92.f) < .01f,
                "Pure container measurement works before any Runtime or frame exists");
        Require(!build.version.empty() && build.revision > 0 &&
                    build.label == "v" + std::string(build.version) + "+" + std::to_string(build.revision),
                "Public version information matches the compiled library");
        PublicInteraction();
        PublicScrolling();
        PublicFocusFeedback();
        ResourcesAndLifecycle();
        BoxLayoutIntegration();
        std::cout << "Public client and resource lifecycle passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
