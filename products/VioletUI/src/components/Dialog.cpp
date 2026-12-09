#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/components/Dialog.h>
#include <violet_ui/containers/Scrollbar.h>
#include <violet_ui/widgets/CloseButton.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
float DialogContext::ContentWidth() const
{
    return std::max(0.f, meldra::ui::flow::Available().x / scale_);
}
bool Dialog(Context &ui, const char *id, std::string_view title, DialogState &state, const DialogSlots &slots,
            const DialogOptions &requested)
{
    if (!ui.HasMenuSurface())
        throw std::logic_error("Submit Dialog in the menu overlay callback");
    const auto &t = style::Get(ui);
    auto o = requested;
    if (o.padding == -1)
        o.padding = t.metrics.dialogPadding;
    if (o.headerHeight == -1)
        o.headerHeight = std::max({t.metrics.dialogHeader, t.metrics.font,
                                   o.showClose ? MeasureCloseButton(ui).preferred.height : 0.f});
    if (o.footerHeight == -1)
        o.footerHeight = t.metrics.dialogFooter;
    for (float v : {o.padding, o.width, o.height, o.headerHeight, o.footerHeight})
        if (!std::isfinite(v) || v < 0 || v > 100000)
            throw std::invalid_argument("Invalid Dialog dimensions");
    if (!slots.content || o.width <= 0 || o.height <= 0)
        throw std::invalid_argument("Dialog needs content and positive size");
    detail::IdScope identity(ui, id);
    const auto &s = ui.Scale();
    const auto bounds = ui.MenuBounds();
    meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, meldra::Vec2{0, 0});
    struct PaddingScope
    {
        ~PaddingScope()
        {
            meldra::ui::appearance::Pop();
        }
    } paddingScope;
    meldra::overlays::DialogContainer container(detail::UiAccess::Dialogs(ui), "dialog", state.open,
                                                  state.placement, bounds, s,
                                                  {{o.width, o.height}, o.movable, o.closeOnEscape});
    if (!container || !state.open)
        return state.open;
    meldra::ui::flow::ScrollX(0);
    meldra::ui::flow::ScrollY(0);
    if (o.backdrop)
    {
        auto draw = meldra::ui::paint::Current();
        draw->PushClipRect({bounds.x, bounds.y}, {bounds.x + bounds.width, bounds.y + bounds.height}, false);
        draw->AddRectFilled({bounds.x, bounds.y}, {bounds.x + bounds.width, bounds.y + bounds.height},
                            style::Color(t.colors.dialogBackdrop), s.Px(t.metrics.shellRadius));
        draw->PopClipRect();
    }
    if (o.surface)
    {
        style::DrawSurface(container.Snapshot(), t.colors.dialogSurface, s.Px(t.metrics.dialogRadius));
        if (t.metrics.borderWidth > 0)
        {
            const auto p = meldra::ui::flow::SurfaceOrigin(), extent = meldra::ui::flow::SurfaceSize();
            const float half = s.Px(t.metrics.borderWidth) / 2;
            meldra::ui::paint::Current()->AddRect(
                {p.x + half, p.y + half}, {p.x + extent.x - half, p.y + extent.y - half},
                style::Color(t.colors.border), s.Px(t.metrics.dialogRadius), s.Px(t.metrics.borderWidth));
        }
    }
    const auto size = container.Snapshot().geometry.size;
    namespace l = meldra::layout;
    l::Node column, header, body, footer;
    column.kind = l::Kind::Column;
    column.spec.box.padding = l::Insets::Uniform(o.padding);
    column.spec.box.border = l::Insets::Uniform(o.surface ? t.metrics.borderWidth : 0);
    header.visible = o.headerHeight > 0;
    header.spec.height = l::Dimension::Fixed(o.headerHeight);
    body.spec.height = l::Dimension::Fill(1, 0);
    footer.visible = static_cast<bool>(slots.footer) && o.footerHeight > 0;
    footer.spec.height = l::Dimension::Fixed(o.footerHeight);
    const int gaps = static_cast<int>(header.visible) + static_cast<int>(footer.visible);
    const auto content = l::ResolveBox({0, 0, size.width, size.height}, column.spec.box).content;
    column.spec.gap = gaps ? std::min(t.metrics.dialogGap, content.height / gaps) : 0;
    column.children = {header, body, footer};
    l::Arrange(column, {0, 0, size.width, size.height});
    DialogContext scope(container, s.Factor());
    meldra::ui::flow::LocalCursor({0, 0});
    DrawLayout(ui, column, [&](size_t index, const l::Rect &rect, meldra::Vec2 extent) {
        // Native children interpret zero as fill and clamp tiny sizes; never enlarge a collapsed flex slot.
        if (!state.open || extent.x < 4 || extent.y < 4)
            return;
        if (index == 1)
        {
            Scrollbar(ui, "body", {rect.width, rect.height}, [&] { slots.content(scope); });
            return;
        }
        meldra::ui::flow::NextScroll({0, 0});
        meldra::containers::ChildContainer slot(detail::UiAccess::Containers(ui),
                                                  index == 0 ? "header" : "footer", {rect.width, rect.height},
                                                  s, {false, false, false, false});
        if (!slot)
            return;
        if (index == 2)
        {
            slots.footer(scope);
            return;
        }
        l::Node row, caption, close;
        row.kind = l::Kind::Row;
        row.spec.align = l::Align::Center;
        row.spec.gap = t.metrics.itemGap;
        caption.spec.width = l::Dimension::Fill(1, 0);
        caption.preferred.height = slots.header ? rect.height : s.Lu(meldra::ui::flow::FontSize());
        close.visible = o.showClose;
        close.preferred = MeasureCloseButton(ui).preferred;
        close.spec.width.shrink = close.spec.height.shrink = 0;
        row.children = {caption, close};
        l::Arrange(row, {0, 0, rect.width, rect.height});
        DrawLayout(ui, row, [&](size_t item, const l::Rect &area, meldra::Vec2 pixels) {
            if (pixels.x < 4 || pixels.y < 4)
                return;
            if (item == 1)
            {
                if (CloseButton(ui, "close"))
                    container.Close();
            }
            else if (slots.header)
            {
                meldra::ui::flow::NextScroll({0, 0});
                meldra::containers::ChildContainer customHeader(detail::UiAccess::Containers(ui), "slot",
                                                                  {area.width, area.height}, s,
                                                                  {false, false, false, false});
                if (customHeader)
                    slots.header(scope);
            }
            else
                Text(
                    ui, title,
                    {.layout = TextLayout::Ellipsis, .width = area.width, .widthMode = TextWidthMode::Fixed});
        });
    });
    return state.open;
}
} // namespace violet_ui
