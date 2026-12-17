#pragma once
#include <meldra/detail/Ui.h>
namespace violet_ui::detail
{
class ItemGapScope
{
  public:
    explicit ItemGapScope(float gapPx)
    {
        auto spacing = meldra::ui::appearance::Current().ItemSpacing;
        spacing.y = gapPx;
        meldra::ui::appearance::Push(meldra::ui::ItemSpacing, spacing);
    }
    ~ItemGapScope()
    {
        meldra::ui::appearance::Pop();
    }
    ItemGapScope(const ItemGapScope &) = delete;
    ItemGapScope &operator=(const ItemGapScope &) = delete;
};
} // namespace violet_ui::detail
