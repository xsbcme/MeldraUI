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
