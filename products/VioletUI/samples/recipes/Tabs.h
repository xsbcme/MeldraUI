#pragma once
#include <array>
#include <violet_ui/components/Tabs.h>
#include <violet_ui/widgets/Checkbox.h>
#include <violet_ui/widgets/Text.h>

namespace violet_ui_examples
{
struct TabsState
{
    int selected = 1;
    bool enabled = false;
};
// Parent supplies a bounded viewport: DrawMenu(..., {.pageScroll=false}) or Card bodyScroll=false.
inline void DrawTabs(violet_ui::Context &ui, TabsState &state)
{
    using namespace violet_ui;
    const std::array panes{
        TabPane{1, "overview", "Overview and status",
                [&] {
                    Checkbox(ui, "enabled", "Enabled", state.enabled);
                    for (int i = 0; i < 40; ++i)
                        Text("The content scrolls while the tab header stays fixed.", true);
                }},
        TabPane{2, "settings", "Detailed settings", [] { Text("Caller-owned settings"); }},
        TabPane{3, "history", "History and activity", [] { Text("Caller-owned history"); }}};
    Tabs(ui, "page-tabs", panes, state.selected, {.height = 0.f});
}
} // namespace violet_ui_examples
