#pragma once
#include <algorithm>
#include <cmath>
#include <span>
#include <stdexcept>
namespace violet_ui::widgets
{
inline void ValidateTextBuffer(std::span<char> buffer, float width)
{
    if (buffer.empty() || std::find(buffer.begin(), buffer.end(), '\0') == buffer.end() ||
        !std::isfinite(width) || width <= 0 || width > 100000)
        throw std::invalid_argument("Text field needs a terminated writable buffer and positive LU width");
}
} // namespace violet_ui::widgets
