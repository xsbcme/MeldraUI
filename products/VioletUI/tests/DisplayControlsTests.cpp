#include <algorithm>
#include <array>
#include <cmath>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
namespace
{
using namespace violet_ui;
meldra::ImageHandle TestImage(Context &ui)
{
    const std::array<std::byte, 4> rgba{std::byte{255}, std::byte{255}, std::byte{255}, std::byte{255}};
    return ui.Runtime().AddImage(1, 1, rgba);
}
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.05f;
}
void AtStart()
{
    ImGui::SetCursorScreenPos({50, 70});
}
void CheckText(Context &ui)
{
    const auto before = ImGui::GetCursorScreenPos();
    const auto id = ImGui::GetItemID();
    const auto nextId = ImGui::GetID("after-measure");
    auto *draw = ImGui::GetWindowDrawList();
    const int vertices = draw->VtxBuffer.Size, indices = draw->IdxBuffer.Size;
    const char *sample = "中文测试文字 wrapping words\nSecond line";
    for (auto layout : {TextLayout::Natural, TextLayout::Wrap, TextLayout::SingleLine, TextLayout::Ellipsis})
        MeasureText(ui, sample, {.layout = layout, .width = 80});
    MeasureAvatar(ui);
    Require(Near(before.x, ImGui::GetCursorScreenPos().x) && Near(before.y, ImGui::GetCursorScreenPos().y) &&
                id == ImGui::GetItemID() && nextId == ImGui::GetID("after-measure") &&
                vertices == draw->VtxBuffer.Size && indices == draw->IdxBuffer.Size,
            "Pure measurement changes item/cursor/draw/ID state");
    for (auto layout : {TextLayout::Natural, TextLayout::Wrap, TextLayout::SingleLine, TextLayout::Ellipsis})
        for (float width : {0.5f, 23.f, 90.f, 160.f})
            for (const char *text : {sample, "", "##literal", "A\nB\nC"})
            {
                AtStart();
                TextOptions options{.layout = layout, .width = width};
                const auto measured = MeasureText(ui, text, options).preferred;
                Text(ui, text, options);
                const auto actual = ImGui::GetItemRectSize();
                Require(Near(ui.Scale().Px(measured.width), actual.x) &&
                            Near(ui.Scale().Px(measured.height), actual.y),
                        "Text measurement/drawing differs");
            }
    AtStart();
    const float available = ui.Scale().Lu(ImGui::GetContentRegionAvail().x);
    for (auto layout : {TextLayout::Natural, TextLayout::Wrap, TextLayout::SingleLine, TextLayout::Ellipsis})
    {
        AtStart();
        const TextOptions zero{.layout = layout, .width = 0, .widthMode = TextWidthMode::Fixed};
        const int begin = draw->VtxBuffer.Size;
        const auto measured = MeasureText(ui, "A\nB\nC", zero).preferred;
        Text(ui, "A\nB\nC", zero);
        Require(Near(measured.width, 0) && Near(ImGui::GetItemRectSize().x, 0) &&
                    Near(ImGui::GetItemRectSize().y, ui.Scale().Px(measured.height)) &&
                    draw->VtxBuffer.Size == begin,
                "A fixed zero allocation must reserve one line, draw no glyphs and never become auto");
    }
    AtStart();
    const auto automatic = MeasureText(ui, sample, {.layout = TextLayout::Wrap, .width = available});
    Text(ui, sample, {.layout = TextLayout::Wrap});
    Require(Near(ImGui::GetItemRectSize().y, ui.Scale().Px(automatic.preferred.height)),
            "Automatic available width differs from explicit measurement");
    const auto narrow = MeasureText(ui, sample, {.layout = TextLayout::Wrap, .width = 45}).preferred;
    const auto wide = MeasureText(ui, sample, {.layout = TextLayout::Wrap, .width = 300}).preferred;
    const auto native = ImGui::CalcTextSize(sample, nullptr, false, ui.Scale().Px(45));
    Require(narrow.height > wide.height && Near(ui.Scale().Px(narrow.height), native.y),
            "Wrap did not follow the scoped font and assigned width");
    const auto multiline = MeasureText(ui, "A\nB\nC").preferred;
    const auto single = MeasureText(ui, "A\nB\nC", {.layout = TextLayout::SingleLine}).preferred;
    Require(Near(multiline.height, single.height * 3), "SingleLine retained explicit extra lines");
    // Pure auto measurement must not depend on the current cursor or remaining space.
    const auto natural = MeasureText(ui, sample, {.layout = TextLayout::Wrap}).preferred;
    ImGui::SetCursorScreenPos({1100, 70});
    const auto moved = MeasureText(ui, sample, {.layout = TextLayout::Wrap}).preferred;
    Require(Near(natural.width, moved.width) && Near(natural.height, moved.height),
            "Natural measurement read the current available width");
    // Compare actual glyph geometry to a known complete UTF-8 prefix followed by ellipsis.
    const char *expected = "中文...";
    const float fittingWidth = ui.Scale().Lu(ImGui::CalcTextSize(expected).x);
    AtStart();
    const int first = draw->VtxBuffer.Size;
    Text(ui, "中文测试文字非常长", {.layout = TextLayout::Ellipsis, .width = fittingWidth});
    const auto origin = ImGui::GetItemRectMin();
    const int actualEnd = draw->VtxBuffer.Size;
    draw->AddText(origin, ImGui::GetColorU32(ImGuiCol_Text), expected);
    Require(draw->VtxBuffer.Size - actualEnd == actualEnd - first, "Ellipsis glyph count differs");
    for (int i = 0; i < actualEnd - first; ++i)
    {
        const auto &a = draw->VtxBuffer[first + i], &b = draw->VtxBuffer[actualEnd + i];
        Require(Near(a.pos.x, b.pos.x) && Near(a.pos.y, b.pos.y) && Near(a.uv.x, b.uv.x) &&
                    Near(a.uv.y, b.uv.y),
                "UTF-8 ellipsis did not retain complete prefix");
    }
    AtStart();
    ImGui::PushTextWrapPos(0);
    Text("Legacy muted text", true);
    ImGui::PopTextWrapPos();
    Require(ImGui::GetItemRectSize().y > 0, "Legacy overload lost text");
}
void CheckTextAlignment(Context &ui)
{
    auto *draw = ImGui::GetWindowDrawList();
    for (const auto align : {TextAlign::Center, TextAlign::Right})
        for (bool wrapped : {false, true})
        {
            AtStart();
            const float width = wrapped ? ui.Scale().Lu(ImGui::CalcTextSize("WWWW").x + 1) : 180.f;
            const TextOptions options{
                .layout = wrapped ? TextLayout::Wrap : TextLayout::Natural, .width = width, .align = align};
            const auto measured = MeasureText(ui, wrapped ? "WWWW i" : "WWWW\ni", options).preferred;
            const auto origin = ImGui::GetCursorScreenPos();
            const int first = draw->VtxBuffer.Size;
            Text(ui, wrapped ? "WWWW i" : "WWWW\ni", options);
            const int last = draw->VtxBuffer.Size;
            Require(Near(ImGui::GetItemRectSize().y, ui.Scale().Px(measured.height)),
                    "Aligned text must retain its measured wrapping height");
            float y = origin.y;
            for (const char *line : {"WWWW", "i"})
            {
                const float offset = (ui.Scale().Px(width) - ImGui::CalcTextSize(line).x) *
                                     (align == TextAlign::Center ? .5f : 1.f);
                draw->AddText({origin.x + offset, y}, ImGui::GetColorU32(ImGuiCol_Text), line);
                y += ImGui::GetTextLineHeight();
            }
            Require(draw->VtxBuffer.Size - last == last - first,
                    "Aligned wrapping must retain the expected lines and glyphs");
            for (int i = 0; i < last - first; ++i)
            {
                const auto &a = draw->VtxBuffer[first + i], &b = draw->VtxBuffer[last + i];
                Require(Near(a.pos.x, b.pos.x) && Near(a.pos.y, b.pos.y) && Near(a.uv.x, b.uv.x) &&
                            Near(a.uv.y, b.uv.y),
                        "Each text line must align independently inside its allocation");
            }
        }
    for (float width : {0.f, .5f, 23.f, 90.f, 160.f})
        for (const char *sample : {"中文测试文字 wrapping words\nSecond line", "", "A\n\nB\n", "  A  B  "})
        {
            AtStart();
            const TextOptions options{.layout = TextLayout::Wrap,
                                      .width = width,
                                      .widthMode = TextWidthMode::Fixed,
                                      .align = TextAlign::Center};
            const auto measured = MeasureText(ui, sample, options).preferred;
            const int begin = draw->VtxBuffer.Size;
            Text(ui, sample, options);
            Require(Near(ImGui::GetItemRectSize().x, ui.Scale().Px(measured.width)) &&
                        Near(ImGui::GetItemRectSize().y, ui.Scale().Px(measured.height)),
                    "Aligned narrow UTF-8 text must keep the fixed allocation");
            const auto bottom = ImGui::GetItemRectMax().y;
            for (int i = begin; i < draw->VtxBuffer.Size; ++i)
                Require(draw->VtxBuffer[i].pos.y <= bottom + 1,
                        "Aligned lines must not escape the measured height");
        }
}
void CheckAvatar(Context &ui)
{
    auto *draw = ImGui::GetWindowDrawList();
    for (AvatarShape shape : {AvatarShape::Circle, AvatarShape::Square})
        for (float size : {0.5f, 32.f, 48.f})
            for (const char *text : {"AB", "张三", "", "  ", "A\nB", "中文更多文字"})
            {
                AtStart();
                AvatarOptions options{.size = size, .shape = shape};
                const auto measured = MeasureAvatar(ui, options).preferred;
                const auto stable = ImGui::GetID("next-widget");
                Avatar(ui, "avatar", text, options);
                Require(Near(ui.Scale().Px(measured.width), ImGui::GetItemRectSize().x) &&
                            Near(ui.Scale().Px(measured.height), ImGui::GetItemRectSize().y),
                        "Avatar measurement/drawing differs");
                Require(stable == ImGui::GetID("next-widget") && ImGui::GetItemID() == 0 &&
                            !ImGui::IsItemActive(),
                        "Avatar is interactive or leaks identity scope");
            }
    // The host reference is deliberately a synthetic texture; no renderer/GPU is created by this check.
    const auto imageHandle = TestImage(ui);
    const auto textureId = meldra::engine::NativeImage(ui.Runtime(), imageHandle).GetTexID();
    AvatarOptions image{.size = 48, .texture = imageHandle, .uv0 = {0.8f, 0.2f}, .uv1 = {0.2f, 0.9f}};
    AtStart();
    const ImVec2 start = ImGui::GetCursorScreenPos();
    Avatar(ui, "image", "中文", image);
    const float side = ui.Scale().Px(image.size), radius = side / 2;
    const ImVec2 center{start.x + radius, start.y + radius};
    int checked = 0, fringes = 0;
    float minX = center.x, maxX = center.x, minY = center.y, maxY = center.y;
    for (const auto &command : draw->CmdBuffer)
        // Atlas references may still be waiting for the host's GPU upload in this headless test.
        if (command.TexRef._TexData == nullptr && command.GetTexID() == textureId)
            for (unsigned int i = 0; i < command.ElemCount; ++i)
            {
                const auto &v = draw->VtxBuffer[command.VtxOffset + draw->IdxBuffer[command.IdxOffset + i]];
                const float x = v.pos.x - center.x, y = v.pos.y - center.y;
                Require(x * x + y * y <= radius * radius + 0.05f,
                        "Circular image has rectangular corner geometry");
                const float u = image.uv0.x + (image.uv1.x - image.uv0.x) * (v.pos.x - start.x) / side;
                const float w = image.uv0.y + (image.uv1.y - image.uv0.y) * (v.pos.y - start.y) / side;
                Require(Near(v.uv.x, u) && Near(v.uv.y, w), "Circle UV mapping differs from source region");
                minX = std::min(minX, v.pos.x);
                maxX = std::max(maxX, v.pos.x);
                minY = std::min(minY, v.pos.y);
                maxY = std::max(maxY, v.pos.y);
                ++checked;
                if ((v.col & IM_COL32_A_MASK) == 0)
                    ++fringes;
            }
    Require(checked > 36 && fringes > 0, "Circular UV mesh/fringe was not emitted");
    Require(minX < start.x + 1 && maxX > start.x + side - 1 && minY < start.y + 1 &&
                maxY > start.y + side - 1,
            "Circular image mesh did not cover the requested avatar diameter");
    const auto fallbackGeometry = [&](std::string_view text) {
        AtStart();
        const int first = draw->VtxBuffer.Size;
        Avatar(ui, "fallback", text, {.size = 64, .shape = AvatarShape::Square});
        return std::vector<ImDrawVert>(draw->VtxBuffer.Data + first,
                                       draw->VtxBuffer.Data + draw->VtxBuffer.Size);
    };
    for (const auto &pair : {std::pair{"", "?"}, std::pair{"   ", "?"}, std::pair{"张三更多", "张三"},
                             std::pair{"AB\nSecond line", "AB"}})
    {
        const auto actual = fallbackGeometry(pair.first), expected = fallbackGeometry(pair.second);
        Require(actual.size() == expected.size(), "Avatar fallback glyph count differs");
        bool hasGlyphs = false;
        for (size_t i = 0; i < actual.size(); ++i)
        {
            const auto &a = actual[i], &b = expected[i];
            Require(Near(a.pos.x, b.pos.x) && Near(a.pos.y, b.pos.y) && Near(a.uv.x, b.uv.x) &&
                        Near(a.uv.y, b.uv.y) && a.col == b.col,
                    "Avatar fallback prefix/default differs");
            hasGlyphs = hasGlyphs || a.col == ImGui::GetColorU32(ImGuiCol_Text);
        }
        Require(hasGlyphs, "Avatar fallback did not render text");
    }
}
void CheckAlpha(Context &ui)
{
    auto *draw = ImGui::GetWindowDrawList();
    const float saved = ImGui::GetStyle().Alpha;
    ImGui::GetStyle().Alpha = 0.8f;
    ImGui::BeginDisabled();
    ImGui::BeginDisabled();
    const int expected = static_cast<int>(std::round(0.8f * ImGui::GetStyle().DisabledAlpha * 255));
    for (const auto tone : {TextTone::Normal, TextTone::Muted, TextTone::Primary, TextTone::Success,
                            TextTone::Warning, TextTone::Danger})
    {
        AtStart();
        const int first = draw->VtxBuffer.Size;
        Text(ui, "Disabled", {.tone = tone});
        Require(draw->VtxBuffer.Size > first, "Missing disabled text");
        for (int i = first; i < draw->VtxBuffer.Size; ++i)
            Require(std::abs(static_cast<int>(draw->VtxBuffer[i].col >> IM_COL32_A_SHIFT) - expected) <= 1,
                    "Text alpha was multiplied twice");
    }
    AtStart();
    const auto disabledImage = TestImage(ui);
    const auto disabledId = meldra::engine::NativeImage(ui.Runtime(), disabledImage).GetTexID();
    Avatar(ui, "disabled-image", "A", {.shape = AvatarShape::Square, .texture = disabledImage});
    int imageVertices = 0;
    for (const auto &command : draw->CmdBuffer)
        if (command.TexRef._TexData == nullptr && command.GetTexID() == disabledId)
            for (unsigned int i = 0; i < command.ElemCount; ++i)
            {
                const auto &v = draw->VtxBuffer[command.VtxOffset + draw->IdxBuffer[command.IdxOffset + i]];
                Require(std::abs(static_cast<int>(v.col >> IM_COL32_A_SHIFT) - expected) <= 1,
                        "Avatar texture alpha was multiplied twice");
                ++imageVertices;
            }
    Require(imageVertices == 6, "Square avatar texture did not emit its two triangles");
    ImGui::EndDisabled();
    ImGui::EndDisabled();
    ImGui::GetStyle().Alpha = saved;
}
void CheckClip(Context &ui)
{
    auto *draw = ImGui::GetWindowDrawList();
    const auto parentMin = draw->GetClipRectMin(), parentMax = draw->GetClipRectMax();
    const ImVec2 clipMin{55, 75}, clipMax{70, 90};
    ImGui::PushClipRect(clipMin, clipMax, true);
    const auto checkCommands = [&](int start) {
        Require(draw->VtxBuffer.Size > start, "Partially clipped item did not draw");
        for (const auto &command : draw->CmdBuffer)
        {
            bool addedVertices = false;
            for (unsigned int i = 0; i < command.ElemCount; ++i)
                if (command.VtxOffset + draw->IdxBuffer[command.IdxOffset + i] >=
                    static_cast<unsigned int>(start))
                    addedVertices = true;
            if (addedVertices)
                Require(command.ClipRect.x >= clipMin.x && command.ClipRect.y >= clipMin.y &&
                            command.ClipRect.z <= clipMax.x && command.ClipRect.w <= clipMax.y,
                        "Display drawing escaped ancestor clip");
        }
    };
    AtStart();
    int vertices = draw->VtxBuffer.Size;
    Text(ui, "Visible clipped text", {.width = 100});
    checkCommands(vertices);
    AtStart();
    vertices = draw->VtxBuffer.Size;
    Avatar(ui, "clipped", "A", {.size = 48, .texture = TestImage(ui)});
    checkCommands(vertices);
    ImGui::SetCursorScreenPos({500, 500});
    vertices = draw->VtxBuffer.Size;
    const int indices = draw->IdxBuffer.Size;
    Text(ui, "Outside", {.layout = TextLayout::Wrap, .width = 50});
    Require(!ImGui::IsItemVisible(), "Fully clipped Text still reports visibility");
    Avatar(ui, "outside", "张", {.size = 32, .texture = TestImage(ui)});
    Require(!ImGui::IsItemVisible() && vertices == draw->VtxBuffer.Size && indices == draw->IdxBuffer.Size,
            "Fully clipped display item emitted geometry");
    ImGui::PopClipRect();
    Require(Near(parentMin.x, draw->GetClipRectMin().x) && Near(parentMin.y, draw->GetClipRectMin().y) &&
                Near(parentMax.x, draw->GetClipRectMax().x) && Near(parentMax.y, draw->GetClipRectMax().y),
            "Display item leaked a clip scope");
}
void CheckInvalid(Context &ui)
{
    const auto reject = [](const auto &call) {
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto id = ImGui::GetItemID();
        const int vertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        bool invalid = false;
        try
        {
            call();
        }
        catch (const std::invalid_argument &)
        {
            invalid = true;
        }
        Require(invalid, "Invalid display dimensions/UV accepted");
        Require(id == ImGui::GetItemID() && vertices == ImGui::GetWindowDrawList()->VtxBuffer.Size &&
                    Near(cursor.x, ImGui::GetCursorScreenPos().x) &&
                    Near(cursor.y, ImGui::GetCursorScreenPos().y),
                "Rejected configuration changed item/draw/cursor state");
    };
    for (float value : {-1.f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::quiet_NaN()})
    {
        reject([&] { MeasureText(ui, "A", {.width = value}); });
        reject([&] { Text(ui, "A", {.width = value}); });
        reject([&] { MeasureAvatar(ui, {.size = value}); });
        reject([&] { Avatar(ui, "invalid", "A", {.size = value}); });
    }
    reject([&] { MeasureAvatar(ui, {.size = 0}); });
    reject([&] { Avatar(ui, "zero", "A", {.size = 0}); });
    reject([&] { MeasureText(ui, "A", {.align = static_cast<TextAlign>(99)}); });
    reject([&] { Text(ui, "A", {.align = static_cast<TextAlign>(99)}); });
    for (float value : {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
    {
        reject([&] { MeasureAvatar(ui, {.uv0 = {value, 0}}); });
        reject([&] { Avatar(ui, "uv", "A", {.uv1 = {1, value}}); });
    }
}
} // namespace
int main()
{
    using namespace violet_ui;
    try
    {
        ImGui::CreateContext();
        auto nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1400, 1000};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        // No filesystem/GPU dependency. Missing CJK glyphs use ImGui's fallback glyph but still exercise
        // multi-byte decoding and prefix boundaries. Actual CJK appearance needs the product font and host.
        io.Fonts->AddFontDefault();
        {
            Context ui(*nativeRuntime);
            float initialHeight = 0, initialAvatar = 0;
            for (float dpi : {96.f, 144.f, 96.f})
            {
                ImGui::NewFrame();
                {
                    StyleScope scope(ui, {dpi, {1400, 1000}, {1400, 1000}});
                    ImGui::SetNextWindowPos({10, 10});
                    ImGui::SetNextWindowSize({1300, 900});
                    ImGui::Begin("Headless check", nullptr, ImGuiWindowFlags_NoSavedSettings);
                    ImGui::Dummy({1, 1});
                    CheckText(ui);
                    CheckTextAlignment(ui);
                    CheckAvatar(ui);
                    CheckAlpha(ui);
                    CheckClip(ui);
                    CheckInvalid(ui);
                    const float height = ui.Scale().Px(MeasureText(ui, "DPI", {}).preferred.height);
                    const float avatar = ui.Scale().Px(MeasureAvatar(ui).preferred.width);
                    if (initialHeight == 0)
                    {
                        initialHeight = height;
                        initialAvatar = avatar;
                    }
                    // Native text extents round a fractional line height to pixels; geometric LU sizes do
                    // not.
                    Require(std::abs(height - initialHeight * dpi / 96) <= 1 &&
                                Near(avatar, initialAvatar * dpi / 96) &&
                                (dpi != 96 || Near(height, initialHeight)),
                            "DPI geometry drifted or scaled twice");
                    ImGui::End();
                }
                ImGui::Render();
            }
        }
        nativeRuntime.reset();
        ImGui::DestroyContext();
        std::cout << "PASS: display measurement, wrapping, UTF-8, alpha, circular UV mesh, DPI, clipping, "
                     "invalid input\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
