#include "detail/MessageIcon.h"
#include "state/ContextState.h"
#include "style/Status.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <meldra/detail/Ui.h>
#include <meldra/overlays/OverlayContainer.h>
#include <stdexcept>
#include <string>
#include <vector>
#include <violet_ui/Context.h>
#include <violet_ui/components/Message.h>
#include <violet_ui/widgets/CloseButton.h>
namespace violet_ui
{
struct MessageService::Impl
{
    static constexpr std::size_t capacity = 3;
    struct Entry
    {
        MessageId id;
        MessageType type;
        std::string text;
        MessageOptions options;
        float remaining;
        unsigned count = 1;
    };
    explicit Impl(meldra::Runtime &value) : runtime(value)
    {
    }
    meldra::Runtime &runtime;
    MessageId next = 1;
    int drawn = -1;
    std::vector<Entry> entries;
    void Check() const
    {
        (void)runtime.Identity();
    }
};
MessageService::MessageService(meldra::Runtime &runtime) : impl_(std::make_unique<Impl>(runtime))
{
    impl_->Check();
}
MessageService::~MessageService() = default;
MessageId MessageService::Show(MessageType type, std::string_view text, const MessageOptions &options)
{
    impl_->Check();
    if (type < MessageType::Info || type > MessageType::Error || !std::isfinite(options.duration) ||
        options.duration < 0)
        throw std::invalid_argument("Invalid message type/duration");
    if (options.grouping)
        for (auto &e : impl_->entries)
            if (e.type == type && e.text == text)
            {
                e.options = options;
                e.remaining = options.duration;
                ++e.count;
                return e.id;
            }
    const auto id = impl_->next++;
    impl_->entries.push_back({id, type, std::string(text), options, options.duration});
    if (impl_->entries.size() > Impl::capacity)
        impl_->entries.erase(impl_->entries.begin());
    return id;
}
bool MessageService::Close(MessageId id)
{
    impl_->Check();
    return std::erase_if(impl_->entries, [id](const auto &e) { return e.id == id; }) != 0;
}
void MessageService::CloseAll()
{
    impl_->Check();
    impl_->entries.clear();
}
bool MessageService::Contains(MessageId id) const
{
    impl_->Check();
    return std::any_of(impl_->entries.begin(), impl_->entries.end(),
                       [id](const auto &e) { return e.id == id; });
}
std::size_t MessageService::Count() const
{
    impl_->Check();
    return impl_->entries.size();
}
void DrawMessages(Context &ui, meldra::geometry::Rect bounds)
{
    auto &impl = *ui.Messages().impl_;
    impl.Check();
    for (float v : {bounds.x, bounds.y, bounds.width, bounds.height})
        if (!std::isfinite(v))
            throw std::invalid_argument("Invalid message bounds");
    if (bounds.width < 0 || bounds.height < 0)
        throw std::invalid_argument("Negative message bounds");
    if (impl.drawn == meldra::ui::session::FrameIndex())
        throw std::logic_error("Draw messages once per Context per frame");
    impl.drawn = meldra::ui::session::FrameIndex();
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const float inset = std::min(s.Px(t.metrics.messageInset), std::min(bounds.width, bounds.height) / 2);
    float y = bounds.y + inset;
    std::vector<MessageId> expired;
    for (auto &e : impl.entries)
    {
        const auto label = e.text + (e.count > 1 ? "  (" + std::to_string(e.count) + ")" : "");
        const float width = std::min(s.Px(t.metrics.messageWidth), bounds.width - inset * 2);
        const float availableHeight = bounds.height - inset * 2;
        const float padding = std::min(s.Px(t.metrics.messagePadding), std::min(width, availableHeight) / 4);
        const float innerWidth = std::max(0.f, width - padding * 2);
        const float closeSize = s.Px(MeasureCloseButton(ui).preferred.width);
        const float action =
            e.options.showClose && innerWidth > closeSize && availableHeight >= closeSize ? closeSize : 0;
        const float actionGap = action > 0 ? std::min(s.Px(t.metrics.itemGap), innerWidth - action) : 0;
        const float remainingWidth = std::max(0.f, innerWidth - action - actionGap);
        const float requestedIcon = s.Px(t.metrics.messageIconSize);
        const float iconGap = s.Px(t.metrics.messageIconGap);
        // Keep text readable in tiny bounds; do not shrink either glyphs or the configured icon.
        const float icon = requestedIcon > 0 && remainingWidth >= requestedIcon + iconGap + 1 &&
                                   availableHeight >= requestedIcon + padding * 2
                               ? requestedIcon
                               : 0;
        const float iconSpace = icon > 0 ? icon + iconGap : 0;
        const float textWidth = std::max(1.f, remainingWidth - iconSpace);
        const auto textSize =
            meldra::ui::flow::MeasureText(label.data(), label.data() + label.size(), false, textWidth);
        const float height = std::min(
            std::max({textSize.y, s.Px(t.metrics.control), action, icon}) + padding * 2, availableHeight);
        if (width <= 0 || height <= 0 || y + height > bounds.y + bounds.height - inset)
            break;
        char name[96];
        std::snprintf(name, sizeof(name), "##VioletMessage_%p_%llu", static_cast<void *>(&ui),
                      static_cast<unsigned long long>(e.id));
        meldra::ui::appearance::Push(meldra::ui::Metric::WindowPadding, meldra::Vec2{padding, padding});
        meldra::overlays::OverlayContainer overlay(
            name, {bounds.x + (bounds.width - width) / 2, y, width, height}, e.options.showClose);
        meldra::ui::appearance::Pop();
        if (overlay)
        {
            auto draw = meldra::ui::paint::Current();
            const auto p = meldra::ui::flow::SurfaceOrigin();
            const auto &colors = style::Status(ui, e.type == MessageType::Success   ? TextTone::Success
                                                   : e.type == MessageType::Warning ? TextTone::Warning
                                                   : e.type == MessageType::Error   ? TextTone::Danger
                                                                                    : TextTone::Primary);
            const meldra::Color tone = e.type == MessageType::Success   ? t.colors.success
                                         : e.type == MessageType::Warning ? t.colors.warning
                                         : e.type == MessageType::Error   ? t.colors.error
                                                                          : t.colors.accent;
            draw->AddRectFilled(p, {p.x + width, p.y + height}, style::Color(colors.messageSurface),
                                s.Px(t.metrics.messageRadius));
            if (t.metrics.borderWidth > 0)
                draw->AddRect(p, {p.x + width, p.y + height}, style::Color(colors.border),
                              s.Px(t.metrics.messageRadius), s.Px(t.metrics.borderWidth));
            draw->PushClipRect({p.x + padding, p.y + padding},
                               {p.x + width - padding, p.y + height - padding}, true);
            detail::DrawMessageIcon(draw, e.type, {p.x + padding + icon / 2, p.y + height / 2}, icon,
                                    style::Color(tone), s.Px(t.metrics.iconWidth));
            draw->PopClipRect();
            draw->PushClipRect({p.x + padding + iconSpace, p.y + padding},
                               {p.x + width - padding - action - actionGap, p.y + height - padding}, true);
            draw->AddText(meldra::FontHandle{}, meldra::ui::flow::FontSize(),
                          {p.x + padding + iconSpace, p.y + std::max(padding, (height - textSize.y) / 2)},
                          style::Color(tone), label.data(), label.data() + label.size(), textWidth);
            draw->PopClipRect();
            if (e.options.showClose && action > 0)
            {
                meldra::ui::flow::LocalCursor({width - padding - action, (height - action) / 2});
                if (CloseButton(ui, "close"))
                    expired.push_back(e.id);
            }
            const auto mouse = meldra::ui::session::State().MousePos;
            const bool hovered =
                mouse.x >= p.x && mouse.x <= p.x + width && mouse.y >= p.y && mouse.y <= p.y + height;
            if (e.options.duration > 0 && !hovered && !meldra::ui::session::State().AppFocusLost)
            {
                e.remaining -= meldra::ui::session::State().DeltaTime;
                if (e.remaining <= 0)
                    expired.push_back(e.id);
            }
        }
        y += height + s.Px(t.metrics.messageGap);
    }
    for (auto id : expired)
        ui.Messages().Close(id);
}
} // namespace violet_ui
