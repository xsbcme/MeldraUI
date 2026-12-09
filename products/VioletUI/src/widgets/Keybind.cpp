#include "detail/Caption.h"
#include "detail/DisabledScope.h"
#include "detail/IconDrawing.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <violet_ui/widgets/Keybind.h>

namespace violet_ui
{
namespace
{
void Validate(const KeybindOptions &options)
{
    if ((!options.allowKeyboard && !options.allowMouse) ||
        (options.language != KeybindLanguage::Chinese && options.language != KeybindLanguage::English))
        throw std::invalid_argument("Invalid Keybind input policy or language");
}
std::string KeyName(meldra::input::Key key, bool chinese)
{
    using meldra::input::Key;
    if (key >= Key::D0 && key <= Key::D9)
        return std::string(1, static_cast<char>('0' + static_cast<int>(key) - static_cast<int>(Key::D0)));
    struct Name
    {
        Key key;
        const char *zh;
        const char *en;
    };
    constexpr Name names[]{{Key::LeftShift, "左 Shift", "Left Shift"},
                           {Key::RightShift, "右 Shift", "Right Shift"},
                           {Key::LeftCtrl, "左 Ctrl", "Left Ctrl"},
                           {Key::RightCtrl, "右 Ctrl", "Right Ctrl"},
                           {Key::LeftAlt, "左 Alt", "Left Alt"},
                           {Key::RightAlt, "右 Alt", "Right Alt"},
                           {Key::LeftSuper, "左 Super", "Left Super"},
                           {Key::RightSuper, "右 Super", "Right Super"},
                           {Key::Space, "空格", "Space"},
                           {Key::Enter, "回车", "Enter"},
                           {Key::Left, "←", "Left"},
                           {Key::Right, "→", "Right"},
                           {Key::Up, "↑", "Up"},
                           {Key::Down, "↓", "Down"},
                           {Key::PageUp, "Page Up", "Page Up"},
                           {Key::PageDown, "Page Down", "Page Down"},
                           {Key::CapsLock, "Caps Lock", "Caps Lock"},
                           {Key::NumLock, "Num Lock", "Num Lock"},
                           {Key::ScrollLock, "Scroll Lock", "Scroll Lock"},
                           {Key::PrintScreen, "Print Screen", "Print Screen"},
                           {Key::Apostrophe, "'", "'"},
                           {Key::Comma, ",", ","},
                           {Key::Minus, "-", "-"},
                           {Key::Period, ".", "."},
                           {Key::Slash, "/", "/"},
                           {Key::Semicolon, ";", ";"},
                           {Key::Equal, "=", "="},
                           {Key::LeftBracket, "[", "["},
                           {Key::RightBracket, "]", "]"},
                           {Key::Backslash, "\\", "\\"},
                           {Key::GraveAccent, "`", "`"}};
    for (const auto &name : names)
        if (name.key == key)
            return chinese ? name.zh : name.en;
    const auto identifier = meldra::input::KeyIdentifier(key);
    if (identifier.starts_with("Keypad"))
        return std::string(chinese ? "小键盘 " : "Keypad ") + std::string(identifier.substr(6));
    return std::string(identifier);
}
} // namespace
std::string FormatBinding(const meldra::input::Binding &binding, KeybindLanguage language)
{
    if (!meldra::input::Valid(binding) ||
        (language != KeybindLanguage::Chinese && language != KeybindLanguage::English))
        throw std::invalid_argument("Cannot format an invalid binding");
    const bool chinese = language == KeybindLanguage::Chinese;
    std::string result;
    constexpr const char *modifiers[]{"Ctrl", "Shift", "Alt", "Super"};
    for (unsigned i = 0; i < 4; ++i)
        if (meldra::input::Contains(binding.modifiers, static_cast<meldra::input::Modifiers>(1u << i)))
            result += std::string(modifiers[i]) + " + ";
    if (const auto *key = std::get_if<meldra::input::Key>(&binding.trigger))
        result += KeyName(*key, chinese);
    else
    {
        constexpr const char *zh[]{"鼠标左键", "鼠标右键", "鼠标中键", "鼠标侧键 1", "鼠标侧键 2"};
        constexpr const char *en[]{"Mouse Left", "Mouse Right", "Mouse Middle", "Mouse X1", "Mouse X2"};
        const auto index = static_cast<unsigned>(std::get<meldra::input::MouseButton>(binding.trigger));
        result += chinese ? zh[index] : en[index];
    }
    return result;
}
ControlSize MeasureKeybind(Context &ui, float width, const KeybindOptions &options)
{
    Validate(options);
    if (!std::isfinite(width) || width <= 0 || width > 100000)
        throw std::invalid_argument("Invalid Keybind width");
    style::FieldColor(ui, options.status);
    const auto &theme = style::Get(ui);
    const float height =
        std::max(ui.Scale().Lu(meldra::ui::flow::FieldHeight()), theme.metrics.iconButtonSize);
    const float minimum = height + 2 * theme.metrics.horizontalPadding;
    return {{minimum, height}, {std::max(width, minimum), height}};
}
KeybindResult Keybind(Context &ui, const char *id, std::optional<meldra::input::Binding> &value, float width,
                      const KeybindOptions &options)
{
    const auto size = MeasureKeybind(ui, width, options);
    if (value && !meldra::input::Valid(*value))
        throw std::invalid_argument("Invalid Keybind value");
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    const auto before = value;
    const auto &theme = style::Get(ui);
    const auto &scale = ui.Scale();
    const auto min = meldra::ui::flow::Cursor();
    const auto pixels = scale.Px(size.preferred.width, size.preferred.height);
    const meldra::Vec2 max{min.x + pixels.x, min.y + pixels.y};
    const float action = pixels.y;
    const auto interaction = meldra::detail::RuntimeAccess::Get(ui.Runtime())
                                 .BindingField(&ui, "##binding", pixels,
                                               {{options.allowKeyboard, options.allowMouse,
                                                 options.allowModifiers, options.allowModifierOnly},
                                                action,
                                                !options.disabled,
                                                options.readOnly,
                                                options.clearable,
                                                value.has_value()});
    KeybindResult result;
    switch (interaction.phase)
    {
    case meldra::detail::BindingPhase::Idle:
        result.phase = KeybindPhase::Idle;
        break;
    case meldra::detail::BindingPhase::Arming:
        result.phase = KeybindPhase::Arming;
        break;
    case meldra::detail::BindingPhase::Listening:
        result.phase = KeybindPhase::Listening;
        break;
    case meldra::detail::BindingPhase::WaitingRelease:
        result.phase = KeybindPhase::WaitingRelease;
        break;
    }
    result.started = interaction.started;
    result.submitted = interaction.submitted;
    result.cancelled = interaction.cancelled;
    result.cleared = interaction.cleared;
    result.rejected = interaction.rejected;
    if (result.submitted)
        value = interaction.candidate;
    if (result.cleared)
        value.reset();
    result.changed = value != before;
    if (!meldra::ui::interaction::Visible())
        return result;
    const bool recording = result.phase != KeybindPhase::Idle;
    const bool chinese = options.language == KeybindLanguage::Chinese;
    std::string caption =
        value ? FormatBinding(*value, options.language) : (chinese ? "点击设置按键" : "Click to bind");
    if (recording)
    {
        if (interaction.rejected)
            caption = chinese ? "不支持该输入，请松开后重试" : "Unsupported input; release and retry";
        else if (interaction.candidate)
            caption = FormatBinding(*interaction.candidate, options.language) +
                      (result.phase == KeybindPhase::Listening ? " + …"
                       : chinese                               ? "，松开后保存"
                                                               : "; release to save");
        else if (result.phase == KeybindPhase::Arming)
            caption = chinese ? "请先松开已按住的按键…" : "Release held keys…";
        else
            caption = chinese ? "请按下按键或鼠标键…" : "Press a key or mouse button…";
    }
    auto draw = meldra::ui::paint::Current();
    const float radius = scale.Px(theme.metrics.elementRadius);
    const auto background = recording             ? theme.colors.frameActive
                            : interaction.hovered ? theme.colors.frameHovered
                                                  : theme.colors.element;
    draw->AddRectFilled(min, max, style::Color(background), radius);
    const auto border =
        options.status == FieldStatus::Default
            ? meldra::ui::Pack(meldra::ui::appearance::GetColor(meldra::ui::ColorRole::Border))
            : style::FieldColor(ui, options.status);
    if (theme.metrics.borderWidth > 0)
        draw->AddRect(min, max, style::Color(border), radius, scale.Px(theme.metrics.borderWidth));
    const float padding = scale.Px(theme.metrics.horizontalPadding);
    widgets::Caption(caption, {min.x + padding, min.y}, {max.x - action, max.y},
                     !recording && !value ? theme.colors.muted : theme.colors.text, false);
    if (recording || (options.clearable && value))
    {
        const meldra::Vec2 center{max.x - action / 2, min.y + pixels.y / 2};
        widgets::DrawIcon(ui, IconName::Close, center, scale.Px(theme.metrics.iconSize),
                          interaction.actionHovered ? theme.colors.text : theme.colors.muted);
    }
    if (recording || interaction.focusVisible)
        widgets::FocusOutline(ui, min, max, radius);
    return result;
}
} // namespace violet_ui
