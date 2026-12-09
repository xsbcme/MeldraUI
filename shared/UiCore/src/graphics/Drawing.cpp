#include <meldra/graphics/DrawingTarget.h>
namespace meldra::graphics
{
Vec2 Drawing::AvailablePx() const
{
    return target_->Available();
}
Vec2 Drawing::CursorPx() const
{
    return target_->Cursor();
}
Vec2 Drawing::ItemMinPx() const
{
    return target_->ItemMin();
}
Vec2 Drawing::ItemMaxPx() const
{
    return target_->ItemMax();
}
void Drawing::ReservePx(Vec2 v)
{
    target_->Reserve(v);
}
void Drawing::Inline(float x, float gap)
{
    target_->Inline(x, gap);
}
void Drawing::Gap()
{
    target_->Gap();
}
void Drawing::ScrollToY(float v)
{
    target_->Scroll(v);
}
void Drawing::BeginDisabled(bool v)
{
    target_->Disable(v);
}
void Drawing::EndDisabled()
{
    target_->Enable();
}
void Drawing::PushWrap(float v)
{
    target_->Wrap(v);
}
void Drawing::PopWrap()
{
    target_->Unwrap();
}
void Drawing::PushId(int v)
{
    target_->Id(v);
}
void Drawing::PushId(const char *v)
{
    target_->Id(v);
}
void Drawing::PopId()
{
    target_->Unid();
}
void Drawing::Text(std::string_view text)
{
    target_->Text(text);
}
} // namespace meldra::graphics
