#pragma once
#include "ControlSize.h"
#include "Text.h"
namespace violet_ui
{
enum class IconName
{
    Close,
    Check,
    ChevronDown,
    ChevronLeft,
    ChevronRight,
    Search,
    Plus,
    Minus,
    Info,
    Warning,
    Error,
    Refresh,
    Settings,
    Folder,
    Grid,
    Menu,
    User,
    Sliders,
    Palette
};
struct IconOptions
{
    float size = 0;
    TextTone tone = TextTone::Normal;
};
ControlSize MeasureIcon(Context &ui, const IconOptions &options = {});
// Read-only vector glyph; no texture, font dependency or input capture.
void Icon(Context &ui, IconName name, const IconOptions &options = {});
} // namespace violet_ui
