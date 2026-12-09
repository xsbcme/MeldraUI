#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <vector>
#include <violet_ui/components/Tabs.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/Button.h>

namespace violet_ui
{
namespace
{
float Reveal(float offset, float start, float end, float viewport)
{
    if (start < offset || end - start > viewport)
        return start;
    return end > offset + viewport ? end - viewport : offset;
}
bool Arrow(Context &ui, const char *id, IconName icon, float width, float height, bool disabled)
{
    detail::DisabledScope policy(disabled);
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const bool activated = widgets::Activate(s.Px(width, height), id);
    if (meldra::ui::interaction::Visible())
    {
        const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
        const auto feedback = widgets::LastFeedback(ui);
        meldra::ui::paint::Current()->AddRectFilled(
            a, b,
            style::Color(feedback.held ? t.colors.pressed
                                       : style::Mix(t.colors.card, t.colors.hovered, feedback.hover)),
            s.Px(t.metrics.tabRadius));
        widgets::DrawIcon(ui, icon, {(a.x + b.x) / 2, (a.y + b.y) / 2},
                          s.Px(std::min(t.metrics.iconSize, width)), t.colors.text);
        if (feedback.focusVisible)
            widgets::FocusOutline(ui, a, b, s.Px(t.metrics.tabRadius));
    }
    return activated;
}
bool Header(Context &ui, std::span<const TabPane> panes, int &selected, float width, float height,
            std::span<const float> starts, std::span<const float> widths, float total)
{
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const auto origin = meldra::ui::flow::Cursor();
    const bool overflow = total > width;
    const float arrow = overflow ? std::min(height, std::max(0.f, (width - 4 / s.Factor()) / 2)) : 0;
    const float viewport = std::max(0.f, width - 2 * arrow);
    if (s.Px(viewport) < 4 || s.Px(height) < 4)
        return false;
    const float maximum = std::max(0.f, total - viewport);
    const auto key = meldra::ui::flow::Id("strip-state");
    auto &states = detail::UiAccess::Get(ui).tabStrips_;
    // Copy across drawing: never retain an element reference across nested controls.
    auto state = states[key];
    const int frame = meldra::ui::session::FrameIndex();
    std::string active;
    float activeStart = 0, activeEnd = 0;
    for (size_t i = 0; i < panes.size(); ++i)
        if (panes[i].value == selected)
        {
            active = panes[i].id;
            activeStart = starts[i];
            activeEnd = starts[i] + widths[i];
            break;
        }
    if (!active.empty() &&
        (state.activeId != active || state.viewport != viewport || state.content != total ||
         state.activeStart != activeStart || state.activeEnd != activeEnd || state.lastFrame != frame - 1))
        state.offset = Reveal(state.offset, activeStart, activeEnd, viewport);
    state.offset = std::clamp(state.offset, 0.f, maximum);
    state.activeId = active;
    state.activeStart = activeStart;
    state.activeEnd = activeEnd;
    state.viewport = viewport;
    state.content = total;
    state.lastFrame = frame;
    if (overflow && arrow > 0)
    {
        if (Arrow(ui, "##previous", IconName::ChevronLeft, arrow, height, state.offset <= 0))
            state.offset = std::max(0.f, state.offset - viewport * .8f);
        meldra::ui::flow::Cursor({origin.x + s.Px(width - arrow), origin.y});
        if (Arrow(ui, "##next", IconName::ChevronRight, arrow, height, state.offset >= maximum))
            state.offset = std::min(maximum, state.offset + viewport * .8f);
    }
    meldra::ui::flow::Cursor({origin.x + s.Px(arrow), origin.y});
    meldra::ui::flow::NextScroll({s.Px(state.offset), 0});
    bool changed = false;
    {
        meldra::containers::ChildContainer strip(detail::UiAccess::Containers(ui), "strip",
                                                 {viewport, height}, s, {false, true, false, false});
        if (strip)
        {
            const auto contentOrigin = meldra::ui::flow::Cursor();
            for (size_t i = 0; i < panes.size(); ++i)
            {
                const auto &pane = panes[i];
                detail::IdScope tab(ui, pane.id);
                detail::DisabledScope tabDisabled(pane.disabled);
                meldra::ui::flow::Cursor({contentOrigin.x + s.Px(starts[i]), contentOrigin.y});
                const bool activated = widgets::Activate(s.Px(widths[i], height), "##tab");
                if (activated && selected != pane.value)
                {
                    selected = pane.value;
                    changed = true;
                }
                if (meldra::ui::interaction::FocusVisible(ui.Runtime()) || activated)
                    state.offset = std::clamp(
                        Reveal(state.offset, starts[i], starts[i] + widths[i], viewport), 0.f, maximum);
                if (!meldra::ui::interaction::Visible())
                    continue;
                const auto feedback = widgets::LastFeedback(ui);
                const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
                const bool selectedTab = selected == pane.value;
                auto draw = meldra::ui::paint::Current();
                draw->AddRectFilled(a, b,
                                    style::Color(style::Mix(t.colors.card, t.colors.hovered, feedback.hover)),
                                    s.Px(t.metrics.tabRadius));
                widgets::Caption(pane.label, {a.x + s.Px(t.metrics.tabPadding), a.y},
                                 {b.x - s.Px(t.metrics.tabPadding), b.y},
                                 selectedTab ? t.colors.text : t.colors.muted);
                const float line = selectedTab ? t.metrics.tabIndicatorWidth : t.metrics.borderWidth;
                if (line > 0)
                    draw->AddLine({a.x + s.Px(t.metrics.tabPadding), b.y - s.Px(t.metrics.borderWidth)},
                                  {b.x - s.Px(t.metrics.tabPadding), b.y - s.Px(t.metrics.borderWidth)},
                                  style::Color(selectedTab ? t.colors.accent : t.colors.border), s.Px(line));
                if (feedback.focusVisible)
                    widgets::FocusOutline(ui, a, b, s.Px(t.metrics.tabRadius));
            }
        }
    }
    states.insert_or_assign(key, std::move(state));
    meldra::ui::flow::Cursor(origin);
    meldra::ui::flow::Reserve(s.Px(width, height));
    return changed;
}
} // namespace
bool Tabs(Context &ui, const char *id, std::span<const TabPane> panes, int &selected,
          const TabsOptions &options)
{
    detail::ValidateSelectionItems(panes);
    if (options.height &&
        (!std::isfinite(*options.height) || *options.height < 0 || *options.height > 100000))
        throw std::invalid_argument("Tabs height must be finite and in 0..100000 LU");
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const auto available = meldra::ui::flow::Available();
    const float width = std::max(0.f, s.Lu(available.x));
    const float extent = options.height.value_or(0) == 0 ? std::max(0.f, s.Lu(available.y)) : *options.height;
    float height = 0, total = 0;
    std::vector<float> starts, widths;
    for (const auto &pane : panes)
    {
        const auto size = MeasureButton(ui, pane.label).preferred;
        starts.push_back(total);
        widths.push_back(size.width);
        total += size.width + t.metrics.tabGap;
        height = std::max(height, size.height);
    }
    if (!panes.empty())
        total -= t.metrics.tabGap;
    if (options.height)
        height = std::min(height, extent);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    const auto origin = meldra::ui::flow::Cursor();
    const bool changed = Header(ui, panes, selected, width, height, starts, widths, total);
    for (const auto &pane : panes)
        if (pane.value == selected && pane.content)
        {
            const float top = height + t.metrics.tabContentGap;
            meldra::ui::flow::Cursor({origin.x, origin.y + s.Px(top)});
            detail::IdScope content(ui, pane.id);
            detail::DisabledScope paneDisabled(pane.disabled);
            if (!options.height)
                pane.content();
            else if (s.Px(extent - top) >= 4 && s.Px(width) >= 4)
            {
                if (options.bodyScroll)
                    Scrollbar(ui, "content", {width, extent - top}, pane.content);
                else
                {
                    meldra::ui::flow::NextScroll({0, 0});
                    meldra::containers::ChildContainer contentArea(detail::UiAccess::Containers(ui),
                                                                   "content", {width, extent - top}, s,
                                                                   {false, false, false, false});
                    if (contentArea)
                        pane.content();
                }
            }
            break;
        }
    if (options.height)
    {
        meldra::ui::flow::Cursor(origin);
        meldra::ui::flow::Reserve(s.Px(width, extent));
    }
    return changed;
}
} // namespace violet_ui
