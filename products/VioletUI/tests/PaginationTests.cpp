#include "components/detail/PaginationModel.h"
#include "detail/PopupSurface.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <meldra/engine/NativeAccess.h>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <violet_ui/Style.h>
#include <violet_ui/components/Pagination.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/InputNumber.h>
namespace
{
using namespace violet_ui;
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
void Reject(const std::function<void()> &call)
{
    bool rejected = false;
    try
    {
        call();
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }
    Require(rejected, "Invalid pagination configuration must be rejected");
}
bool Near(float a, float b)
{
    return std::abs(a - b) <= 1.1f;
}
struct Fixture
{
    std::unique_ptr<meldra::Runtime> nativeRuntime;
    std::unique_ptr<Context> ui, other;
    float dpi = 96;
    Fixture()
    {
        ImGui::CreateContext();
        nativeRuntime = meldra::engine::BorrowContext(ImGui::GetCurrentContext());
        auto &io = ImGui::GetIO();
        io.DisplaySize = {1600, 1200};
        io.DeltaTime = 1.f / 60;
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigInputTrickleEventQueue = false;
        io.Fonts->AddFontDefault();
        ui = std::make_unique<Context>(*nativeRuntime);
        // Several interaction fixtures below use coordinates for 30-LU controls.
        auto theme = ui->GetTheme();
        theme.components.button.height = 30.f;
        ui->SetTheme(theme);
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
            StyleScope style(*ui, {dpi, {1600, 1200}, {1600, 1200}});
            ImGui::SetNextWindowPos({20, 20});
            ImGui::SetNextWindowSize({1400, 1100});
            ImGui::Begin("PaginationTests", nullptr,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoTitleBar);
            draw();
            ImGui::End();
        }
        ImGui::Render();
    }
    void Settle(const std::function<void()> &draw, int frames = 3)
    {
        for (int i = 0; i < frames; ++i)
            Frame(draw);
    }
    void Click(ImVec2 p, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddMousePosEvent(p.x, p.y);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        Frame(draw);
        Settle(draw);
    }
    void Key(ImGuiKey key, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame(draw);
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame(draw);
    }
    void ReplaceText(const char *text, const std::function<void()> &draw)
    {
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
        Key(ImGuiKey_A, draw);
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
        Frame(draw);
        ImGui::GetIO().AddInputCharactersUTF8(text);
        Frame(draw);
    }
};
void Model()
{
    const auto empty = GetPaginationInfo(0, {-20, 10});
    Require(empty.pageCount == 1 && empty.currentPage == 1 && empty.firstItem == 0 && empty.lastItem == 0,
            "Empty data uses an inert first page and an empty item range");
    const auto tail = GetPaginationInfo(95, {99, 10});
    Require(tail.pageCount == 10 && tail.currentPage == 10 && tail.firstItem == 91 && tail.lastItem == 95,
            "Ceiling division and clamped last-page range are exact");
    constexpr int maximum = std::numeric_limits<int>::max();
    for (int size : {1, 2, 10, maximum})
    {
        const auto info = GetPaginationInfo(maximum, {maximum, size});
        Require(info.lastItem == maximum && info.firstItem > 0 && info.firstItem <= info.lastItem,
                "Page count and final item range do not overflow at INT_MAX");
    }
    Reject([] { GetPaginationInfo(-1, {}); });
    Reject([] { GetPaginationInfo(10, {1, 0}); });
    for (int count = 1; count <= 180; ++count)
        for (int page = 1; page <= count; ++page)
            for (int slots : {5, 7, 9, 21})
            {
                const auto items = detail::BuildPager(page, count, slots);
                Require(items.size() <= static_cast<std::size_t>(slots) && items.front().page == 1 &&
                            items.back().page == count,
                        "Page window is bounded and keeps both endpoints");
                int previous = 0, selected = 0;
                for (const auto &item : items)
                {
                    Require(item.page >= 1 && item.page <= count, "Every page and quick jump is in range");
                    if (item.kind == detail::PagerKind::Page)
                    {
                        Require(item.page > previous, "Numbered pages are ordered and unique");
                        previous = item.page;
                        selected += item.page == page;
                    }
                    else
                        Require(item.kind == detail::PagerKind::Backward ? item.page < page
                                                                         : item.page > page,
                                "Quick jump points in the indicated direction");
                }
                Require(selected == 1, "The current page is always visible exactly once");
            }
    for (int page : {1, maximum / 2, maximum - 1, maximum})
        Require(detail::BuildPager(page, maximum, 7).size() == 7,
                "Huge data sets construct only the bounded page window");
}
void Navigation(float itemHeight, bool useDefaultTheme = false)
{
    Fixture f;
    auto theme = f.ui->GetTheme();
    if (useDefaultTheme)
        theme.components.button.height.reset();
    else
        theme.components.button.height = itemHeight;
    f.ui->SetTheme(theme);
    const float step = itemHeight + theme.spacing.xs;
    PaginationState state;
    PaginationOptions options;
    ImVec2 origin;
    int changes = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        changes += Pagination(*f.ui, "pager", 1000, state, 600, options).Changed();
    };
    f.Settle(draw);
    const auto point = [&](float x) {
        return ImVec2{origin.x + x * f.dpi / 96, origin.y + itemHeight / 2 * f.dpi / 96};
    };
    f.Click(point(itemHeight / 2), draw);
    Require(state.currentPage == 1 && changes == 0, "Previous is disabled on the first page");
    f.Click(point(3 * step + itemHeight / 2), draw);
    Require(state.currentPage == 3 && changes == 1, "Clicking a page changes the caller value once");
    options.disabled = true;
    f.Click(point(4 * step + itemHeight / 2), draw);
    Require(state.currentPage == 3 && changes == 1, "Disabled pagination cannot change pages");
    options.disabled = false;
    const auto ancestorDisabled = [&] {
        ImGui::BeginDisabled();
        draw();
        ImGui::EndDisabled();
    };
    f.Click(point(4 * step + itemHeight / 2), ancestorDisabled);
    Require(state.currentPage == 3, "A local enabled option cannot override an ancestor's disabled state");
    state.currentPage = 1;
    f.Settle(draw);
    f.Click(point(6 * step + itemHeight / 2), draw);
    Require(state.currentPage == 6, "Forward ellipsis jumps by the page window step");
    f.Click(point(2 * step + itemHeight / 2), draw);
    Require(state.currentPage == 1, "Backward ellipsis returns toward the first page");
    for (float dpi : {144.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle(draw);
        f.Click(point(3 * step + itemHeight / 2), draw);
        Require(state.currentPage == 3, "Page hit areas follow system DPI without double scaling");
        state.currentPage = 1;
    }
    constexpr PaginationPart nextOnly[]{PaginationPart::Next};
    options.layout = nextOnly;
    f.Key(ImGuiKey_Tab, draw);
    bool focus = true;
    const auto keyboard = [&] {
        if (focus)
        {
            ImGui::SetKeyboardFocusHere();
            focus = false;
        }
        draw();
    };
    f.Settle(keyboard);
    f.Key(ImGuiKey_Space, keyboard);
    Require(state.currentPage == 2, "Navigation buttons support native keyboard activation");
    state.currentPage = 100;
    f.Settle(draw);
    f.Click(point(itemHeight / 2), draw);
    Require(state.currentPage == 100, "Next is disabled on the last page");
}
void JumperAndSizes()
{
    Fixture f;
    constexpr ImU32 surface = IM_COL32(17, 221, 133, 255);
    constexpr ImU32 triggerSurface = IM_COL32(121, 37, 219, 255);
    auto theme = f.ui->GetTheme();
    theme.colors.popoverSurface = surface;
    theme.colors.element = theme.colors.hovered = theme.colors.pressed = triggerSurface;
    theme.motion.response = 0;
    f.ui->SetTheme(theme);
    PaginationState state;
    constexpr PaginationPart jumpOnly[]{PaginationPart::Jumper};
    constexpr PaginationPart sizesOnly[]{PaginationPart::Sizes};
    PaginationOptions options{.layout = jumpOnly};
    ImVec2 origin;
    float fieldX = 0;
    float triggerRight = 0;
    int pageChanges = 0, sizeChanges = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        fieldX = ImGui::CalcTextSize("前往").x + f.ui->Scale().Px(6 + 32);
        auto *drawList = ImGui::GetWindowDrawList();
        const int begin = drawList->VtxBuffer.Size;
        const auto result = Pagination(*f.ui, "pager", 1000, state, 600, options);
        triggerRight = origin.x;
        for (int i = begin; i < drawList->VtxBuffer.Size; ++i)
            if (drawList->VtxBuffer[i].col == triggerSurface)
                triggerRight = std::max(triggerRight, drawList->VtxBuffer[i].pos.x);
        pageChanges += result.currentPageChanged;
        sizeChanges += result.pageSizeChanged;
    };
    f.Settle(draw);
    f.Click({origin.x + fieldX, origin.y + 13}, draw);
    f.ReplaceText("12", draw);
    Require(state.currentPage == 1 && pageChanges == 0, "Typing a multi-digit page does not navigate early");
    f.Key(ImGuiKey_Enter, draw);
    Require(state.currentPage == 12 && pageChanges == 1, "Enter commits the whole requested page once");
    f.Click({origin.x + fieldX, origin.y + 13}, draw);
    f.ReplaceText("20", draw);
    f.Key(ImGuiKey_Escape, draw);
    Require(state.currentPage == 12, "Escape discards the native uncommitted draft");
    f.Click({origin.x + fieldX, origin.y + 13}, draw);
    f.ReplaceText("25", draw);
    f.Click({origin.x + 500, origin.y + 100}, draw);
    Require(state.currentPage == 12, "Leaving an uncommitted jump field does not navigate");
    f.Click({origin.x + fieldX, origin.y + 13}, draw);
    f.ReplaceText("999", draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(state.currentPage == 100, "Valid out-of-range jumps clamp to the last page");
    f.Click({origin.x + fieldX, origin.y + 13}, draw);
    f.ReplaceText("99999999999999999999999", draw);
    f.Key(ImGuiKey_Enter, draw);
    Require(state.currentPage == 100, "Overflowing integer input cannot corrupt the current page");
    options.layout = sizesOnly;
    f.Settle(draw);
    f.Click({origin.x + 40, origin.y + 15}, draw);
    const auto popup = test_detail::PopupBounds(surface);
    Require(Near(popup.x, origin.x) && Near(popup.z, triggerRight),
            "Page-size popup matches the rendered trigger outer width");
    // The second button is inside the existing Popover's padding, below the first button and item gap.
    f.Click({origin.x + 40, origin.y + 30 + 6 + 12 + 30 + 6 + 15}, draw);
    Require(state.pageSize == 20 && state.currentPage == 1 && sizeChanges == 1,
            "Selecting a page size composes Popover/Button and resets the page exactly once");
    f.Settle(draw);
    Require(sizeChanges == 1, "A closed size chooser does not repeat the result");
}
void FocusPresentation()
{
    Fixture f;
    constexpr ImU32 focus = IM_COL32(233, 19, 117, 255);
    constexpr ImU32 accent = IM_COL32(17, 207, 143, 255);
    constexpr ImU32 surface = IM_COL32(37, 61, 193, 255);
    auto theme = f.ui->GetTheme();
    theme.colors.focus = focus;
    theme.colors.accent = accent;
    theme.colors.popoverSurface = surface;
    theme.motion.response = 0;
    f.ui->SetTheme(theme);
    PaginationState state{2, 20};
    constexpr PaginationPart sizesOnly[]{PaginationPart::Sizes};
    ImVec2 origin;
    int changes = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        changes += Pagination(*f.ui, "focus", 1000, state, 500, {.layout = sizesOnly}).pageSizeChanged;
    };
    const auto hasColor = [&](ImU32 color) {
        for (const auto *list : ImGui::GetDrawData()->CmdLists)
            for (const auto &vertex : list->VtxBuffer)
                if (vertex.col == color)
                    return true;
        return false;
    };
    f.Settle(draw);
    f.Click({origin.x + 40, origin.y + 15}, draw);
    Require(!hasColor(focus), "Mouse-opened page sizes have no trigger or default-option focus ring");
    Require(hasColor(accent), "Current page size keeps its selected border independently of focus");
    const auto popup = test_detail::PopupBounds(surface);
    f.Click({popup.x + 25, popup.y + f.ui->Scale().Px(12 + 15)}, draw);
    ImGui::GetIO().AddMousePosEvent(1200, 800);
    f.Settle(draw);
    Require(state.pageSize == 10 && state.currentPage == 1 && changes == 1,
            "Mouse selection updates the page size exactly once");
    Require(!hasColor(focus), "Closing page sizes by mouse does not leave a focus ring on the trigger");
    f.Click({origin.x + 40, origin.y + 15}, draw);
    f.Key(ImGuiKey_Tab, draw);
    f.Settle(draw);
    Require(hasColor(focus), "Keyboard navigation inside page sizes retains visible focus");
    ImGui::GetIO().AddFocusEvent(false);
    f.Frame(draw);
    Require(!hasColor(focus) && state.pageSize == 10 && changes == 1,
            "Application focus loss hides outlines without changing pagination data");
    ImGui::GetIO().AddFocusEvent(true);
    f.Settle(draw);
    f.Click({origin.x + 40, origin.y + 15}, draw);
    Require(!hasColor(focus), "Returning to mouse input does not revive the stale trigger outline");
}
void AlphaAndClipping()
{
    Fixture f;
    auto theme = f.ui->GetTheme();
    theme.colors.selected = IM_COL32(41, 73, 149, 255);
    theme.colors.selectedHovered = theme.colors.selected;
    theme.motion.response = 0;
    f.ui->SetTheme(theme);
    constexpr PaginationPart pagerOnly[]{PaginationPart::Pager};
    PaginationState state;
    int vertices = 0;
    bool disabled = true, clip = false;
    const auto draw = [&] {
        const auto p = ImGui::GetCursorScreenPos();
        if (clip)
            ImGui::PushClipRect({p.x + 1000, p.y + 1000}, {p.x + 1010, p.y + 1010}, true);
        ImGui::BeginDisabled(disabled);
        auto *list = ImGui::GetWindowDrawList();
        const int before = list->VtxBuffer.Size;
        Pagination(*f.ui, "pager", 30, state, 300, {.layout = pagerOnly});
        vertices = list->VtxBuffer.Size - before;
        if (!clip)
        {
            const auto color = ImGui::ColorConvertFloat4ToU32(
                {41.f / 255, 73.f / 255, 149.f / 255, .8f * (disabled ? .6f : 1.f)});
            bool found = false;
            for (int i = before; i < list->VtxBuffer.Size; ++i)
                found |= list->VtxBuffer[i].col == color;
            Require(found, "Selected page uses theme color with host and disabled alpha applied once");
        }
        ImGui::EndDisabled();
        if (clip)
            ImGui::PopClipRect();
    };
    ImGui::GetStyle().Alpha = .8f;
    f.Settle(draw);
    disabled = false;
    f.Settle(draw);
    clip = true;
    f.Settle(draw);
    Require(vertices == 0 && state.currentPage == 1, "Fully clipped pagination emits no custom vertices");
}
void MeasurementAndValidation()
{
    Fixture f;
    PaginationState state{100, 10}, second{2, 10};
    constexpr PaginationPart all[]{PaginationPart::Total, PaginationPart::Sizes, PaginationPart::Previous,
                                   PaginationPart::Pager, PaginationPart::Next,  PaginationPart::Jumper};
    PaginationOptions options{.layout = all};
    int events = 0;
    const auto draw = [&] {
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto before = state;
        const auto wide = MeasurePagination(*f.ui, 95, state, 1000, options);
        const auto narrow = MeasurePagination(*f.ui, 95, state, 180, options);
        const auto after = ImGui::GetCursorScreenPos();
        Require(before.currentPage == state.currentPage && before.pageSize == state.pageSize &&
                    cursor.x == after.x && cursor.y == after.y,
                "Measurement changes neither values nor cursor");
        Require(Near(narrow.preferred.height, wide.preferred.height),
                "Narrow bounds switch to a simple single row instead of wrapping");
        const auto result = Pagination(*f.ui, "pager", 95, state, 180, options);
        events += result.currentPageChanged;
        const auto min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        Require(Near(max.y - min.y, f.ui->Scale().Px(narrow.preferred.height)),
                "Measurement and drawing reserve the same single-row height");
        StyleScope other(*f.other, {f.dpi, {1600, 1200}, {1600, 1200}});
        Pagination(*f.other, "pager", 95, second, 600);
    };
    f.Settle(draw);
    Require(state.currentPage == 10 && events == 1 && second.currentPage == 2,
            "Total shrink normalizes once and identically named instances remain independent");
    f.dpi = 144;
    f.Settle(draw);
    f.dpi = 96;
    f.Settle(draw);
    options.disabled = true;
    options.hideOnSinglePage = true;
    f.Frame([&] {
        const auto cursor = ImGui::GetCursorScreenPos();
        const auto result = Pagination(*f.ui, "hidden", 0, state, 300, options);
        Require(result.currentPageChanged && state.currentPage == 1 &&
                    ImGui::GetCursorScreenPos().y == cursor.y,
                "Hidden/disabled single-page pagination normalizes state without occupying space");
    });
    f.Frame([&] {
        const auto unchanged = state;
        const auto invalid = [&](const PaginationOptions &o, float width = 300) {
            Reject([&] { Pagination(*f.ui, "invalid", 100, state, width, o); });
            Require(state.currentPage == unchanged.currentPage && state.pageSize == unchanged.pageSize,
                    "Rejected options do not mutate values");
        };
        invalid({.pagerCount = 4});
        invalid({.pagerCount = 6});
        invalid({.gap = -2});
        invalid({}, std::numeric_limits<float>::quiet_NaN());
        constexpr PaginationPart duplicates[]{PaginationPart::Pager, PaginationPart::Pager};
        invalid({.layout = duplicates});
        constexpr PaginationPart bad[]{static_cast<PaginationPart>(99)};
        invalid({.layout = bad});
        constexpr int sizes[]{10, 10};
        invalid({.layout = all, .pageSizes = sizes});
        invalid({.layout = all, .pageSizes = {}});
        const auto empty = MeasurePagination(*f.ui, 100, state, 0, {.layout = {}});
        Require(empty.preferred.height == 0, "Empty layout is a valid zero-height composition");
        const auto zero = MeasurePagination(*f.ui, 100, state, 0);
        Require(std::isfinite(zero.preferred.height), "Zero-width layout stays finite");
    });
    auto theme = f.ui->GetTheme();
    theme.components.pagination.itemSize = 0.f;
    Reject([&] { f.ui->SetTheme(theme); });
    theme.components.pagination.itemSize = 42.f;
    theme.components.pagination.gap = 0.f;
    theme.components.pagination.radius = 0.f;
    theme.components.pagination.jumperWidth = 80.f;
    f.ui->SetTheme(theme);
    f.Frame([&] {
        constexpr PaginationPart next[]{PaginationPart::Next};
        const auto size = MeasurePagination(*f.ui, 100, {}, 300, {.layout = next});
        Require(Near(size.preferred.height, 42), "Product theme overrides feed real pagination measurement");
    });
}
void ResponsivePresentation()
{
    Fixture f;
    PaginationState state{12, 10};
    constexpr PaginationPart all[]{PaginationPart::Total, PaginationPart::Sizes, PaginationPart::Previous,
                                   PaginationPart::Pager, PaginationPart::Next,  PaginationPart::Jumper};
    PaginationOptions options{.layout = all};
    float width = 180;
    ImVec2 origin, previous, next;
    int events = 0;
    const auto draw = [&] {
        origin = ImGui::GetCursorScreenPos();
        const auto label = std::to_string(state.currentPage) + " / 100";
        const float scale = f.dpi / 96;
        previous = {origin.x + 15 * scale, origin.y + 15 * scale};
        next = {origin.x + (30 + 6 + 6 + 15) * scale + ImGui::CalcTextSize(label.c_str()).x,
                origin.y + 15 * scale};
        const auto measured = MeasurePagination(*f.ui, 1000, state, width, options);
        events += Pagination(*f.ui, "responsive", 1000, state, width, options).Changed();
        Require(Near(ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y,
                     f.ui->Scale().Px(measured.preferred.height)),
                "Responsive measurement matches the submitted item height");
        Require(Near(measured.preferred.height, 30), "Both presentations stay on one readable row");
    };
    f.Settle(draw);
    Require(state.currentPage == 12 && state.pageSize == 10 && events == 0,
            "Entering simple mode changes neither caller values nor result flags");
    f.Click(next, draw);
    Require(state.currentPage == 13 && events == 1, "Simple next navigates once beside the page fraction");
    f.Click(previous, draw);
    Require(state.currentPage == 12 && events == 2, "Simple previous navigates once");
    options.disabled = true;
    f.Click(next, draw);
    Require(state.currentPage == 12 && events == 2, "Simple navigation respects component disabled");
    options.disabled = false;
    const auto ancestor = [&] {
        ImGui::BeginDisabled();
        draw();
        ImGui::EndDisabled();
    };
    f.Click(next, ancestor);
    Require(state.currentPage == 12, "Simple navigation respects ancestor disabled");
    for (float dpi : {144.f, 96.f})
    {
        f.dpi = dpi;
        f.Settle(draw);
        f.Click(next, draw);
        Require(state.currentPage == 13, "Simple next hit area follows DPI exactly once");
        state.currentPage = 12;
    }
    // At 400 LU the numbered navigation fits by itself, but the complete six-part row does not.
    width = 400;
    f.Settle(draw);
    f.Click(next, draw);
    Require(state.currentPage == 13, "All requested parts participate in the auto-simple decision");
    state.currentPage = 12;
    const int beforeResize = events;
    for (float available : {1000.f, 180.f, 1000.f})
    {
        width = available;
        f.Settle(draw);
    }
    Require(state.currentPage == 12 && state.pageSize == 10 && events == beforeResize,
            "Repeated wide/narrow transitions preserve values and emit no data changes");
    // Restore the default layout and verify numbered pages actually reappear at wide bounds.
    options.layout = DefaultPaginationLayout;
    width = 600;
    state.currentPage = 1;
    f.Settle(draw);
    f.Click({origin.x + 36 + 2 * 36 + 15, origin.y + 15}, draw);
    Require(state.currentPage == 3, "Widening restores clickable numbered pages");
    width = 180;
    state.currentPage = 1;
    f.Settle(draw);
    f.Click(previous, draw);
    Require(state.currentPage == 1, "Simple previous stays disabled at the first page");
    state.currentPage = 100;
    f.Settle(draw);
    f.Click(next, draw);
    Require(state.currentPage == 100, "Simple next stays disabled at the last page");
    constexpr PaginationPart pagerOnly[]{PaginationPart::Pager};
    options.layout = pagerOnly;
    width = 80;
    f.Settle([&] {
        const auto p = ImGui::GetCursorScreenPos();
        const auto measured = MeasurePagination(*f.ui, 1000, state, width, options);
        const auto result = Pagination(*f.ui, "pager-only", 1000, state, width, options);
        Require(!result.Changed() &&
                    Near(measured.preferred.height, f.ui->Scale().Lu(ImGui::GetTextLineHeight())) &&
                    Near(ImGui::GetItemRectMax().x - p.x, width),
                "Pager-only becomes the fraction without inventing previous/next buttons");
    });
    f.Frame([&] {
        for (float available : {0.f, 1.f, 80.f})
        {
            const auto measured = MeasurePagination(*f.ui, std::numeric_limits<int>::max(),
                                                    {std::numeric_limits<int>::max(), 1}, available);
            Require(Near(measured.preferred.height, 30), "Even tiny bounds and huge pages never wrap");
        }
    });
}
} // namespace
int main()
{
    try
    {
        Model();
        Navigation(26.f, true);
        Navigation(30.f);
        JumperAndSizes();
        FocusPresentation();
        MeasurementAndValidation();
        ResponsivePresentation();
        AlphaAndClipping();
        std::cout << "Pagination checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
