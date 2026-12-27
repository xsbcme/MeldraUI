#include "detail/ColorModel.h"
#include "detail/ColorPainting.h"
#include "detail/ColorValue.h"
#include "detail/DisabledScope.h"
#include "detail/FieldStyle.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include "style/Style.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/widgets/ColorPicker.h>
#include <violet_ui/widgets/ColorSwatch.h>
#include <violet_ui/widgets/Slider.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui
{
namespace
{
namespace l = meldra::layout;
float BarWidth(Context &ui)
{
    const auto &theme = style::Get(ui);
    return std::max(theme.metrics.colorBar, ui.Scale().Lu(meldra::ui::flow::FontSize()));
}
l::Node Layout(Context &ui, float width, const ColorPickerOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("ColorPicker width must be finite and nonnegative");
    width = std::max(theme.metrics.colorMinimumWidth, width == 0 ? theme.metrics.colorPreferredWidth : width);
    const float gap = theme.metrics.colorGap;
    l::Node root;
    root.kind = l::Kind::Column;
    root.spec.gap = gap;
    l::Node picker, preview, hex, channels, opacity;
    const float square = std::max(BarWidth(ui), width - (BarWidth(ui) + gap) * (options.alpha ? 2 : 1));
    // The minimum also grows with a caller-supplied large font; native bars must always fit.
    width = std::max(width, square + (BarWidth(ui) + gap) * (options.alpha ? 2 : 1));
    picker.spec.height = l::Dimension::Fixed(square);
    const float textHeight = ui.Scale().Lu(meldra::ui::flow::FontSize());
    const float inputHeight = ui.Scale().Lu(meldra::ui::flow::FieldHeight());
    preview.spec.height =
        l::Dimension::Fixed(textHeight + theme.metrics.colorLabelGap + theme.metrics.colorPreviewHeight);
    // Reserve the validation line: editing never moves the following channel fields.
    hex.spec.height = l::Dimension::Fixed(inputHeight + textHeight + theme.metrics.colorLabelGap);
    channels.kind = l::Kind::Row;
    channels.spec.wrap = true;
    channels.spec.gap = gap;
    const int count = options.alpha ? 4 : 3;
    const int columns = static_cast<int>(std::clamp((width + gap) / (theme.metrics.colorChannelMinimum + gap),
                                                    1.f, static_cast<float>(count)));
    const float fieldWidth = (width - gap * (columns - 1)) / columns;
    for (int i = 0; i < count; ++i)
    {
        l::Node channel;
        channel.kind = l::Kind::Column;
        channel.spec.width = l::Dimension::Fixed(fieldWidth);
        channel.spec.gap = theme.metrics.colorLabelGap;
        l::Node label, input;
        label.spec.height = l::Dimension::Fixed(textHeight);
        input.spec.height = l::Dimension::Fixed(inputHeight + textHeight + theme.metrics.colorLabelGap);
        channel.children = {label, input};
        channels.children.push_back(channel);
    }
    root.children = {picker, preview, hex, channels};
    if (options.alpha)
    {
        opacity.spec.height = l::Dimension::Fixed(textHeight + theme.metrics.colorLabelGap +
                                                  MeasureSlider(ui).preferred.height);
        root.children.push_back(opacity);
    }
    l::Arrange(root, {0, 0, width, l::Measure(root, width).height});
    return root;
}
void Preview(Context &ui, const ColorRgba &value, meldra::Vec2 size, bool chinese)
{
    const auto &theme = style::Get(ui);
    const auto origin = meldra::ui::flow::Cursor();
    const float half = (ui.Scale().Lu(size.x) - theme.metrics.colorGap) / 2;
    for (int i = 0; i < 2; ++i)
    {
        meldra::ui::flow::Cursor({origin.x + ui.Scale().Px(i * (half + theme.metrics.colorGap)), origin.y});
        Text(ui,
             i == 0 ? (chinese ? "不透明原色" : "Opaque RGB") : (chinese ? "实际透明效果" : "Actual opacity"),
             {.tone = TextTone::Muted,
              .layout = TextLayout::Ellipsis,
              .width = half,
              .widthMode = TextWidthMode::Fixed});
        meldra::ui::flow::Cursor(
            {origin.x + ui.Scale().Px(i * (half + theme.metrics.colorGap)),
             origin.y + meldra::ui::flow::FontSize() + ui.Scale().Px(theme.metrics.colorLabelGap)});
        ColorSwatch(ui, value, half, theme.metrics.colorPreviewHeight,
                    {.mode = i == 0 ? ColorSwatchMode::Opaque : ColorSwatchMode::Alpha});
    }
    meldra::ui::flow::Cursor(origin);
    meldra::ui::flow::Reserve(size);
}
template <class Parse>
void Draft(Context &ui, const char *id, const std::string &canonical, float width, bool readOnly,
           const char *hint, const char *error, Parse parse)
{
    namespace u = meldra::ui;
    detail::IdScope identity(ui, id);
    readOnly = readOnly || u::interaction::Disabled() || !u::session::AppFocused(ui.Runtime());
    auto &draft = detail::UiAccess::Get(ui).colorDrafts_[u::flow::Id("draft")];
    const int frame = u::session::FrameIndex();
    const auto restore = [&] {
        std::snprintf(draft.text.data(), draft.text.size(), "%s", canonical.c_str());
        draft.error = false;
        draft.dirty = false;
    };
    if (draft.lastFrame < frame - 1 || readOnly ||
        (!draft.active && (draft.observed != canonical || !draft.error)))
    {
        restore();
        draft.active = false;
    }
    draft.lastFrame = frame;
    draft.observed = canonical;
    bool active, submitted, cancelled;
    const auto origin = u::flow::Cursor();
    const std::string previous(draft.text.data());
    {
        style::FieldStateScope status(ui, draft.error ? FieldStatus::Error : FieldStatus::Default);
        widgets::FieldStyleScope field(ui);
        u::flow::NextWidth(ui.Scale().Px(width));
        submitted = u::interaction::EditHint("##text", hint, draft.text.data(), draft.text.size(),
                                             u::interaction::SubmitOnEnter |
                                                 (readOnly ? u::interaction::ReadOnly : 0));
        active = u::interaction::Active();
        cancelled = u::interaction::EditCancelled();
        field.DrawFocus();
    }
    draft.dirty |= previous != draft.text.data();
    if (cancelled || readOnly || !u::interaction::Visible())
        restore();
    else if (submitted || (draft.active && !active))
    {
        draft.error = draft.dirty && !parse(std::string_view(draft.text.data()));
        // Canonicalize next frame after a successful edit; preserve invalid drafts for correction.
        if (!draft.error)
        {
            draft.observed.clear();
            draft.dirty = false;
        }
    }
    draft.active = active;
    u::flow::Cursor(
        {origin.x, origin.y + u::flow::FieldHeight() + ui.Scale().Px(style::Get(ui).metrics.colorLabelGap)});
    Text(ui, draft.error ? error : " ",
         {.tone = TextTone::Danger,
          .layout = TextLayout::Ellipsis,
          .width = width,
          .widthMode = TextWidthMode::Fixed});
}
void Opacity(Context &ui, ColorRgba &value, float width, bool readOnly)
{
    namespace u = meldra::ui;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    detail::DisabledScope disabled(readOnly);
    detail::IdScope identity(ui, "opacity");
    const auto height = MeasureSlider(ui).preferred.height;
    struct NativeStyle
    {
        NativeStyle(Context &ui, float height)
        {
            for (auto role :
                 {u::ColorRole::FrameBg, u::ColorRole::FrameBgHovered, u::ColorRole::FrameBgActive,
                  u::ColorRole::SliderGrab, u::ColorRole::SliderGrabActive, u::ColorRole::Text,
                  u::ColorRole::Border, u::ColorRole::NavCursor})
                u::appearance::PushColor(role, u::Vec4(0, 0, 0, 0));
            auto padding = u::appearance::Current().FramePadding;
            padding.y = (ui.Scale().Px(height) - u::flow::FontSize()) / 2;
            u::appearance::Push(u::Metric::FramePadding, padding);
            u::appearance::Push(u::Metric::GrabMinSize, ui.Scale().Px(style::Get(ui).metrics.sliderGrab));
        }
        ~NativeStyle()
        {
            u::appearance::Pop(2);
            u::appearance::PopColor(8);
        }
    };
    double alpha = value.a;
    u::flow::NextWidth(s.Px(width));
    u::interaction::SliderResult interaction;
    {
        NativeStyle native(ui, height);
        interaction = u::interaction::Slider("##track", alpha, 0., 1.);
    }
    if (interaction.changed)
        value.a = static_cast<float>(alpha);
    if (!u::interaction::Visible())
        return;
    const auto a = u::flow::ItemMin(), b = u::flow::ItemMax();
    auto draw = ui.Runtime().Painter();
    widgets::PaintOpacityRamp(ui, value, a, b, true);
    const float x = interaction.start + value.a * (interaction.end - interaction.start);
    const meldra::Vec2 p{x, (a.y + b.y) / 2};
    draw.AddCircleFilled(p, s.Px(4), style::Color(t.colors.knob));
    draw.AddCircle(p, s.Px(5), style::Color(t.colors.border), 16, s.Px(1));
    if (u::interaction::Active() || u::interaction::FocusVisible(ui.Runtime()))
        widgets::FocusOutline(ui, a, b, 0);
}
// Visuals and HSV state belong to this product; the engine supplies only pointer ownership.
void DrawPlanes(Context &ui, ColorRgba &value, meldra::Vec2 size, const ColorPickerOptions &options)
{
    namespace u = meldra::ui;
    const auto &theme = style::Get(ui);
    const auto &scale = ui.Scale();
    auto &memory = detail::UiAccess::Get(ui).colorEditors_[u::flow::Id("planes")];
    auto hsv = widgets::ToHsv(value, {memory.hue, memory.saturation, 0});
    const auto origin = u::flow::Cursor();
    const float bar = scale.Px(BarWidth(ui)), gap = scale.Px(theme.metrics.colorGap);
    const float square = std::max(bar, size.x - (bar + gap) * (options.alpha ? 2 : 1));
    auto draw = ui.Runtime().Painter();
    const auto tint = [&](ColorRgba c) { return style::Color(meldra::Pack({c.r, c.g, c.b, c.a})); };
    const auto marker = [&](meldra::Vec2 p) {
        draw.AddCircleFilled(p, scale.Px(3), style::Color(theme.colors.knob));
        draw.AddCircle(p, scale.Px(4), style::Color(theme.colors.border), 16, scale.Px(1));
    };
    meldra::Vec2 normalized;
    if (u::interaction::DragPlane("sv", {square, square}, normalized))
    {
        hsv.saturation = normalized.x;
        hsv.value = 1 - normalized.y;
        value = widgets::ToRgb(hsv, value.a);
    }
    if (u::interaction::Visible())
    {
        // A small mesh grid gives a single alpha-composited HSV surface, including disabled states.
        constexpr int divisions = 12;
        for (int y = 0; y < divisions; ++y)
            for (int x = 0; x < divisions; ++x)
            {
                const float s0 = float(x) / divisions, s1 = float(x + 1) / divisions;
                const float v0 = 1 - float(y) / divisions, v1 = 1 - float(y + 1) / divisions;
                draw.AddRectGradient(
                    {origin.x + s0 * square, origin.y + (1 - v0) * square},
                    {origin.x + s1 * square, origin.y + (1 - v1) * square},
                    tint(widgets::ToRgb({hsv.hue, s0, v0})), tint(widgets::ToRgb({hsv.hue, s1, v0})),
                    tint(widgets::ToRgb({hsv.hue, s1, v1})), tint(widgets::ToRgb({hsv.hue, s0, v1})));
            }
        marker({origin.x + hsv.saturation * square, origin.y + (1 - hsv.value) * square});
    }
    const meldra::Vec2 hue{origin.x + square + gap, origin.y};
    u::flow::Cursor(hue);
    if (u::interaction::DragPlane("hue", {bar, square}, normalized))
    {
        hsv.hue = normalized.y;
        value = widgets::ToRgb(hsv, value.a);
    }
    if (u::interaction::Visible())
    {
        for (int i = 0; i < 6; ++i)
        {
            auto a = tint(widgets::ToRgb({float(i) / 6, 1, 1}));
            auto b = tint(widgets::ToRgb({float(i + 1) / 6, 1, 1}));
            draw.AddRectGradient({hue.x, hue.y + square * i / 6}, {hue.x + bar, hue.y + square * (i + 1) / 6},
                                 a, a, b, b);
        }
        marker({hue.x + bar / 2, hue.y + hsv.hue * square});
    }
    if (options.alpha)
    {
        const meldra::Vec2 alpha{hue.x + bar + gap, origin.y};
        u::flow::Cursor(alpha);
        if (u::interaction::DragPlane("alpha", {bar, square}, normalized))
            value.a = 1 - normalized.y;
        if (u::interaction::Visible())
        {
            widgets::PaintOpacityRamp(ui, value, alpha, {alpha.x + bar, alpha.y + square}, false);
            marker({alpha.x + bar / 2, alpha.y + (1 - value.a) * square});
        }
    }
    memory = {hsv.hue, hsv.saturation, u::session::FrameIndex()};
    u::flow::Cursor(origin);
    u::flow::Reserve({size.x, square});
}
} // namespace
ControlSize MeasureColorPicker(Context &ui, float width, const ColorPickerOptions &options)
{
    widgets::ValidateColorLanguage(options.language);
    const auto &theme = style::Get(ui);
    const auto root = Layout(ui, width, options);
    const float minimum =
        std::max(theme.metrics.colorMinimumWidth,
                 BarWidth(ui) + (BarWidth(ui) + theme.metrics.colorGap) * (options.alpha ? 2 : 1));
    return {{minimum, root.box.border.height}, {root.box.border.width, root.box.border.height}};
}
bool ColorPicker(Context &ui, const char *id, ColorRgba &value, float width,
                 const ColorPickerOptions &options)
{
    const auto &theme = style::Get(ui);
    widgets::ValidateColor(value);
    widgets::ValidateColorLanguage(options.language);
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("ColorPicker width must be finite and nonnegative");
    if (width == 0)
        width = std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x));
    // A zero available width uses the minimum, never the measurement-only preferred-width sentinel.
    auto root = Layout(ui, std::max(width, theme.metrics.colorMinimumWidth), options);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    const ColorRgba before = value;
    const bool chinese = options.language == ColorLanguage::Chinese;
    DrawLayout(ui, root, [&](size_t slot, const l::Rect &, meldra::Vec2 size) {
        if (slot == 0)
        {
            detail::DisabledScope readOnly(options.readOnly);
            DrawPlanes(ui, value, size, options);
        }
        else if (slot == 1)
            Preview(ui, value, size, chinese);
        else if (slot == 2)
            Draft(ui, "hex", widgets::ColorHex(value), ui.Scale().Lu(size.x), options.readOnly,
                  options.alpha ? "#RRGGBB / #RRGGBBAA" : "#RRGGBB",
                  options.alpha ? (chinese ? "请输入 #RRGGBB 或 #RRGGBBAA" : "Use #RRGGBB or #RRGGBBAA")
                                : (chinese ? "请输入六位 #RRGGBB" : "Use six-digit #RRGGBB"),
                  [&](std::string_view text) { return widgets::ParseColorHex(text, options.alpha, value); });
        else if (slot == 4)
        {
            const auto origin = meldra::ui::flow::Cursor();
            Text(ui, std::string(chinese ? "透明度  " : "Opacity  ") + widgets::ColorOpacity(value),
                 {.tone = TextTone::Muted});
            meldra::ui::flow::Cursor({origin.x, origin.y + meldra::ui::flow::FontSize() +
                                                    ui.Scale().Px(theme.metrics.colorLabelGap)});
            Opacity(ui, value, ui.Scale().Lu(size.x), options.readOnly);
        }
        else
        {
            auto &channels = root.children[slot];
            const std::array labels{"R", "G", "B", "A"};
            const std::array<float *, 4> values{&value.r, &value.g, &value.b, &value.a};
            DrawLayout(
                ui, channels,
                [&](size_t channel, const l::Rect &, meldra::Vec2) {
                    detail::IdScope field(ui, labels[channel]);
                    DrawLayout(
                        ui, channels.children[channel],
                        [&](size_t part, const l::Rect &, meldra::Vec2 fieldSize) {
                            if (part == 0)
                                Text(labels[channel], true);
                            else
                            {
                                Draft(ui, "value", std::to_string(widgets::ColorByte(*values[channel])),
                                      ui.Scale().Lu(fieldSize.x), options.readOnly, "0–255", "0–255",
                                      [&](std::string_view text) {
                                          return widgets::ParseColorByte(text, *values[channel]);
                                      });
                            }
                        },
                        meldra::layout::LayoutAnchor::Border);
                },
                meldra::layout::LayoutAnchor::Border);
        }
    });
    return value != before;
}
} // namespace violet_ui
