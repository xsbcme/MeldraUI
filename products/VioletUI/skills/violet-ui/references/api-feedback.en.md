# VioletUI 0.12.0 · Feedback, messages and tooltip

[中文](api-feedback.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Tooltip attaches to the previous item for explanatory text; use Popover for interactions. Empty slots run at most once; MeasureEmpty does not replay them.
- Loading composes an overlay and content without starting work. Alert returns a close intent; callers decide visibility.
- ui.Messages().Info/Success/Warning/Error may enqueue on the UI thread outside frames. DrawMenu draws once, retaining at most three entries and evicting the oldest.
- Message duration counts visible seconds; 0 persists but remains subject to eviction. Grouping preserves insertion order.

## violet_ui/widgets/Progress.h

```cpp
#pragma once
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class ProgressStatus
{
    Normal,
    Success,
    Warning,
    Error
};
struct ProgressOptions
{
    ProgressStatus status = ProgressStatus::Normal;
    bool showValue = true;
};
// Noninteractive display. Finite fraction is clamped to [0,1]; width is LU, 0 fills available content.
void Progress(Context &ui, const char *id, float fraction, float width = 0,
              const ProgressOptions &options = {});
} // namespace violet_ui
```

## violet_ui/widgets/Spinner.h

```cpp
#pragma once
#include "Icon.h"
namespace violet_ui
{
struct SpinnerOptions
{
    float size = 0, speed = 1; // LU; speed is rotations/sec, 0 pauses. No progress/business state.
    TextTone tone = TextTone::Primary;
};
ControlSize MeasureSpinner(Context &ui, const SpinnerOptions &options = {});
void Spinner(Context &ui, const SpinnerOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Loading.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/geometry/Geometry.h>
#include <string_view>
#include <violet_ui/widgets/Spinner.h>
namespace violet_ui
{
struct LoadingOptions
{
    bool blocking = true;
    std::string_view text = "加载中";
    SpinnerOptions spinner;
};
// Local flow container with a product overlay. Size in LU, content once when visible.
// Blocking uses native disabled ownership, including descendants; it never starts a task.
void Loading(Context &ui, const char *id, meldra::geometry::Size size, bool active,
             const std::function<void()> &content, const LoadingOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Empty.h

```cpp
#pragma once
#include <functional>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct EmptyOptions
{
    std::string_view description = "暂无数据";
    IconName icon = IconName::Folder;
    float width = 0; // LU; 0 uses available width. Surface belongs to the parent.
};
struct EmptySlots
{
    // Borrowed; each runs at most once. Receives the full section width in LU.
    // Slots own their internal layout: use a centered Row for natural-width illustration/actions.
    std::function<void(float)> illustration, actions;
};
// Default illustration and each description line are horizontally centered; section gaps use Theme.
// Natural flow height only; the parent decides vertical placement, background and outer padding.
// Pure default content measurement, including the default icon minimum width.
// Custom slots supply natural height at drawing time and manage their own illustration minimum.
ControlSize MeasureEmpty(Context &ui, float width, const EmptyOptions &options = {});
void Empty(Context &ui, const char *id, const EmptyOptions &options = {}, const EmptySlots &slots = {});
} // namespace violet_ui
```

## violet_ui/components/Alert.h

```cpp
#pragma once
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct AlertOptions
{
    TextTone tone = TextTone::Primary;
    float width = 0;
    bool showIcon = true, closable = false;
};
// Fixed padding/icon/close affordances set a readable minimum, which may exceed a tiny allocation.
ControlSize MeasureAlert(Context &ui, std::string_view title, std::string_view description, float width,
                         const AlertOptions &options = {});
// Persistent inline feedback. True on close activation; caller decides whether to draw next frame.
bool Alert(Context &ui, const char *id, std::string_view title, std::string_view description = {},
           const AlertOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Message.h

```cpp
#pragma once
#include <cstdint>
#include <meldra/geometry/Geometry.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
#include <string_view>
namespace violet_ui
{
class Context;
using MessageId = std::uint64_t;
enum class MessageType
{
    Info,
    Success,
    Warning,
    Error
};
struct MessageOptions
{
    float duration = 3; // Seconds of visible time. 0 persists until closed or evicted by the limit.
    bool showClose = false;
    bool grouping = false; // Same text + type updates the existing message and restarts its timer.
};
class MessageService
{
  public:
    explicit MessageService(meldra::Runtime &runtime);
    ~MessageService();
    MessageService(const MessageService &) = delete;
    MessageService &operator=(const MessageService &) = delete;
    // Keeps at most three entries. A new entry immediately evicts the oldest, including persistent ones.
    // Grouping updates an existing entry in place without evicting or changing insertion order.
    MessageId Show(MessageType, std::string_view, const MessageOptions & = {});
    MessageId Info(std::string_view s, const MessageOptions &o = {})
    {
        return Show(MessageType::Info, s, o);
    }
    MessageId Success(std::string_view s, const MessageOptions &o = {})
    {
        return Show(MessageType::Success, s, o);
    }
    MessageId Warning(std::string_view s, const MessageOptions &o = {})
    {
        return Show(MessageType::Warning, s, o);
    }
    MessageId Error(std::string_view s, const MessageOptions &o = {})
    {
        return Show(MessageType::Error, s, o);
    }
    bool Close(MessageId);
    void CloseAll();
    bool Contains(MessageId) const;
    std::size_t Count() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend void DrawMessages(Context &, meldra::geometry::Rect);
};
// DrawMenu calls this automatically. Standalone use: once per frame, within StyleScope, screen bounds.
void DrawMessages(Context &, meldra::geometry::Rect boundsScreen);
} // namespace violet_ui
```

## violet_ui/widgets/Tooltip.h

```cpp
#pragma once
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct TooltipOptions
{
    bool disabled = false;
    float maxWidth = 280; // LU, further constrained to the current viewport.
    bool instant = false; // Default uses the engine's stationary/short-delay tooltip policy.
};
// Call immediately after the trigger item. Plain text only; never takes focus or submits a trigger.
// Native hover/navigation ownership, including disabled triggers. Returns whether a tooltip was shown.
bool Tooltip(Context &ui, const char *id, std::string_view content, const TooltipOptions &options = {});
} // namespace violet_ui
```
