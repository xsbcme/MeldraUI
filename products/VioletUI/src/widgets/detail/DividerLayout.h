#pragma once
#include <meldra/layout/Layout.h>

namespace violet_ui::detail
{
// The same three flow items and spacing drive Divider measurement and drawing.
inline meldra::layout::Node DividerLayout(float inset, float itemGap)
{
    namespace l = meldra::layout;
    return l::Column({l::Spacer(inset, false), l::Spacer(0, false), l::Spacer(inset, false)},
                     {.gap = itemGap});
}
} // namespace violet_ui::detail
