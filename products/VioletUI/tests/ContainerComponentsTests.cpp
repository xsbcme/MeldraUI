#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/containers/Scrollbar.h>

namespace
{
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 1.5f;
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
        io.DisplaySize = {1200, 900};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*nativeRuntime);
    }
    ~Fixture()
    {
        ui.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame(const std::function<void()> &draw)
    {
        ImGui::NewFrame();
        {
            StyleScope scope(*ui, {dpi, {1200, 900}, {1200, 900}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1160, 860});
            ImGui::Begin("ContainerComponents", nullptr,
                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings);
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int frames = 4)
    {
        for (int i = 0; i < frames; ++i)
            Frame(draw);
    }
    std::unique_ptr<Context> ui;
    float dpi = 96;
};
void OverlayAndComposition()
{
    Fixture f;
    float height = 50, width = 0;
    int calls = 0, clicks = 0;
    ScrollbarResult result;
    const auto draw = [&] {
        const int before = calls;
        result = Scrollbar(*f.ui, "overlay", {300, 150},
                           [&] {
                               ++calls;
                               width = f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x);
                               if (Button(*f.ui, "fill", "Full width button", width))
                                   ++clicks;
                               ImGui::Dummy(f.ui->Scale().Px(500, height));
                           },
                           {.horizontal = true});
        Require(calls == before + 1, "Scrollbar never draws content twice for measurement");
    };
    f.Settle(draw);
    Require(!result.vertical.visible && result.horizontal.visible, "Each axis reports actual overflow");
    const float full = width;
    Require(Near(full, 292), "Content excludes the default rail before vertical overflow exists");
    height = 600;
    f.Settle(draw);
    Require(result.vertical.visible && Near(width, full), "Overflow preserves the safe content width");
    const auto thumb = result.vertical.thumb;
    auto &io = ImGui::GetIO();
    io.AddMousePosEvent(thumb.x + thumb.width / 2, thumb.y + thumb.height / 2);
    f.Frame(draw);
    io.AddMouseButtonEvent(0, true);
    f.Frame(draw);
    io.AddMousePosEvent(thumb.x + thumb.width / 2, thumb.y + 400);
    f.Frame(draw);
    Require(result.vertical.held && result.verticalShown,
            "A held scrollbar stays visible after leaving the scroll area");
    io.AddMouseButtonEvent(0, false);
    f.Settle(draw);
    Require(result.metrics.offset.y > 0 && clicks == 0,
            "Overlay drag scrolls without activating the full-width content button");
    height = 1;
    f.Settle(draw);
    Require(!result.vertical.visible && Near(result.metrics.offset.y, 0), "Shrinking content clamps offset");
    for (float dpi : {96.f, 144.f, 96.f})
    {
        f.dpi = dpi;
        height = 600;
        f.Settle(draw);
        Require(Near(width, full) && Near(result.vertical.track.width, 4 * dpi / 96),
                "Overlay geometry scales once and preserves logical viewport width");
    }
    f.Frame([&] {
        const float alpha = ImGui::GetStyle().Alpha;
        try
        {
            Scrollbar(*f.ui, "throw", {200, 100}, [] { throw std::runtime_error("expected"); });
        }
        catch (const std::runtime_error &)
        {
        }
        Require(Near(alpha, ImGui::GetStyle().Alpha), "Throwing content restores product style");
        Button(*f.ui, "after", "After exception");
        bool rejected = false;
        try
        {
            Scrollbar(*f.ui, "invalid", {10, std::numeric_limits<float>::quiet_NaN()}, {});
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Nonfinite dimensions are rejected before creating native scopes");
    });
}
int ColorLayer(ImU32 color)
{
    const auto *data = ImGui::GetDrawData();
    for (int i = 0; i < data->CmdListsCount; ++i)
        for (const auto &vertex : data->CmdLists[i]->VtxBuffer)
            if (vertex.col == color)
                return i;
    return -1;
}
void OverlayOrderAndVisibility()
{
    Fixture f;
    constexpr auto thumbColor = IM_COL32(17, 213, 61, 255);
    constexpr auto contentColor = IM_COL32(203, 23, 131, 255);
    constexpr auto coverColor = IM_COL32(13, 111, 211, 255);
    ScrollbarResult result;
    ScrollbarOptions options;
    options.thumbColor = options.hoveredColor = options.activeColor = thumbColor;
    ImVec2 point;
    bool cover = false, popup = false;
    const auto draw = [&] {
        result = Scrollbar(
            *f.ui, "layered", {300, 150},
            [&] {
                ImGui::BeginChild("card-surface", {300, 350}, ImGuiChildFlags_None,
                                  ImGuiWindowFlags_NoScrollbar);
                point = ImGui::GetWindowPos();
                ImGui::GetWindowDrawList()->AddRectFilled(point, {point.x + 300, point.y + 350},
                                                          contentColor);
                ImGui::Dummy({300, 350});
                ImGui::EndChild();
            },
            options);
        if (cover)
        {
            ImGui::SetNextWindowPos({point.x + 240, point.y});
            ImGui::SetNextWindowSize({100, 200});
            ImGui::Begin("Foreign cover", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
            auto *draw = ImGui::GetWindowDrawList();
            draw->AddRectFilled({point.x + 240, point.y}, {point.x + 340, point.y + 200}, coverColor);
            ImGui::End();
        }
        if (popup)
        {
            if (!ImGui::IsPopupOpen("native-popup"))
                ImGui::OpenPopup("native-popup");
            ImGui::SetNextWindowPos({point.x + 200, point.y});
            ImGui::SetNextWindowSize({130, 150});
            if (ImGui::BeginPopup("native-popup"))
            {
                ImGui::GetWindowDrawList()->AddRectFilled({point.x + 200, point.y},
                                                          {point.x + 330, point.y + 150}, coverColor);
                ImGui::EndPopup();
            }
        }
    };
    f.Settle(draw);
    Require(result.vertical.visible && !result.verticalShown && ColorLayer(thumbColor) == -1,
            "Default hover policy paints nothing outside the scroll area despite real overflow");
    auto &io = ImGui::GetIO();
    io.AddMousePosEvent(point.x + 50, point.y + 50);
    f.Settle(draw);
    Require(result.verticalShown && ColorLayer(thumbColor) > ColorLayer(contentColor),
            "Hovering descendant content shows a local layer above the entire card subtree");
    const float width = result.metrics.viewport.width;
    io.AddMousePosEvent(1100, 800);
    f.Settle(draw);
    Require(!result.verticalShown && ColorLayer(thumbColor) == -1 &&
                Near(width, result.metrics.viewport.width),
            "Leaving the area hides painting without changing layout width");
    options.visibility = ScrollbarVisibility::Always;
    cover = true;
    f.Settle(draw);
    Require(ColorLayer(coverColor) > ColorLayer(thumbColor) && ColorLayer(thumbColor) >= 0,
            "A foreign window sorts above the local scrollbar layer");
    cover = false;
    popup = true;
    f.Settle(draw);
    Require(ColorLayer(coverColor) > ColorLayer(thumbColor) && ColorLayer(thumbColor) >= 0,
            "A native popup sorts above the local scrollbar layer");
    options.visibility = ScrollbarVisibility::Hover;
    io.AddMousePosEvent(point.x + 290, point.y + 40);
    f.Settle(draw);
    Require(!result.verticalShown, "A popup covering the area prevents hover reveal behind it");
}
void FixedCardSlots()
{
    Fixture f;
    float headerY = 0, footerY = 0, contentY = 0, offset = 0;
    int headers = 0, bodies = 0, footers = 0;
    bool scroll = false;
    const auto draw = [&] {
        int order = 0;
        Card(*f.ui, "fixed", {360, 240},
             CardSlots{.header =
                           [&] {
                               Require(order++ == 0, "Header is submitted first");
                               ++headers;
                               Text("Fixed header");
                               headerY = ImGui::GetItemRectMin().y;
                           },
                       .body =
                           [&] {
                               Require(order++ == 1, "Body is submitted second");
                               ++bodies;
                               offset = ImGui::GetScrollY();
                               Text("Scrollable body");
                               contentY = ImGui::GetItemRectMin().y;
                               ImGui::Dummy(f.ui->Scale().Px(20, 700));
                               if (scroll)
                                   ImGui::SetScrollY(f.ui->Scale().Px(100));
                           },
                       .footer =
                           [&] {
                               Require(order++ == 2, "Footer is submitted last");
                               ++footers;
                               Button(*f.ui, "footer-action", "Fixed footer");
                               footerY = ImGui::GetItemRectMin().y;
                           }});
        Require(order == 3, "Card invokes every supplied slot once");
    };
    f.Settle(draw);
    const float initialHeader = headerY, initialFooter = footerY, initialContent = contentY;
    Require(footerY > headerY && footerY < 260, "Footer is inside the assigned card bounds");
    scroll = true;
    f.Settle(draw);
    Require(offset > 0 && contentY < initialContent && Near(headerY, initialHeader) &&
                Near(footerY, initialFooter),
            "Only body content moves while card header and footer remain fixed");
    Require(headers == bodies && bodies == footers, "Card never measures slots by replaying callbacks");
    f.Frame([&] {
        int bodyCalls = 0, footerCalls = 0;
        Card(*f.ui, "tiny-card", {200, 32},
             CardSlots{.header = [] { Text("Header keeps readable height"); },
                       .body = [&] { ++bodyCalls; },
                       .footer =
                           [&] {
                               ++footerCalls;
                               Text("Footer");
                           }},
             {.footerHeight = 40.f});
        Require(bodyCalls == 0 && footerCalls == 1,
                "Insufficient card space skips body instead of native zero-size fill");
        ImGui::SetCursorPosY(2000);
        int clipped = 0;
        Card(*f.ui, "clipped-card", {200, 100}, CardSlots{.body = [&] { ++clipped; }});
        Require(clipped == 0, "Fully clipped cards do not execute hidden content");
    });
    f.Frame([&] {
        try
        {
            Card(*f.ui, "throwing-card", {200, 140},
                 CardSlots{.body = [] { throw std::runtime_error("expected"); }});
        }
        catch (const std::runtime_error &)
        {
        }
        Card(*f.ui, "after-card", {200, 140}, CardSlots{.body = [] { Text("Balanced"); }});
    });
}
} // namespace
int main()
{
    try
    {
        OverlayAndComposition();
        OverlayOrderAndVisibility();
        FixedCardSlots();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Overlay scrollbars and fixed card slots passed\n";
}
