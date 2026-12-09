#include "state/ContextState.h"
#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/Popover.h>
#include <violet_ui/containers/Card.h>

namespace
{
using namespace violet_ui;
void Require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 1.5f;
}
struct Rect
{
    ImVec2 min{}, max{};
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
        io.DisplaySize = {1280, 900};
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
            StyleScope style(*ui, {dpi, {1280, 900}, {1280, 900}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1240, 860});
            ImGui::Begin("PopoverTests", nullptr,
                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings);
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
    void Move(ImVec2 p, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(p.x, p.y);
        Frame(draw);
    }
    void Mouse(bool down, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMouseButtonEvent(0, down);
        Frame(draw);
    }
    void Click(ImVec2 p, const std::function<void()> &draw)
    {
        Move(p, draw);
        Mouse(true, draw);
        Mouse(false, draw);
        Settle(draw);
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
void Lifecycle()
{
    Fixture f;
    Rect reference, toggle, close, after;
    PopoverResult result;
    bool value = false, disabled = false, ancestor = false, show = true, visible = true, focus = false;
    int references = 0, contents = 0, calls = 0;
    const auto draw = [&] {
        const int before = contents, refBefore = references;
        ImGui::BeginDisabled(ancestor);
        if (show)
        {
            if (!visible)
                ImGui::SetCursorPosY(2000);
            result = Popover(*f.ui, "same",
                             {.reference =
                                  [&] {
                                      ++references;
                                      if (std::exchange(focus, false))
                                          ImGui::SetKeyboardFocusHere();
                                      const bool active = Button(*f.ui, "open", "Open", 100);
                                      reference = LastRect();
                                      return active;
                                  },
                              .content =
                                  [&](PopoverContext &content) {
                                      ++contents;
                                      Switch(*f.ui, "switch", value);
                                      toggle = LastRect();
                                      if (Button(*f.ui, "close", "Close", content.ContentWidth()))
                                          content.Close();
                                      close = LastRect();
                                  }},
                             {.disabled = disabled});
            Require(references == refBefore + 1 && contents <= before + 1,
                    "Slots run at most once per frame");
        }
        ImGui::EndDisabled();
        ImGui::SetCursorPosY(200);
        if (Button(*f.ui, "after", "After", 100))
            ++calls;
        after = LastRect();
    };
    f.Settle(draw);
    Require(!result.open && contents == 0, "Closed Popover invokes no content");
    f.Click(reference.Center(), draw);
    Require(result.open, "Reference release opens Popover");
    f.Click(reference.Center(), draw);
    Require(!result.open, "Clicking reference again closes instead of reopening");
    f.Click(reference.Center(), draw);
    f.Click(toggle.Center(), draw);
    Require(value && result.open, "Interactive contents remain open");
    f.Key(ImGuiKey_Escape, draw);
    Require(!result.open, "Escape closes Popover");
    f.Click(reference.Center(), draw);
    f.Click(close.Center(), draw);
    Require(!result.open, "Content scope closes Popover");
    f.Click(reference.Center(), draw);
    f.Click({900, 700}, draw);
    Require(!result.open, "Outside click closes without immediately reopening");
    f.Click(reference.Center(), draw);
    disabled = true;
    f.Settle(draw);
    Require(!result.open, "Becoming disabled closes Popover");
    f.Click(reference.Center(), draw);
    Require(!result.open, "Disabled reference cannot open Popover");
    disabled = false;
    ancestor = true;
    f.Click(reference.Center(), draw);
    Require(!result.open, "Ancestor disabled has priority");
    ancestor = false;
    f.Key(ImGuiKey_Tab, draw);
    focus = true;
    f.Settle(draw);
    f.Key(ImGuiKey_Space, draw);
    f.Settle(draw);
    Require(result.open, "Reference supports native keyboard activation");
    visible = false;
    f.Settle(draw);
    Require(!result.open, "Clipped reference closes Popover");
    visible = true;
    f.Settle(draw);
    f.Click(reference.Center(), draw);
    Require(result.open, "Visible reference can reopen");
    show = false;
    f.Settle(draw);
    Require(!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
            "Omitting owner removes native popup at EndFrame");
    f.Click(after.Center(), draw);
    Require(calls == 1, "Omitted Popover leaves normal controls interactive");
    show = true;
    f.Settle(draw);
    f.Click(reference.Center(), draw);
    ImGui::GetIO().AddFocusEvent(false);
    f.Settle(draw);
    Require(!result.open, "Host focus loss closes Popover");
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
}
void Nested()
{
    Fixture f;
    Rect reference, innerRef, action, parentAction;
    PopoverResult outer, inner;
    int count = 0;
    const auto draw = [&] {
        outer = Popover(*f.ui, "outer",
                        {.reference =
                             [&] {
                                 const bool clicked = Button(*f.ui, "open", "Open", 120);
                                 reference = LastRect();
                                 return clicked;
                             },
                         .content =
                             [&](PopoverContext &parent) {
                                 inner = Popover(
                                     *f.ui, "inner",
                                     {.reference =
                                          [&] {
                                              const bool clicked = Button(*f.ui, "open", "Open child", 150);
                                              innerRef = LastRect();
                                              return clicked;
                                          },
                                      .content =
                                          [&](PopoverContext &child) {
                                              if (Button(*f.ui, "action", "Count", child.ContentWidth()))
                                                  ++count;
                                              action = LastRect();
                                          }},
                                     {.side = PopoverSide::Right, .width = 220});
                                 Button(*f.ui, "other", "Parent control", parent.ContentWidth());
                                 parentAction = LastRect();
                             }},
                        {.width = 260});
    };
    f.Settle(draw);
    f.Click(reference.Center(), draw);
    f.Click(innerRef.Center(), draw);
    Require(outer.open && inner.open, "Nested popup opens above parent");
    f.Click(action.Center(), draw);
    Require(count == 1 && outer.open && inner.open, "Child interaction keeps ancestor open");
    f.Key(ImGuiKey_Escape, draw);
    Require(outer.open && !inner.open, "Escape closes topmost popup only");
    f.Click(innerRef.Center(), draw);
    f.Click(parentAction.Center(), draw);
    Require(outer.open && !inner.open, "Clicking parent closes child only");
    f.Key(ImGuiKey_Escape, draw);
    Require(!outer.open, "Escape can then close parent");
}
void Placement()
{
    Fixture f;
    Rect reference;
    ImVec2 position{}, size{}, at{500, 350};
    bool activate = false;
    PopoverOptions options{.width = 260};
    const auto draw = [&] {
        ImGui::SetCursorScreenPos(at);
        Popover(*f.ui, "placement",
                {.reference =
                     [&] {
                         Button(*f.ui, "open", "Open", 100);
                         reference = LastRect();
                         return std::exchange(activate, false);
                     },
                 .content =
                     [&](PopoverContext &content) {
                         position = ImGui::GetWindowPos();
                         size = ImGui::GetWindowSize();
                         Require(
                             Near(content.ContentWidth(), f.ui->Scale().Lu(ImGui::GetContentRegionAvail().x)),
                             "Content width uses LU");
                         Text("Natural content");
                         Button(*f.ui, "action", "Action", content.ContentWidth());
                     }},
                options);
    };
    f.Settle(draw);
    activate = true;
    f.Settle(draw);
    for (auto side : {PopoverSide::Top, PopoverSide::Right, PopoverSide::Bottom, PopoverSide::Left})
        for (auto align : {PopoverAlignment::Start, PopoverAlignment::Center, PopoverAlignment::End})
        {
            options.side = side;
            options.alignment = align;
            f.Settle(draw);
            const bool horizontal = side == PopoverSide::Left || side == PopoverSide::Right;
            const float start = horizontal ? reference.min.y : reference.min.x;
            const float end = horizontal ? reference.max.y : reference.max.x;
            const float extent = horizontal ? size.y : size.x;
            const float expected = align == PopoverAlignment::Start ? start
                                   : align == PopoverAlignment::End ? end - extent
                                                                    : (start + end - extent) / 2;
            Require(Near(horizontal ? position.y : position.x, expected), "Alignment follows reference");
            const float primary = side == PopoverSide::Top      ? reference.min.y - 8 - size.y
                                  : side == PopoverSide::Bottom ? reference.max.y + 8
                                  : side == PopoverSide::Left   ? reference.min.x - 8 - size.x
                                                                : reference.max.x + 8;
            Require(Near(horizontal ? position.x : position.y, primary), "All four sides follow reference");
        }
    options.side = PopoverSide::Bottom;
    options.alignment = PopoverAlignment::Start;
    at = {1180, 840};
    f.Settle(draw);
    Require(position.y + size.y <= reference.min.y - 7 && position.x + size.x <= 1273,
            "Collision flips and constrains to viewport");
    at = {500, 350};
    f.Settle(draw);
    const float initialHeight = size.y;
    for (float dpi : {96.f, 144.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle(draw, 5);
        Require(Near(size.x, f.ui->Scale().Px(260)) &&
                    Near(position.y, reference.max.y + f.ui->Scale().Px(8)),
                "DPI round trip scales width and gap once");
    }
    Require(Near(size.y, initialHeight), "Natural height recovers after DPI round trip");
    at.x += 40;
    f.Frame(draw);
    Require(Near(position.x, reference.min.x), "Anchor movement follows in same frame");
}
void Composition()
{
    Fixture f;
    bool activate = true, throwContent = false, clipCard = false;
    ColorRgba color{0.4f, 0.6f, 0.8f, 0.75f};
    Rect sv;
    float scroll = 0;
    PopoverResult result;
    const auto draw = [&] {
        const auto padding = ImGui::GetStyle().WindowPadding;
        const auto rounding = ImGui::GetStyle().PopupRounding;
        if (clipCard)
            ImGui::SetCursorPosY(2000);
        Card(*f.ui, "small-card", {220, 90}, CardSlots{.body = [&] {
            result = Popover(*f.ui, "picker",
                             {.reference =
                                  [&] {
                                      Button(*f.ui, "open", "Color", 100);
                                      return std::exchange(activate, false);
                                  },
                              .content =
                                  [&](PopoverContext &content) {
                                      if (throwContent)
                                          throw std::runtime_error("content exception");
                                      const auto start = ImGui::GetCursorScreenPos();
                                      ColorPicker(*f.ui, "color", color, content.ContentWidth());
                                      sv = {start, {start.x + 180, start.y + 180}};
                                      scroll = ImGui::GetScrollY();
                                  }},
                             {.width = 324, .maxHeight = 650});
        }});
        Require(Near(padding.x, ImGui::GetStyle().WindowPadding.x) &&
                    Near(padding.y, ImGui::GetStyle().WindowPadding.y) &&
                    Near(rounding, ImGui::GetStyle().PopupRounding),
                "Styles restore after Popover");
    };
    f.Settle(draw, 5);
    Require(result.open && sv.max.y > 110, "Color panel escapes Card clipping");
    const auto original = color;
    f.Click(sv.Center(), draw);
    Require(color != original && result.open && scroll == 0, "Popup color input works without scrolling");
    throwContent = true;
    f.Frame([&] {
        bool caught = false;
        try
        {
            draw();
        }
        catch (const std::runtime_error &)
        {
            caught = true;
        }
        Require(caught, "Content exception reaches caller after RAII cleanup");
        Button(*f.ui, "recovery", "Still balanced");
    });
    throwContent = false;
    f.Settle(draw);
    Require(result.open, "Popover resumes after exception");
    clipCard = true;
    f.Settle(draw);
    // A clipped Card no longer executes its slots, so the old return value is not a live observer.
    Require(!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
            "A fully skipped Card cleans up its omitted Popover at EndFrame");
    clipCard = false;
    f.Settle(draw);
    Require(!result.open, "Returning a clipped Card does not reopen its old Popover");
}
void Isolation()
{
    Fixture f;
    bool a = true, b = false;
    PopoverResult first, second;
    int aContents = 0, bContents = 0;
    const auto draw = [&] {
        const auto one = [&](Context &ui, bool &activate, int &contents) {
            return Popover(ui, "same",
                           {.reference =
                                [&] {
                                    ImGui::Dummy({100, 30});
                                    return std::exchange(activate, false);
                                },
                            .content =
                                [&](PopoverContext &) {
                                    ++contents;
                                    Text("Content");
                                }});
        };
        first = one(*f.ui, a, aContents);
        second = one(*f.other, b, bContents);
    };
    f.Settle(draw);
    Require(first.open && !second.open && aContents > 0 && bContents == 0, "Context isolates repeated IDs");
    b = true;
    f.Settle(draw);
    Require(!first.open && second.open && bContents > 0, "Owners keep native same-level popup policy");
    f.other.reset();
    f.Frame([] {});
    Require(!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
            "Destroying owner closes its popup");
    f.Frame([&] {
        int references = 0;
        for (float width : {0.f, -1.f, std::numeric_limits<float>::infinity()})
        {
            bool rejected = false;
            try
            {
                Popover(*f.ui, "invalid",
                        {.reference =
                             [&] {
                                 ++references;
                                 return false;
                             },
                         .content = [](PopoverContext &) {}},
                        {.width = width});
            }
            catch (const std::invalid_argument &)
            {
                rejected = true;
            }
            Require(rejected && references == 0, "Invalid options rejected before executing slots");
        }
        Popover(*f.ui, "plain",
                {.reference =
                     [&] {
                         ImGui::Dummy({100, 30});
                         return true;
                     },
                 .content =
                     [&](PopoverContext &) {
                         Require(ImGui::GetWindowDrawList()->VtxBuffer.Size == 0,
                                 "Unstyled float has no native or product surface vertices");
                     }},
                {.padding = 0, .surface = false});
    });
}
void OverflowAndHostOwnership()
{
    Fixture f;
    using namespace meldra::containers;
    meldra::containers::Placement placement{{100, 100}, true, {700, 650}};
    Rect reference, slider;
    ImVec2 popupPos{}, popupSize{};
    float value = 0.2f, scroll = 0;
    bool activate = true;
    PopoverResult result;
    const auto draw = [&] {
        WindowContainer menu(violet_ui::detail::UiAccess::Containers(*f.ui), "movable-menu", placement,
                             {.preferred = {700, 650}, .movable = true, .resizable = true},
                             Surface::FromDisplay({96, {1280, 900}, {1280, 900}}, {}));
        result = Popover(*f.ui, "scrolling",
                         {.reference =
                              [&] {
                                  const bool clicked = Button(*f.ui, "open", "Open", 100);
                                  reference = LastRect();
                                  return clicked || std::exchange(activate, false);
                              },
                          .content =
                              [&](PopoverContext &content) {
                                  popupPos = ImGui::GetWindowPos();
                                  popupSize = ImGui::GetWindowSize();
                                  Slider(*f.ui, "value", value, 0, 1, content.ContentWidth());
                                  slider = LastRect();
                                  for (int i = 0; i < 18; ++i)
                                      Text("Scrollable custom content");
                                  scroll = ImGui::GetScrollY();
                              }},
                         {.width = 260, .maxHeight = 140});
    };
    f.Settle(draw, 5);
    Require(result.open && popupSize.y <= 141, "Floating content respects maxHeight");
    const auto before = placement.position;
    f.Move(slider.Center(), draw);
    f.Mouse(true, draw);
    f.Move({slider.max.x + 40, slider.Center().y}, draw);
    f.Mouse(false, draw);
    Require(value > 0.9f && Near(placement.position.x, before.x) && Near(placement.position.y, before.y),
            "Dragging popup control never drags underlying movable menu");
    f.Move({popupPos.x + 40, popupPos.y + 100}, draw);
    ImGui::GetIO().AddMouseWheelEvent(0, -3);
    f.Settle(draw, 6);
    Require(scroll > 0 && Near(placement.position.y, before.y), "Overflow scrolls only popup content");
    placement.position.x += 60;
    f.Frame(draw);
    Require(Near(popupPos.x, reference.min.x), "Popup follows external menu placement immediately");
    f.Key(ImGuiKey_Escape, draw);
    Require(!result.open, "Overflow popup closes normally");
    // A caller popup is outside our runtime's ownership, even if a former product popup was submitted.
    f.Frame([&] {
        ImGui::OpenPopup("host-popup");
        if (ImGui::BeginPopup("host-popup"))
        {
            Text("Host owned");
            ImGui::EndPopup();
        }
    });
    f.ui.reset();
    Require(ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
            "Product destruction leaves unrelated host popup open");
    f.ui = std::make_unique<Context>(*f.nativeRuntime);
    f.Frame([] {});
}
} // namespace
int main()
{
    try
    {
        Lifecycle();
        Nested();
        Placement();
        Composition();
        Isolation();
        OverflowAndHostOwnership();
        std::cout << "Popover input, positioning, composition and lifecycle passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
