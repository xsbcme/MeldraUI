#include "state/ContextState.h"
#include "widgets/detail/ColorValue.h"
#include <cmath>
#include <functional>
#include <imgui_internal.h>
#include <iostream>
#include <meldra/engine/NativeAccess.h>
#include <memory>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/components/ColorField.h>
#include <violet_ui/widgets/ColorSwatch.h>

namespace
{
using namespace violet_ui;
void Require(bool ok, const char *message)
{
    if (!ok)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 0.1f;
}
struct Rect
{
    ImVec2 min, max;
    ImVec2 Center() const
    {
        return {(min.x + max.x) / 2, (min.y + max.y) / 2};
    }
};
Rect LastRect()
{
    return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
}
class Fixture
{
  public:
    std::unique_ptr<meldra::Runtime> nativeRuntime;
    Fixture()
    {
        ImGui::CreateContext();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1600, 1200};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*nativeRuntime);
        other = std::make_unique<Context>(*nativeRuntime);
    }
    ~Fixture()
    {
        other.reset();
        ui.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame(const std::function<void()> &draw)
    {
        ImGui::NewFrame();
        {
            StyleScope scope(*ui, {dpi, {1600, 1200}, {1920, 1200}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1200, 1000});
            ImGui::Begin("Standalone", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int count = 3)
    {
        for (int i = 0; i < count; ++i)
            Frame(draw);
    }
    void Move(ImVec2 point, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame(draw);
    }
    void Mouse(bool down, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMouseButtonEvent(0, down);
        Frame(draw);
    }
    void Click(ImVec2 point, const std::function<void()> &draw)
    {
        Move(point, draw);
        Mouse(true, draw);
        Mouse(false, draw);
    }
    void Key(ImGuiKey key, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame(draw);
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame(draw);
    }
    std::unique_ptr<Context> ui, other;
    float dpi = 96;
};

void Parsing()
{
    ColorRgba value{.1234567f, .45f, .67f, .3456789f};
    const float alpha = value.a;
    Require(widgets::ParseColorHex("#aB00Ff", true, value) && value.r == 171.f / 255 && value.g == 0 &&
                value.b == 1 && value.a == alpha,
            "RGB HEX retains exact opacity");
    Require(widgets::ColorHex(value) == "#AB00FF", "HEX canonicalizes uppercase");
    for (auto text : {"", "#", "#12345", "#GG1122", "#12-122", "#11223344 ", "112233"})
    {
        const auto before = value;
        Require(!widgets::ParseColorHex(text, true, value) && value == before, "Invalid HEX is atomic");
    }
    const auto before = value;
    Require(!widgets::ParseColorHex("#11223344", false, value) && value == before,
            "Alpha-disabled mode rejects eight digits");
    Require(widgets::ParseColorHex("#11223300", true, value) && value.a == 0, "RGBA order and zero alpha");
    Require(widgets::ColorOpacity(value) == "0%", "Fully transparent is explicit");
    float channel = .1234567f;
    for (auto text : {"", "-1", "256", "12.5", "2x", "999999999999"})
        Require(!widgets::ParseColorByte(text, channel) && channel == .1234567f,
                "Invalid channel never quantizes accepted value");
}
void Replace(Fixture &f, const std::function<void()> &draw, const char *text)
{
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    f.Key(ImGuiKey_A, draw);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
    f.Frame(draw);
    ImGui::GetIO().AddInputCharactersUTF8(text);
    f.Frame(draw);
}
void Drafts()
{
    Fixture f;
    ColorRgba color{.1234567f, .4567891f, .7654321f, .3456789f};
    ColorPickerOptions options{.language = ColorLanguage::English};
    int changes = 0;
    bool focus = false, show = true, ancestor = false;
    int focusOffset = 0;
    const auto draw = [&] {
        if (!show)
            return;
        ImGui::BeginDisabled(ancestor);
        if (focus)
        {
            ImGui::SetKeyboardFocusHere(focusOffset);
            focus = false;
        }
        changes += ColorPicker(*f.ui, "picker", color, 300, options);
        ImGui::EndDisabled();
    };
    f.Settle(draw);
    const auto initial = color;
    Require(changes == 0 && color == initial, "Idle rendering preserves all exact floats");
    focus = true;
    f.Settle(draw);
    Require(ImGui::GetCurrentContext()->InputTextState.ID != 0, "HEX reachable by keyboard");
    f.Key(ImGuiKey_Enter, draw);
    Require(color == initial, "Submitting untouched HEX does not quantize floats");
    focusOffset = 1;
    focus = true;
    f.Settle(draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(color == initial, "Submitting an untouched numeric channel does not quantize floats");
    focusOffset = 0;
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#1122");
    Require(color == initial, "Incomplete text cannot modify color");
    f.Key(ImGuiKey_Enter, draw);
    Require(color == initial, "Invalid submission cannot modify color");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#AA00FF");
    color.a = .2345678f; // An external source updates alpha while HEX is being edited.
    f.Frame(draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(color.r == 170.f / 255 && color.g == 0 && color.b == 1 && color.a == .2345678f,
            "Six-digit draft accepts RGB and keeps latest external alpha");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#10203000");
    f.Key(ImGuiKey_Enter, draw);
    Require(color == ColorRgba{16.f / 255, 32.f / 255, 48.f / 255, 0}, "RGBA HEX changes alpha atomically");
    options.alpha = false;
    focus = true;
    f.Settle(draw);
    const auto rgbOnly = color;
    Replace(f, draw, "#FFFFFF88");
    f.Key(ImGuiKey_Enter, draw);
    Require(color == rgbOnly, "Alpha-disabled editor rejects alpha text");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#ABCDEF");
    f.Key(ImGuiKey_Escape, draw);
    Require(color == rgbOnly, "Escape discards draft instead of committing");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#445566");
    f.Click({950, 800}, draw);
    Require(color.r == 68.f / 255, "Blur commits valid drafts");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#FFFFFF");
    const auto beforeDisable = color;
    ancestor = true;
    f.Settle(draw);
    ancestor = false;
    f.Settle(draw);
    Require(color == beforeDisable, "Ancestor disabling cannot commit an active draft");
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#010203");
    show = false;
    f.Settle(draw);
    show = true;
    f.Settle(draw);
    Require(color == beforeDisable, "Omitted editor cannot submit stale drafts");
    options.readOnly = true;
    focus = true;
    f.Settle(draw);
    Replace(f, draw, "#FFFFFF");
    f.Key(ImGuiKey_Enter, draw);
    Require(color == beforeDisable, "Read-only editor cannot change color");
}
bool PopupOpen()
{
    return ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
}
void Fields()
{
    Fixture f;
    ColorRgba color{.1234567f, .2345678f, .3456789f, 0};
    ColorFieldOptions options{.language = ColorLanguage::English};
    Rect field;
    bool ancestor = false, show = true, clip = false;
    float width = 220;
    int changes = 0;
    const auto draw = [&] {
        if (!show)
            return;
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto id = ImGui::GetItemID();
        const int vertices = ImGui::GetWindowDrawList()->VtxBuffer.Size;
        const auto measured = MeasureColorField(*f.ui, width, options);
        MeasureColorSwatch(*f.ui, 40, 24);
        Require(ImGui::GetItemID() == id && ImGui::GetWindowDrawList()->VtxBuffer.Size == vertices &&
                    cursor.x == ImGui::GetCursorScreenPos().x && cursor.y == ImGui::GetCursorScreenPos().y,
                "Field/swatch measurement is pure");
        ImGui::BeginDisabled(ancestor);
        if (clip)
            ImGui::SetCursorPosY(2000);
        changes += ColorField(*f.ui, "color", color, width, options);
        field = LastRect();
        ImGui::EndDisabled();
        Require(Near(field.max.x - field.min.x, f.ui->Scale().Px(measured.preferred.width)) &&
                    Near(field.max.y - field.min.y, f.ui->Scale().Px(measured.preferred.height)),
                "Field closed geometry matches measurement, including open popup");
    };
    for (float dpi : {96.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (float w : {60.f, 148.f, 220.f, 350.f})
        {
            width = w;
            f.Settle(draw);
        }
    }
    width = 220;
    f.Settle(draw);
    Require(changes == 0, "Field never passively rounds color");
    f.Click(field.Center(), draw);
    f.Settle(draw);
    Require(PopupOpen(), "Field opens native popup");
    f.Key(ImGuiKey_Escape, draw);
    f.Settle(draw);
    Require(!PopupOpen(), "Escape closes inspection popup without changing values");
    options.readOnly = true;
    f.Settle(draw);
    f.Click(field.Center(), draw);
    Require(PopupOpen(), "Read-only permits inspection");
    f.Key(ImGuiKey_Escape, draw);
    options.readOnly = false;
    options.disabled = true;
    f.Settle(draw);
    f.Click(field.Center(), draw);
    Require(!PopupOpen(), "Disabled blocks opening");
    options.disabled = false;
    ancestor = true;
    f.Settle(draw);
    f.Click(field.Center(), draw);
    Require(!PopupOpen(), "Ancestor disable wins over local enabled");
    ancestor = false;
    f.Settle(draw);
    f.Click(field.Center(), draw);
    Require(PopupOpen(), "Reenabled opens");
    show = false;
    f.Settle(draw);
    Require(!PopupOpen(), "Omission cleans popup");
    show = true;
    f.Settle(draw);
    f.Click(field.Center(), draw);
    clip = true;
    f.Settle(draw);
    Require(!PopupOpen(), "Clipping cleans popup");
}
void Swatches()
{
    Fixture f;
    f.Frame([&] {
        auto *draw = ImGui::GetWindowDrawList();
        for (bool disabled : {false, true})
        {
            ImGui::BeginDisabled(disabled);
            const int first = draw->VtxBuffer.Size;
            ColorSwatch(*f.ui, {1, 0, 0, 0}, 48, 24);
            bool red = false, checker = false;
            const int alpha = static_cast<int>(std::lround(ImGui::GetStyle().Alpha * 255));
            for (int i = first; i < draw->VtxBuffer.Size; ++i)
            {
                const auto c = draw->VtxBuffer[i].col;
                red |= (c & 0xffffff) == 0xff;
                checker |= (c & 0xffffff) != 0xff;
                Require(std::abs(static_cast<int>(c >> 24) - alpha) <= 1, "Disabled alpha applied once");
            }
            Require(red && checker, "Zero opacity keeps opaque RGB and actual checker preview");
            ImGui::EndDisabled();
        }
    });
}
} // namespace
int main()
{
    try
    {
        Parsing();
        Drafts();
        Fields();
        Swatches();
        std::cout << "Color controls passed\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
