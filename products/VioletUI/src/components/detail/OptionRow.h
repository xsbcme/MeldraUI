#pragma once
#include <optional>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui::detail
{
bool OptionRow(Context &ui, const char *id, std::string_view label, bool selected, bool disabled,
               std::optional<IconName> icon = {}, TextTone tone = TextTone::Normal);
} // namespace violet_ui::detail
