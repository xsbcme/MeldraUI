#include "state/ContextState.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <meldra/overlays/OverlayContainer.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <violet_ui/Menu.h>
#include <violet_ui/Style.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/ConfirmDialog.h>
#include <violet_ui/components/Dialog.h>
#include <violet_ui/components/Popover.h>
namespace
{
using namespace violet_ui;
using meldra::geometry::Rect;
void Require(bool ok, const char *s)
{
    if (!ok)
        throw std::runtime_error(s);
}
bool Near(float a, float b)
{
    return std::abs(a - b) < 1.1f;
}
ImVec2 Center(Rect r)
{
    return {r.x + r.width / 2, r.y + r.height / 2};
}
Rect Last()
{
    auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    return {a.x, a.y, b.x - a.x, b.y - a.y};
}
struct Fixture
{
    std::unique_ptr<meldra::Runtime> nativeRuntime;
    std::unique_ptr<Context> ui;
    MenuState menu;
    float dpi = 96;
    Fixture()
    {
        ImGui::CreateContext();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.DisplaySize = {1400, 1000};
        io.DeltaTime = 1.f / 60;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigInputTrickleEventQueue = false;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*nativeRuntime);
    }
    ~Fixture()
    {
        ui.reset();
        nativeRuntime.reset();
        ImGui::DestroyContext();
    }
    void Frame(const std::function<void()> &overlays = {}, const std::function<void()> &page = {})
    {
        ImGui::NewFrame();
        constexpr Page pages[]{{"test", "Test", "Test"}};
        DrawMenu(
            *ui, "OverlayTestMenu", pages, menu, {dpi, {1400, 1000}, {1400, 1000}},
            [&](Context &, int) {
                if (page)
                    page();
            },
            {},
            [&](Context &) {
                if (overlays)
                    overlays();
            });
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int n = 3)
    {
        for (int i = 0; i < n; ++i)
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
};
void Messages()
{
    Fixture f;
    Context other(*f.nativeRuntime);
    const auto id = f.ui->Messages().Success(std::string("owned text"), {.duration = .1f});
    Require(f.ui->Messages().Contains(id) && other.Messages().Count() == 0,
            "Messages belong to an instance and copy their text");
    f.Frame();
    Require(f.ui->Messages().Contains(id), "Message lives after its first visible frame");
    for (int i = 0; i < 12; ++i)
        f.Frame();
    Require(!f.ui->Messages().Contains(id), "Visible messages expire automatically");
    auto one = f.ui->Messages().Info("same", {.duration = 0, .showClose = true, .grouping = true});
    auto two = f.ui->Messages().Info("same", {.duration = 0, .grouping = true});
    Require(one == two && f.ui->Messages().Count() == 1, "Grouping reuses one message identity");
    auto warning = f.ui->Messages().Warning("same", {.duration = 0, .grouping = true});
    Require(warning != one, "Grouping also considers message type");
    f.Frame();
    for (int i = 0; i < 10; ++i)
        f.Frame();
    Require(f.ui->Messages().Contains(one), "duration=0 remains visible");
    Require(f.ui->Messages().Close(one) && !f.ui->Messages().Close(one),
            "Close handle is precise and idempotent");
    bool rejected = false;
    try
    {
        f.ui->Messages().Error("invalid", {.duration = std::numeric_limits<float>::quiet_NaN()});
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected && f.ui->Messages().Count() == 1, "Invalid duration does not mutate the queue");
    f.ui->Messages().CloseAll();
    auto hover = f.ui->Messages().Info("hover", {.duration = .05f});
    ImGui::GetIO().AddMousePosEvent(700, 210);
    f.Frame();
    const auto boundsOrigin = f.menu.placement.position;
    const float x = boundsOrigin.x + f.menu.placement.size.width / 2;
    const float y = boundsOrigin.y + 30;
    ImGui::GetIO().AddMousePosEvent(x, y);
    for (int i = 0; i < 12; ++i)
        f.Frame();
    Require(f.ui->Messages().Contains(hover), "Hover pauses the visible timer");
    ImGui::GetIO().AddMousePosEvent(0, 0);
    for (int i = 0; i < 8; ++i)
        f.Frame();
    Require(!f.ui->Messages().Contains(hover), "Timer resumes after hover leaves");
    const auto closable = f.ui->Messages().Info("closable", {.duration = 0, .showClose = true});
    f.Frame();
    const auto closeAt = ImVec2{f.menu.placement.position.x + f.menu.placement.size.width / 2 + 155,
                                f.menu.placement.position.y + 43};
    f.Click(closeAt, {});
    Require(!f.ui->Messages().Contains(closable), "Message close button removes its own API handle");
    ImGui::GetIO().AddMousePosEvent(0, 0);
    const auto longMessage = f.ui->Messages().Info(std::string(8000, 'w'), {.duration = .03f});
    for (int i = 0; i < 8; ++i)
        f.Frame();
    Require(!f.ui->Messages().Contains(longMessage),
            "Oversized text is clipped to the menu instead of blocking the queue forever");
}
void MessageLimit()
{
    Fixture f;
    Context other(*f.nativeRuntime);
    auto &messages = f.ui->Messages();
    const auto independent = other.Messages().Info("independent", {.duration = 0});
    const auto oldest = messages.Info("oldest", {.duration = 0, .grouping = true});
    const auto second = messages.Success("second", {.duration = 0});
    const auto third = messages.Warning("third", {.duration = 0});
    Require(messages.Count() == 3 && messages.Contains(oldest) && messages.Contains(second) &&
                messages.Contains(third),
            "Three distinct messages coexist at the limit");
    f.Frame();
    const auto grouped = messages.Info("oldest", {.duration = 0, .grouping = true});
    Require(grouped == oldest && messages.Count() == 3 && messages.Contains(second) &&
                messages.Contains(third),
            "Grouping at capacity updates in place without evicting another message");
    bool rejected = false;
    try
    {
        messages.Error("invalid", {.duration = -1});
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected && messages.Count() == 3 && messages.Contains(oldest),
            "Rejected input at capacity does not evict a valid message");
    const auto newest = messages.Error("newest", {.duration = 0});
    Require(messages.Count() == 3 && !messages.Contains(oldest) && messages.Contains(second) &&
                messages.Contains(third) && messages.Contains(newest),
            "Fourth message immediately evicts the oldest persistent entry, even after grouping");
    Require(!messages.Close(oldest) && messages.Contains(newest),
            "A stale evicted handle cannot close its replacement");
    Require(other.Messages().Count() == 1 && other.Messages().Contains(independent),
            "Eviction only affects the owning product instance");
    f.Frame();
    messages.CloseAll();
    std::vector<MessageId> burst;
    for (int i = 0; i < 70; ++i)
    {
        burst.push_back(messages.Info("burst", {.duration = .03f}));
        Require(messages.Count() <= 3, "Burst submissions never accumulate an undisplayed backlog");
    }
    for (std::size_t i = 0; i < burst.size(); ++i)
        Require(messages.Contains(burst[i]) == (i >= burst.size() - 3),
                "Only the latest three entries survive a burst before drawing");
    ImGui::GetIO().AddMousePosEvent(0, 0);
    for (int i = 0; i < 8; ++i)
        f.Frame();
    Require(messages.Count() == 0, "All three surviving entries expire without old messages reappearing");
}
void Dialogs()
{
    Fixture f;
    DialogState state;
    DialogOptions options{.width = 440, .height = 300};
    Rect bounds, window, button, close;
    int contents = 0, headers = 0, footers = 0, hits = 0;
    bool submit = true;
    const auto draw = [&] {
        bounds = f.ui->MenuBounds();
        if (!submit)
            return;
        int before = contents;
        Dialog(*f.ui, "dialog", "Title", state,
               {.header =
                    [&](DialogContext &) {
                        ++headers;
                        const auto p = ImGui::GetWindowPos();
                        const auto size = state.placement.size;
                        window = {p.x - options.padding, p.y - options.padding, size.width, size.height};
                        Text(*f.ui, "Header");
                    },
                .content =
                    [&](DialogContext &c) {
                        ++contents;
                        if (Button(*f.ui, "action", "Action", 100))
                            ++hits;
                        button = Last();
                        for (int i = 0; i < 15; ++i)
                            Text(*f.ui, "Scrollable content");
                        (void)c;
                    },
                .footer =
                    [&](DialogContext &c) {
                        ++footers;
                        if (Button(*f.ui, "close", "Close", 100))
                            c.Close();
                        close = Last();
                    }},
               options);
        Require(contents <= before + 1, "Dialog content is submitted once");
        const auto p = state.placement.position;
        const auto size = state.placement.size;
        window = {bounds.x + p.x * f.ui->Scale().Factor(), bounds.y + p.y * f.ui->Scale().Factor(),
                  size.width * f.ui->Scale().Factor(), size.height * f.ui->Scale().Factor()};
    };
    f.Settle(draw);
    Require(contents == 0, "Closed dialog invokes no slots");
    state.open = true;
    f.Settle(draw);
    Require(state.open && contents > 0 && headers == contents && footers == contents,
            "Open dialog composes header/body/footer exactly once");
    Require(Near(window.x + (window.width / 2), bounds.x + bounds.width / 2) &&
                Near(window.y + window.height / 2, bounds.y + bounds.height / 2),
            "Dialog initially centers in its owning menu, both axes");
    const auto beforeControl = window;
    f.Click(Center(button), draw);
    Require(hits == 1 && state.open && Near(window.x, beforeControl.x) && Near(window.y, beforeControl.y),
            "Body controls own their input without moving the dialog");
    auto start = ImVec2{window.x + window.width / 2, window.y + 10};
    f.Move(start, draw);
    f.Mouse(true, draw);
    f.Move({start.x + 80, start.y + 50}, draw);
    f.Frame(draw);
    f.Mouse(false, draw);
    f.Settle(draw);
    Require(window.x > bounds.x + (bounds.width - window.width) / 2 + 30,
            "Empty container area drags the whole dialog");
    const auto retained = window;
    const int beforeFocusLoss = contents;
    ImGui::GetIO().AddFocusEvent(false);
    f.Settle(draw, 4);
    Require(state.open && contents == beforeFocusLoss + 4 && Near(window.x, retained.x) &&
                Near(window.y, retained.y),
            "Application focus loss preserves modal content and dragged position across frames");
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    Require(state.open && Near(window.x, retained.x) && Near(window.y, retained.y),
            "Restoring application focus keeps the same dialog without reopening or recentering");
    start = {window.x + window.width / 2, window.y + 10};
    f.Move(start, draw);
    f.Mouse(true, draw);
    f.Move({start.x + 20, start.y + 10}, draw);
    f.Frame(draw);
    const auto beforeCancel = window;
    ImGui::GetIO().AddFocusEvent(false);
    f.Settle(draw);
    ImGui::GetIO().AddFocusEvent(true);
    f.Frame(draw);
    f.Move({start.x + 120, start.y + 90}, draw);
    f.Mouse(false, draw);
    f.Settle(draw);
    Require(state.open && Near(window.x, beforeCancel.x) && Near(window.y, beforeCancel.y),
            "Losing focus during a drag cancels movement without dismissing the dialog");
    const auto footerBefore = close;
    ImGui::GetIO().AddMousePosEvent(button.x + 20, button.y + 80);
    ImGui::GetIO().AddMouseWheelEvent(0, -5);
    f.Settle(draw);
    Require(Near(close.y, footerBefore.y), "Footer remains fixed when body scrolls");
    start = {window.x + window.width / 2, window.y + 10};
    f.Move(start, draw);
    f.Mouse(true, draw);
    f.Move({3000, 3000}, draw);
    f.Frame(draw);
    f.Mouse(false, draw);
    f.Settle(draw);
    Require(window.x >= bounds.x - 1 && window.y >= bounds.y - 1 &&
                window.x + window.width <= bounds.x + bounds.width + 1 &&
                window.y + window.height <= bounds.y + bounds.height + 1,
            "Dragging is constrained to menu bounds");
    f.Click(Center(close), draw);
    Require(!state.open, "Footer can close this dialog");
    state.open = true;
    f.Settle(draw);
    Require(Near(window.y + window.height / 2, bounds.y + bounds.height / 2),
            "Reopening centers again instead of retaining an old drag offset");
    options.movable = false;
    const auto original = window;
    start = {window.x + window.width / 2, window.y + 10};
    f.Move(start, draw);
    f.Mouse(true, draw);
    f.Move({start.x + 80, start.y + 50}, draw);
    f.Mouse(false, draw);
    f.Settle(draw);
    Require(Near(original.x, window.x) && Near(original.y, window.y),
            "movable=false prevents background movement");
    f.Key(ImGuiKey_Escape, draw);
    Require(!state.open, "Escape closes the active dialog");
    state.open = true;
    options.closeOnEscape = false;
    f.Settle(draw);
    f.Key(ImGuiKey_Escape, draw);
    Require(state.open, "Escape policy can be disabled independently");
    f.dpi = 144;
    f.Settle(draw);
    Require(window.x >= bounds.x - 1 && window.x + window.width <= bounds.x + bounds.width + 1,
            "DPI change retains menu-bound geometry");
    f.dpi = 96;
    f.Settle(draw);
    Require(Near(window.width, 440), "DPI round trip restores logical dimensions");
    submit = false;
    f.Frame(draw);
    submit = true;
    f.Frame(draw);
    Require(!state.open, "Omitted dialog closes without silently reopening on return");
    state.open = true;
    f.Settle(draw);
    f.Click({bounds.x + 10, bounds.y + 10}, draw);
    Require(state.open, "Outside clicks do not dismiss modal dialog");
    state.open = false;
    f.Settle(draw);
}
void NestedAndExceptions()
{
    Fixture f;
    DialogState parent{.open = true}, child;
    bool makeChild = false, throwContent = false;
    int childCalls = 0;
    const auto draw = [&] {
        Dialog(*f.ui, "parent", "Parent", parent, {.content = [&](DialogContext &) {
            Text(*f.ui, "parent");
            if (makeChild)
                child.open = true;
            Dialog(*f.ui, "child", "Child", child,
                   {.content =
                        [&](DialogContext &) {
                            ++childCalls;
                            Text(*f.ui, "child");
                        }},
                   {.width = 240, .height = 180});
            if (throwContent)
                throw std::runtime_error("slot failure");
        }});
    };
    f.Settle(draw);
    makeChild = true;
    f.Frame(draw);
    makeChild = false;
    f.Settle(draw);
    Require(child.open && parent.open && childCalls > 0, "Nested dialogs share native popup ordering");
    ImGui::GetIO().AddFocusEvent(false);
    f.Settle(draw);
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    Require(child.open && parent.open, "Focus loss preserves the nested modal stack");
    f.Key(ImGuiKey_Escape, draw);
    Require(!child.open && parent.open, "Escape closes only the topmost dialog");
    throwContent = true;
    ImGui::NewFrame();
    bool caught = false;
    try
    {
        constexpr Page pages[]{{"test", "Test", "Test"}};
        DrawMenu(
            *f.ui, "OverlayTestMenu", pages, f.menu, {96, {1400, 1000}, {1400, 1000}}, [](Context &, int) {},
            {}, [&](Context &) { draw(); });
    }
    catch (const std::runtime_error &)
    {
        caught = true;
    }
    Require(caught && !f.ui->HasMenuSurface(), "Exception restores the menu surface scope");
    ImGui::Render();
    throwContent = false;
    f.Settle(draw);
    parent.open = false;
    f.Settle(draw);
}
void FlexDialogAndActions()
{
    Fixture f;
    DialogState state{.open = true};
    DialogOptions options{.width = 440, .height = 300};
    Rect body, footer;
    float maximum = 0, offset = 0;
    bool longContent = false;
    int calls = 0;
    meldra::layout::Size wide, narrow;
    const auto draw = [&] {
        wide = MeasureDialogActions(*f.ui, 400);
        narrow = MeasureDialogActions(*f.ui, 150);
        Dialog(*f.ui, "flex", "Flex", state,
               {.content =
                    [&](DialogContext &) {
                        ++calls;
                        const auto p = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
                        body = {p.x, p.y, size.x, size.y};
                        maximum = ImGui::GetScrollMaxY();
                        offset = ImGui::GetScrollY();
                        for (int i = 0; i < (longContent ? 40 : 1); ++i)
                            Text(*f.ui, "Content row");
                    },
                .footer =
                    [&](DialogContext &) {
                        const auto p = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
                        footer = {p.x, p.y, size.x, size.y};
                        DialogActions(*f.ui, "actions");
                    }},
               options);
    };
    f.Settle(draw);
    Require(calls == 3 && maximum == 0, "Short body has no phantom overflow and executes once per frame");
    Require(narrow.height > wide.height, "Action measurement wraps readable buttons at narrow widths");
    const auto fixed = footer;
    const auto shortBody = body;
    longContent = true;
    f.Settle(draw);
    Require(maximum > 0 && Near(body.height, shortBody.height) && Near(footer.y, fixed.y),
            "Content overflow stays in the flex body; it never moves the footer");
    f.Move(Center(body), draw);
    ImGui::GetIO().AddMouseWheelEvent(0, -4);
    f.Settle(draw);
    Require(offset > 0 && Near(footer.y, fixed.y), "Wheel scrolls body independently of fixed actions");
    options.height += 80;
    f.Settle(draw);
    Require(Near(body.height, shortBody.height + 80), "Body consumes all additional flex height");
    options.height = 64;
    const int before = calls;
    f.Settle(draw);
    Require(calls == before, "Collapsed flex body is not interpreted as a native fill-size child");
    state.open = false;
    f.Frame(draw);
}
void ConfirmationResults()
{
    Fixture f;
    DialogState state;
    ConfirmDialogOptions options{
        .dialog = {.width = 400, .height = 224, .padding = 16, .headerHeight = 40, .footerHeight = 40}};
    std::vector<DialogResult> results;
    Rect window;
    float actionHeight = 0, buttonHeight = 0;
    const auto draw = [&] {
        buttonHeight = MeasureButton(*f.ui, options.actions.confirmText).preferred.height;
        actionHeight = MeasureDialogActions(*f.ui, options.dialog.width - 32, options.actions).height;
        const auto result =
            ConfirmDialog(*f.ui, "confirmation", "Confirm", "Apply these changes?", state, options);
        if (result != DialogResult::None)
            results.push_back(result);
        const auto bounds = f.ui->MenuBounds();
        const auto &p = state.placement;
        const float scale = f.ui->Scale().Factor();
        window = {bounds.x + p.position.x * scale, bounds.y + p.position.y * scale, p.size.width * scale,
                  p.size.height * scale};
    };
    f.Settle(draw);
    Require(results.empty(), "Closed confirmation produces no action");
    const auto open = [&] {
        state.open = true;
        f.Settle(draw);
    };
    const auto confirmPoint = [&] {
        const float scale = f.ui->Scale().Factor();
        return ImVec2{window.x + window.width - 66 * scale, window.y + window.height - 36 * scale};
    };
    open();
    ImGui::GetIO().AddFocusEvent(false);
    f.Settle(draw);
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    Require(state.open && results.empty(), "Focus loss does not dismiss or cancel a confirmation");
    f.Click(confirmPoint(), draw);
    Require(!state.open && results.size() == 1 && results.back() == DialogResult::Confirmed,
            "Primary action emits Confirmed once and closes");
    open();
    auto cancel = confirmPoint();
    cancel.x -= 106;
    f.Click(cancel, draw);
    Require(!state.open && results.size() == 2 && results.back() == DialogResult::Cancelled,
            "Cancel is distinct from confirming and emits only once");
    open();
    f.Click({window.x + window.width - 29, window.y + 36}, draw);
    Require(!state.open && results.size() == 3 && results.back() == DialogResult::Dismissed,
            "Close icon dismisses without confirming or cancelling");
    open();
    f.Key(ImGuiKey_Escape, draw);
    Require(!state.open && results.size() == 4 && results.back() == DialogResult::Dismissed,
            "Escape uses the dismiss result, independent of explicit Cancel");
    f.dpi = 144;
    open();
    f.Click(confirmPoint(), draw);
    Require(!state.open && results.size() == 5 && results.back() == DialogResult::Confirmed,
            "Confirmation button uses the same system DPI as its container");
    f.dpi = 96;
    options.dialog.width = 170;
    options.dialog.footerHeight = -1;
    open();
    Require(Near(actionHeight, 2 * buttonHeight + f.ui->GetTheme().spacing.xs) && state.open,
            "Narrow confirmation allocates both wrapped action rows");
    f.Click({window.x + window.width - 66, window.y + window.height - 16 - buttonHeight / 2}, draw);
    Require(!state.open && results.size() == 6 && results.back() == DialogResult::Confirmed,
            "Wrapped confirmation actions remain reachable in the measured fixed footer");
    f.Settle(draw);
    Require(results.size() == 6, "Closed confirmation never repeats its previous result");
}
void UnstyledContainer()
{
    Fixture f;
    bool open = true;
    meldra::containers::Placement placement;
    const auto draw = [&] {
        meldra::overlays::DialogContainer c(violet_ui::detail::UiAccess::Dialogs(*f.ui), "unstyled", open,
                                              placement, f.ui->MenuBounds(), f.ui->Scale(),
                                              {{320, 200}, true, true});
        if (c)
            Require(ImGui::GetWindowDrawList()->VtxBuffer.Size == 0,
                    "Shared dialog emits no surface, mask or decoration vertices");
    };
    f.Settle(draw);
    open = false;
    f.Frame(draw);
}
void OverlayOrdering()
{
    Fixture f;
    constexpr ImU32 ownerColor = IM_COL32(11, 31, 91, 255), childColor = IM_COL32(12, 32, 92, 255),
                    overlayColor = IM_COL32(13, 33, 93, 255), otherColor = IM_COL32(14, 34, 94, 255);
    const auto marker = [](ImU32 color) {
        auto p = ImGui::GetWindowPos();
        ImGui::GetWindowDrawList()->AddRectFilled({p.x + 5, p.y + 5}, {p.x + 15, p.y + 15}, color);
    };
    const auto order = [](ImU32 color) {
        auto *data = ImGui::GetDrawData();
        for (int i = 0; i < data->CmdListsCount; ++i)
            for (const auto &vertex : data->CmdLists[i]->VtxBuffer)
                if (vertex.col == color)
                    return i;
        return -1;
    };
    for (int frame = 0; frame < 5; ++frame)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({50, 50});
        ImGui::SetNextWindowSize({600, 500});
        ImGui::Begin("LayerOwner", nullptr, ImGuiWindowFlags_NoSavedSettings);
        if (frame == 2)
            ImGui::SetWindowFocus();
        marker(ownerColor);
        ImGui::BeginChild("child", {300, 300});
        marker(childColor);
        ImGui::EndChild();
        {
            meldra::overlays::OverlayContainer overlay("LayerOverlay", {100, 100, 200, 70}, true);
            marker(overlayColor);
        }
        ImGui::End();
        ImGui::SetNextWindowPos({700, 50});
        ImGui::SetNextWindowSize({300, 500});
        ImGui::Begin("LayerExternal", nullptr, ImGuiWindowFlags_NoSavedSettings);
        if (frame == 0 || frame == 3)
            ImGui::SetWindowFocus();
        marker(otherColor);
        ImGui::End();
        ImGui::Render();
        Require(order(overlayColor) > order(ownerColor) && order(overlayColor) > order(childColor),
                "Overlay remains above its root and descendants after the root receives focus");
        if (frame == 1 || frame == 4)
            Require(order(otherColor) > order(overlayColor),
                    "Unrelated windows above the owner remain above the overlay");
    }
}
} // namespace
int main()
{
    try
    {
        Messages();
        MessageLimit();
        Dialogs();
        NestedAndExceptions();
        FlexDialogAndActions();
        ConfirmationResults();
        UnstyledContainer();
        OverlayOrdering();
        std::cout << "Overlay checks passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
