#pragma once
#include <array>
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct FormsState
{
    bool componentEnabled = false, componentSelected = false, formDisabled = false, labelsOnTop = false;
    std::array<char, 128> composedName{"Composable controls"}, name{}, readOnly{"示例数据"};
    int samples = 64, cardActionCount = 0;
    bool validate = false;
};
void DrawForms(Context &ui, FormsState &state);
} // namespace violet_ui::example
