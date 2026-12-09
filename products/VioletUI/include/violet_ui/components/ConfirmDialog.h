#pragma once
#include "Dialog.h"
#include "DialogActions.h"
namespace violet_ui
{
struct ConfirmDialogOptions
{
    DialogOptions dialog{.width = 400, .height = 220};
    DialogActionsOptions actions;
};
// Composition of Dialog, wrapping Text and DialogActions; no retained callbacks or global service.
// Result is emitted only on the closing frame. Opening/state and business effects remain caller-owned.
DialogResult ConfirmDialog(Context &, const char *id, std::string_view title, std::string_view message,
                           DialogState &, const ConfirmDialogOptions & = {});
} // namespace violet_ui
