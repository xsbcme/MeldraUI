#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <slate_ui/Context.h>
#include <string_view>
namespace slate_ui
{
// Minimal fixed-title/body composition. sizeLU comes directly from an allocated layout rectangle.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &body);
} // namespace slate_ui
