#pragma once
#include "Style.h"
#include <stdexcept>
#include <violet_ui/widgets/Text.h>
namespace violet_ui::style
{
inline const StatusTone &Status(const Context &ui, TextTone tone)
{
    const auto &c = Get(ui).colors;
    switch (tone)
    {
    case TextTone::Normal:
    case TextTone::Muted:
        return c.neutralTone;
    case TextTone::Primary:
        return c.primaryTone;
    case TextTone::Success:
        return c.successTone;
    case TextTone::Warning:
        return c.warningTone;
    case TextTone::Danger:
        return c.errorTone;
    }
    throw std::invalid_argument("Invalid status tone");
}
} // namespace violet_ui::style
