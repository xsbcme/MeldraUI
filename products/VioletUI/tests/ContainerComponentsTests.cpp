#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <meldra/engine/NativeAccess.h>
#include <meldra/layout/Grid.h>
#include <memory>
#include <stdexcept>
#include <violet_ui/Layout.h>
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
void NaturalCardsAndGrid()
{
    namespace l = meldra::layout;
    Fixture f;
    int calls = 0;
    float bodyBottom = 0, bodyClipBottom = 0, bodyScrollMaximum = 0, measuredWidth = 0;
    CardSlots slots;
    const auto section = [&](std::string_view text, auto &draw, auto &measure, bool body = false) {
        draw = [&, text, body] {
            ++calls;
            const float width = f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x);
            if (body)
            {
                Require(std::abs(width - measuredWidth) < .01f, "Body measure uses actual native width");
                bodyClipBottom = ImGui::GetCursorScreenPos().y + ImGui::GetContentRegionAvail().y;
                bodyScrollMaximum = ImGui::GetScrollMaxY();
            }
            Text(*f.ui, text,
                 {.layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed});
            if (body)
                bodyBottom = ImGui::GetItemRectMax().y;
        };
        measure = [&, text, body](float width) {
            if (body)
                measuredWidth = width; // Test instrumentation, no UI/business mutation.
            return MeasureText(
                       *f.ui, text,
                       {.layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed})
                .preferred.height;
        };
    };
    section("Header with wrapping text", slots.header, slots.measureHeader);
    section("Natural card content wraps at its actual allocated width. "
            "The library owns its padding, divider and scrollbar clearance.",
            slots.body, slots.measureBody, true);
    section("Footer is measured on the very first frame", slots.footer, slots.measureFooter);
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (float width : {330.f, 330.13f, 205.f, 205.79f})
        {
            f.Settle(
                [&] {
                    const int before = calls;
                    const auto cursor = ImGui::GetCursorScreenPos();
                    const auto measured = MeasureCard(*f.ui, width, slots);
                    Require(calls == before && Near(cursor.y, ImGui::GetCursorScreenPos().y),
                            "MeasureCard neither draws nor changes cursor");
                    Require(MeasureCard(*f.ui, width - 80, slots).height >= measured.height,
                            "Wrapping propagates into natural height");
                    Card(*f.ui, "natural", slots,
                         {.width = l::Dimension::Fixed(width), .height = {l::Sizing::Auto}});
                    Require(calls == before + 3, "Natural Card draws each section once");
                    Require(Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), measured.height),
                            "Measured height equals actual card occupation");
                    Require(bodyBottom <= bodyClipBottom + 1, "Natural body does not cut the last line");
                },
                2);
            Require(bodyScrollMaximum <= 1, "Natural card does not invent body overflow");
        }
    }
    f.Frame([&] {
        const auto height = [](float width) { return width >= 111.5f ? 20.f : 40.f; };
        CardSlots threshold{.body =
                                [&] {
                                    const float width = f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x);
                                    ImGui::Dummy(f.ui->Scale().Px(width, height(width)));
                                    Require(
                                        ImGui::GetItemRectMax().y <=
                                            ImGui::GetWindowPos().y + ImGui::GetWindowHeight() + .5f,
                                        "First-frame height respects fractional native wrapping boundary");
                                },
                            .measureBody = height};
        const auto &theme = f.ui->GetTheme();
        const float width =
            2 * theme.components.card.padding.value_or((theme.spacing.md + theme.spacing.lg) / 2) + 8 +
            111.7f;
        Card(*f.ui, "threshold", threshold, {.width = l::Dimension::Fixed(width)});
    });
    auto theme = f.ui->GetTheme();
    theme.components.card.padding = 25.f;
    theme.components.divider.gap = 8.f;
    theme.components.control.itemGap = 11.f;
    f.ui->SetTheme(theme);
    f.Frame([&] {
        const int before = calls;
        const auto size = MeasureCard(*f.ui, 330, slots, {.bodyScroll = false});
        Card(*f.ui, "themed", slots, {.bodyScroll = false, .width = l::Dimension::Fixed(330)});
        Require(calls == before + 3 && Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), size.height),
                "Theme changes use shared geometry without cached height");
    });
    f.Frame([&] {
        bool rejected = false;
        try
        {
            Card(*f.ui, "missing-measure", CardSlots{.body = [] {}});
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Auto height rejects missing measurement before drawing");
        rejected = false;
        try
        {
            MeasureCard(*f.ui, 300, CardSlots{.body = [] {}, .measureBody = [](float) { return -1.f; }});
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Invalid pure height is rejected");
        rejected = false;
        try
        {
            MeasureCard(*f.ui, 300, CardSlots{.measureBody = [](float) { return 1.f; }});
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        Require(rejected, "Orphan measurement is rejected");
    });
}
void CardSizing()
{
    namespace l = meldra::layout;
    Fixture f;
    for (float dpi : {96.f, 144.f, 192.f})
    {
        f.dpi = dpi;
        f.Frame([&] {
            const CardSlots slots{.body = [&] { ImGui::Dummy(f.ui->Scale().Px(20, 50)); },
                                  .measureBody = [](float) { return 50.f; }};
            const auto origin = ImGui::GetCursorScreenPos();
            const auto available = ImGui::GetContentRegionAvail();
            const float natural = MeasureCard(*f.ui, 300, slots).height;
            Card(*f.ui, "fixed-param", slots,
                 {.width = l::Dimension::Fixed(300), .height = l::Dimension::Fixed(240)});
            Require(Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), 240), "Fixed height is a parameter");
            ImGui::SetCursorScreenPos(origin);
            Card(*f.ui, "fill-param", slots, {.height = l::Dimension::Fill()});
            Require(Near(ImGui::GetItemRectSize().x, available.x) &&
                        Near(ImGui::GetItemRectSize().y, available.y),
                    "Fill resolves the current allocation on both axes");
            ImGui::SetCursorScreenPos(origin);
            CardOptions clamped;
            clamped.width = l::Dimension::Fixed(300);
            clamped.height.min = natural + 30;
            clamped.height.max = natural + 50;
            Card(*f.ui, "min-param", slots, clamped);
            Require(Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), natural + 30),
                    "Auto respects min height");
            ImGui::SetCursorScreenPos(origin);
            clamped.height.min = 0;
            clamped.height.max = 40;
            Card(*f.ui, "max-param", slots, clamped);
            Require(Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), 40), "Auto respects max height");
            ImGui::SetCursorScreenPos(origin);
            Card(*f.ui, "explicit-size", meldra::Vec2{260, 100}, slots, clamped);
            Require(Near(f.ui->Scale().Lu(ImGui::GetItemRectSize().y), 100),
                    "Explicit allocation overrides dimensions");
            int calls = 0;
            const CardSlots zero{.body = [&] { ++calls; }, .measureBody = [](float) { return 20.f; }};
            Require(MeasureCard(*f.ui, 0, zero).width == 0, "Zero width measurement stays fixed zero");
            Card(*f.ui, "zero", zero, {.width = l::Dimension::Fixed(0)});
            Require(calls == 0 && ImGui::GetItemRectSize().x == 0, "Zero width never becomes native fill");
            ImGui::SetCursorScreenPos(origin);
            int footerCalls = 0;
            Card(*f.ui, "footer-override", CardSlots{.footer = [&] { ++footerCalls; }},
                 {.footerHeight = 40.f, .width = l::Dimension::Fixed(200)});
            Require(footerCalls == 1, "An explicit footer block needs no footer measure");
        });
    }
}
void GridGeometry()
{
    namespace l = meldra::layout;
    Fixture f;
    std::array<ImVec2, 3> positions{}, sizes{};
    const auto item = [&](std::size_t index, float height) {
        return CardSlots{.header =
                             [&, index] {
                                 positions[index] = ImGui::GetWindowPos();
                                 sizes[index] = ImGui::GetWindowSize();
                                 ImGui::Dummy(f.ui->Scale().Px(20, 20));
                             },
                         .body = [&, height] { ImGui::Dummy(f.ui->Scale().Px(20, height)); },
                         .measureHeader = [](float) { return 20.f; },
                         .measureBody = [height](float) { return height; }};
    };
    const std::array slots{item(0, 100), item(1, 40), item(2, 20)};
    const char *ids[]{"first", "second", "third"};
    for (float dpi : {96.f, 120.f, 144.f, 192.f, 96.f})
    {
        f.dpi = dpi;
        for (auto mode : {l::GridMode::Rows, l::GridMode::Masonry})
            f.Settle(
                [&] {
                    std::vector<l::Node> nodes(4);
                    for (std::size_t i = 0; i < slots.size(); ++i)
                        nodes[i].measure = [&, i](float width) {
                            return MeasureCard(*f.ui, width, slots[i]);
                        };
                    nodes[3].visible = false;
                    nodes[3].measure = [](float) -> l::Size {
                        throw std::runtime_error("Hidden item measured");
                    };
                    auto grid = l::Grid(std::move(nodes), 660.13f,
                                        {.minimumColumnWidth = 300, .gap = 20, .mode = mode});
                    DrawLayout(*f.ui, grid.root, [&](std::size_t group, const l::Rect &, meldra::Vec2) {
                        DrawLayout(
                            *f.ui, grid.root.children[group],
                            [&](std::size_t cell, const l::Rect &rect, meldra::Vec2) {
                                const auto i = grid.indices[group][cell];
                                Card(*f.ui, ids[i], meldra::Vec2{rect.width, rect.height}, slots[i]);
                            },
                            l::LayoutAnchor::Border);
                    });
                    Require(Near(positions[0].y, positions[1].y), "First cards share the same top");
                    Require(Near(positions[1].x - positions[0].x, f.ui->Scale().Px(340.065f)),
                            "Native columns use declared gap without extra item spacing");
                    const int predecessor = mode == l::GridMode::Rows ? 0 : 1;
                    Require(Near(positions[2].x, positions[predecessor].x) &&
                                Near(positions[2].y,
                                     positions[predecessor].y + sizes[predecessor].y + f.ui->Scale().Px(20)),
                            "Next card follows the row maximum or actual shortest column");
                    Require(mode != l::GridMode::Rows || Near(sizes[0].y, sizes[1].y),
                            "Rows allocate equal native heights");
                },
                2);
    }
    f.Frame([&] {
        const auto &theme = f.ui->GetTheme();
        const float width =
            2 * theme.components.card.padding.value_or((theme.spacing.md + theme.spacing.lg) / 2) + 6;
        float measuredWidth = 0;
        CardSlots tiny{.body =
                           [&] {
                               const auto actual = f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x);
                               Require(std::abs(actual - measuredWidth) < .01f,
                                       "Tiny rail viewport matches pure measurement");
                               ImGui::Dummy(f.ui->Scale().Px(actual, 20));
                           },
                       .measureBody =
                           [&](float width) {
                               measuredWidth = width;
                               return 20.f;
                           }};
        Card(*f.ui, "tiny-rail", tiny, {.width = l::Dimension::Fixed(width)});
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
        NaturalCardsAndGrid();
        CardSizing();
        GridGeometry();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Overlay scrollbars and fixed card slots passed\n";
}
