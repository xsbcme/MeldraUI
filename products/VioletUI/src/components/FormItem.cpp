#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <violet_ui/Layout.h>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
void FormItem(FormContext &form, const char *id, std::string_view label, const FormItemSlots &slots,
              const FormItemOptions &options)
{
    const float requestedWidth = options.labelWidth.value_or(form.Options().labelWidth);
    if (!slots.content || !std::isfinite(options.contentHeight) || options.contentHeight < 0 ||
        options.contentHeight > 100000 || !std::isfinite(requestedWidth) || requestedWidth < 0)
        throw std::invalid_argument("FormItem needs content and finite nonnegative dimensions");
    auto &ui = form.Ui();
    style::FieldColor(ui, options.status);
    const std::string marked =
        options.required && !label.empty() ? "* " + std::string(label) : std::string(label);
    label = marked;
    const auto &theme = style::Get(ui);
    namespace l = meldra::layout;
    const auto &s = ui.Scale();
    float width = std::max(0.f, s.Lu(meldra::ui::flow::Available().x));
    const auto position = options.labelPosition.value_or(form.Options().labelPosition);
    bool stacked = position == LabelPosition::Top ||
                   (position == LabelPosition::Auto && width < theme.metrics.formBreakpoint);
    float labelWidth = stacked ? width
                       : requestedWidth > 0
                           ? std::min(requestedWidth, width)
                           : std::max(0.f, width - std::min(theme.metrics.fieldWidth, width * 0.48f) -
                                               theme.metrics.labelGap);
    const float field =
        stacked || label.empty() ? width : std::max(0.f, width - labelWidth - theme.metrics.labelGap);
    const float fieldHeight = options.contentHeight > 0 ? options.contentHeight
                              : slots.measure
                                  ? slots.measure(field).preferred.height
                                  : std::max(theme.metrics.control, s.Lu(meldra::ui::flow::FieldHeight()));
    if (!std::isfinite(fieldHeight) || fieldHeight < 0 || fieldHeight > 100000)
        throw std::invalid_argument("FormItem measurement must return a finite nonnegative LU height");
    const TextOptions labelOptions{
        .layout = TextLayout::Wrap, .width = labelWidth, .widthMode = TextWidthMode::Fixed};
    float labelHeight = label.empty() ? 0 : MeasureText(ui, label, labelOptions).preferred.height;
    l::Node row;
    row.kind = stacked ? l::Kind::Column : l::Kind::Row;
    row.spec.gap = stacked ? theme.metrics.stackedLabelGap : theme.metrics.labelGap;
    row.spec.align = l::Align::Center;
    l::Node a, b;
    a.visible = !label.empty();
    a.spec.width = l::Dimension::Fixed(labelWidth);
    a.spec.height = l::Dimension::Fixed(labelHeight);
    b.spec.width = l::Dimension::Fixed(field);
    b.spec.height = l::Dimension::Fixed(fieldHeight);
    row.children = {a, b};
    l::Arrange(row, {0, 0, width, l::Measure(row, width).height});
    const auto description = options.message.empty() ? options.help : options.message;
    const auto tone = options.message.empty()                  ? TextTone::Muted
                      : options.status == FieldStatus::Error   ? TextTone::Danger
                      : options.status == FieldStatus::Warning ? TextTone::Warning
                      : options.status == FieldStatus::Success ? TextTone::Success
                                                               : TextTone::Muted;
    const TextOptions textOptions{
        .tone = tone, .layout = TextLayout::Wrap, .width = field, .widthMode = TextWidthMode::Fixed};
    l::Node help;
    help.visible = !description.empty();
    help.spec.box.margin.left = row.children[1].box.border.x;
    if (help.visible)
        help.preferred = MeasureText(ui, description, textOptions).preferred;
    auto root = l::Column({std::move(row), std::move(help)}, {.gap = theme.metrics.stackedLabelGap});
    l::Arrange(root, {0, 0, width, l::Measure(root, width).height});
    detail::IdScope identity(ui, id);
    DrawLayout(ui, root, [&](size_t index, const l::Rect &, meldra::Vec2) {
        if (index == 1)
        {
            Text(ui, description, textOptions);
            return;
        }
        DrawLayout(
            ui, root.children[0],
            [&](size_t item, const l::Rect &area, meldra::Vec2) {
                if (item == 0)
                    Text(ui, label, labelOptions);
                else
                {
                    detail::DisabledScope disabled(options.disabled);
                    style::FieldStateScope fieldStyle(ui, options.status);
                    slots.content(area.width);
                }
            },
            l::LayoutAnchor::Border);
    });
}
void FormItem(FormContext &form, const char *id, std::string_view label,
              const std::function<void(float)> &content, const FormItemOptions &options)
{
    FormItem(form, id, label, FormItemSlots{content, {}}, options);
}
} // namespace violet_ui
