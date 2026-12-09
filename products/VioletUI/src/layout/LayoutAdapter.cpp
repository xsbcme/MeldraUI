#include "state/ContextState.h"
#include <meldra/layout/DrawLayout.h>
#include <violet_ui/Layout.h>
namespace violet_ui
{
void DrawLayout(Context &ui, meldra::layout::Node &root, const meldra::layout::DrawChild &drawChild,
                meldra::layout::LayoutAnchor anchor)
{
    meldra::layout::DrawLayout(ui.Scale(), root, drawChild, anchor);
}
} // namespace violet_ui
