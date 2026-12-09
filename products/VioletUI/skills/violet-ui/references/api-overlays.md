# VioletUI 0.12.0 · 气泡与模态弹窗

**中文** | [English](api-overlays.en.md)

[API index](api-index.md)

从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。

- Popover.reference 返回触发激活，最后一个条目是锚点；content 只在打开时执行。width 包含 padding，内部使用 ContentWidth。
- PopoverOptions.surface=false 去掉产品外观，padding 单独控制；非模态浮层失焦关闭。
- Dialog/ConfirmDialog 只在 DrawMenu 的 overlay 回调提交，打开时菜单内居中，可拖动；应用失焦保留打开状态。
- DialogResult 区分 Confirmed/Cancelled/Dismissed/None，只在发生动作的帧返回；不缓存业务回调。

## violet_ui/components/Popover.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/overlays/FloatingContainer.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
using PopoverSide = meldra::overlays::Side;
using PopoverAlignment = meldra::overlays::Alignment;
struct PopoverOptions
{
    PopoverSide side = PopoverSide::Bottom;
    PopoverAlignment alignment = PopoverAlignment::Start;
    float width = 280, maxHeight = 480, gap = 8; // LU; width includes padding, height fits content.
    float padding = -1;                          // -1 inherits Theme; 0 removes padding.
    bool disabled = false;
    bool surface =
        true; // false removes product background/border; padding remains independently configurable.
};
// Borrowed synchronous content scope, not retained by Popover or the caller.
class PopoverContext
{
  public:
    PopoverContext(meldra::overlays::FloatingContainer &container,
                   const meldra::display::ScaleContext &scale)
        : container_(container), scale_(scale.Factor())
    {
    }
    PopoverContext(const PopoverContext &) = delete;
    PopoverContext &operator=(const PopoverContext &) = delete;
    float ContentWidth() const;
    void Close();

  private:
    meldra::overlays::FloatingContainer &container_;
    float scale_;
};
struct PopoverSlots
{
    // Draw one native item (or an explicit group); return its click/keyboard activation.
    // The last item's rectangle is the anchor. Executed exactly once, including when disabled/closed.
    std::function<bool()> reference;
    // Called once only while open; may compose any controls, nested Popover or ColorPicker.
    std::function<void(PopoverContext &)> content;
};
struct PopoverResult
{
    bool open = false; // Native popup state at return; not a business-value change event.
};
PopoverResult Popover(Context &ui, const char *id, const PopoverSlots &slots,
                      const PopoverOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Dialog.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/overlays/DialogContainer.h>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct DialogState
{
    bool open = false;
    meldra::containers::Placement placement;
};
struct DialogOptions
{
    float width = 480, height = 320;
    bool movable = true, closeOnEscape = true, showClose = true;
    bool surface = true, backdrop = true;
    float padding = -1; // -1 inherits Theme. Zero is explicit.
    float headerHeight = -1,
          footerHeight = -1; // Slot bases; shrink only when even the fixed sections cannot fit.
};
class DialogContext
{
  public:
    float ContentWidth() const;
    void Close()
    {
        container_.Close();
    }

  private:
    DialogContext(meldra::overlays::DialogContainer &c, float scale) : container_(c), scale_(scale)
    {
    }
    meldra::overlays::DialogContainer &container_;
    float scale_;
    friend bool Dialog(Context &, const char *, std::string_view, DialogState &, const struct DialogSlots &,
                       const DialogOptions &);
};
struct DialogSlots
{
    std::function<void(DialogContext &)> header;
    std::function<void(DialogContext &)> content;
    std::function<void(DialogContext &)> footer;
};
// Submit in DrawMenu's overlay callback, after page content. Slots are borrowed and run at most once.
// Column flexes the body independently of fixed header/footer. Each opening starts centered in this menu.
bool Dialog(Context &, const char *id, std::string_view title, DialogState &, const DialogSlots &,
            const DialogOptions & = {});
} // namespace violet_ui
```

## violet_ui/components/DialogActions.h

```cpp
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
```

## violet_ui/components/ConfirmDialog.h

```cpp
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
```
