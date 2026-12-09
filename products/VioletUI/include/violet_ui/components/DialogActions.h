#pragma once
#include <meldra/core/Types.h>
#include <meldra/layout/Layout.h>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class DialogResult
{
    None,
    Confirmed,
    Cancelled,
    Dismissed // Close icon, Escape or observed lifecycle cleanup, not an explicit Cancel.
};
struct DialogActionsOptions
{
    std::string_view confirmText = "确认", cancelText = "取消";
    bool showCancel = true;
};
// Pure measurement at a known LU width; wraps without executing buttons or business callbacks.
meldra::layout::Size MeasureDialogActions(Context &, float width, const DialogActionsOptions & = {});
// Right-aligned Cancel / primary Confirm; wraps at narrow widths, centers vertically in its slot.
// Returns a one-frame action only. Closing and business commands remain the caller's responsibility.
DialogResult DialogActions(Context &, const char *id, const DialogActionsOptions & = {});
} // namespace violet_ui
