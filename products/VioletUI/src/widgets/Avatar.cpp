#include "detail/Caption.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <numbers>
#include <stdexcept>
#include <violet_ui/widgets/Avatar.h>
namespace violet_ui
{
namespace
{
float AvatarSizePx(Context &ui, const AvatarOptions &options)
{
    const float size = ui.Scale().Px(options.size);
    if (!std::isfinite(size) || size <= 0)
        throw std::invalid_argument("Avatar size must be finite and positive");
    if (!std::isfinite(options.uv0.x) || !std::isfinite(options.uv0.y) || !std::isfinite(options.uv1.x) ||
        !std::isfinite(options.uv1.y))
        throw std::invalid_argument("Avatar UVs must be finite");
    return size;
}
std::string_view FallbackText(std::string_view text)
{
    text = widgets::FirstLine(text);
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos)
        return "?";
    text.remove_prefix(first);
    text = text.substr(0, text.find_last_not_of(" \t") + 1);
    size_t length = 0;
    for (int count = 0; count < 2 && length < text.size(); ++count)
    {
        ++length;
        while (length < text.size() && (static_cast<unsigned char>(text[length]) & 0xc0) == 0x80)
            ++length;
    }
    return text.substr(0, length);
}
void CircleImage(meldra::graphics::Canvas &draw, const AvatarOptions &options, meldra::Vec2 min,
                 float size)
{
    const float radius = size / 2;
    const meldra::Vec2 center{min.x + radius, min.y + radius};
    // Keep acos away from zero even when large sizes lose precision in float arithmetic.
    const float angle = std::acos(std::clamp(1 - 0.2f / radius, 0.f, 0.9999f));
    const int segments = std::clamp(static_cast<int>(std::ceil(std::numbers::pi_v<float> / angle)), 12, 256);
    const float innerRadius = std::max(0.f, radius - std::min(1.f, radius / 2));
    const meldra::Color color = style::Color(meldra::Rgba8(255, 255, 255)), clear = color & ~0xff000000u;
    const auto uvAt = [&](float x, float y) {
        return meldra::Vec2{options.uv0.x + (options.uv1.x - options.uv0.x) * (0.5f + x / size),
                              options.uv0.y + (options.uv1.y - options.uv0.y) * (0.5f + y / size)};
    };
    std::vector<meldra::graphics::Vertex> vertices;
    vertices.reserve(segments * 9);
    // Public draw-list primitives only. Every vertex stays on or inside the actual circle.

    for (int i = 0; i < segments; ++i)
    {
        const float a = 2 * std::numbers::pi_v<float> * static_cast<float>(i) / segments;
        const float b = 2 * std::numbers::pi_v<float> * static_cast<float>(i + 1) / segments;
        const meldra::Vec2 unitA{std::cos(a), std::sin(a)}, unitB{std::cos(b), std::sin(b)};
        const auto vertex = [&](meldra::Vec2 unit, float r, meldra::Color tint) {
            const float x = unit.x * r, y = unit.y * r;
            vertices.push_back({{center.x + x, center.y + y}, uvAt(x, y), tint});
        };
        vertices.push_back({center, uvAt(0, 0), color});
        vertex(unitA, innerRadius, color);
        vertex(unitB, innerRadius, color);
        vertex(unitA, innerRadius, color);
        vertex(unitA, radius, clear);
        vertex(unitB, radius, clear);
        vertex(unitA, innerRadius, color);
        vertex(unitB, radius, clear);
        vertex(unitB, innerRadius, color);
    }
    draw.AddTriangles(*options.texture, vertices);
}
} // namespace
ControlSize MeasureAvatar(Context &ui, const AvatarOptions &options)
{
    const float size = ui.Scale().Lu(AvatarSizePx(ui, options));
    return {{size, size}, {size, size}};
}
void Avatar(Context &ui, const char *id, std::string_view text, const AvatarOptions &options)
{
    const auto &theme = style::Get(ui);
    const float size = AvatarSizePx(ui, options);
    detail::IdScope identity(ui, id);
    meldra::ui::flow::Reserve({size, size});
    if (!meldra::ui::interaction::Visible())
        return;
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const meldra::Vec2 center{min.x + size / 2, min.y + size / 2};
    auto draw = ui.Runtime().Painter();
    const bool circle = options.shape == AvatarShape::Circle;
    const float border = std::min(size / 2, ui.Scale().Px(theme.metrics.avatarBorder));
    const meldra::Color background = style::Color(theme.colors.avatarSurface);
    draw->PushClipRect(min, max, true);
    if (circle)
        draw->AddCircleFilled(center, size / 2, background);
    else
        draw->AddRectFilled(min, max, background);
    if (options.texture)
    {
        if (circle)
            CircleImage(draw, options, min, size);
        else
            draw->AddImage(*options.texture, min, max, options.uv0, options.uv1,
                           style::Color(meldra::Rgba8(255, 255, 255)));
    }
    else
    {
        text = FallbackText(text);
        const float contentSize =
            circle ? size * 0.68f : std::max(0.f, size - 2 * ui.Scale().Px(theme.metrics.avatarTextInset));
        meldra::Vec2 measured = meldra::ui::flow::MeasureText(text.data(), text.data() + text.size());
        while (!text.empty() && measured.x > contentSize)
        {
            size_t length = text.size() - 1;
            while (length > 0 && (static_cast<unsigned char>(text[length]) & 0xc0) == 0x80)
                --length;
            text = text.substr(0, length);
            measured = meldra::ui::flow::MeasureText(text.data(), text.data() + text.size());
        }
        if (!text.empty() && contentSize > 0)
        {
            draw->PushClipRect({center.x - contentSize / 2, center.y - contentSize / 2},
                               {center.x + contentSize / 2, center.y + contentSize / 2}, true);
            draw->AddText({center.x - measured.x / 2, center.y - measured.y / 2},
                          style::Color(theme.colors.text), text.data(), text.data() + text.size());
            draw->PopClipRect();
        }
    }
    const meldra::Color outline = style::Color(theme.colors.avatarBorder);
    if (circle && border > 0)
        draw->AddCircle(center, std::max(0.f, (size - border) / 2), outline, 0, border);
    else if (border > 0)
        draw->AddRect({min.x + border / 2, min.y + border / 2}, {max.x - border / 2, max.y - border / 2},
                      outline, 0, border);
    draw->PopClipRect();
}
} // namespace violet_ui
