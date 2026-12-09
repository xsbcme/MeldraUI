#include "style/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <slate_ui/widgets/Input.h>
namespace slate_ui
{
bool Input(Context &ui, const char *id, std::span<char> buffer, float width)
{
    if (buffer.empty() || std::find(buffer.begin(), buffer.end(), '\0') == buffer.end() ||
        !std::isfinite(width) || width <= 0 || width > 100000)
        throw std::invalid_argument("Invalid SlateUI input buffer/width");
    detail::IdScope key(ui, id);
    meldra::ui::flow::NextWidth(ui.Scale().Px(width));
    return meldra::ui::interaction::Edit("##input", buffer.data(), buffer.size());
}
} // namespace slate_ui
