#pragma once
#include "pages/basic/Actions.h"
#include "pages/basic/Display.h"
#include "pages/composition/Workspace.h"
#include "pages/data/TableControls.h"
#include "pages/feedback/Status.h"
#include "pages/form/ColorControls.h"
#include "pages/form/Forms.h"
#include "pages/form/Inputs.h"
#include "pages/form/Selection.h"
#include "pages/foundation/StyleControls.h"
#include "pages/layout/ContainerControls.h"
#include "pages/layout/LayoutExamples.h"
#include "pages/navigation/Navigation.h"
#include "pages/navigation/PaginationControls.h"
#include "pages/overlays/OverlayControls.h"
#include "pages/overlays/PopoverControls.h"
#include <optional>
#include <violet_ui/Menu.h>
namespace violet_ui::example
{
// The same named entries drive interactive navigation and automated page cycling.
enum class DemoPage
{
    Style,
    Layout,
    Containers,
    Actions,
    Display,
    Inputs,
    Selection,
    Colors,
    Forms,
    Navigation,
    Pagination,
    Feedback,
    Popovers,
    Overlays,
    Workspace,
    Table,
    Count
};
inline constexpr int DemoPageCount = static_cast<int>(DemoPage::Count);
inline constexpr int DemoFramesPerPage = 24;
struct DemoState
{
    MenuState menu;
    int lastDrawnPage = -1;
    StyleControlsState style;
    LayoutExamplesState layout;
    ContainerControlsState containers;
    ActionsState actions;
    DisplayState display;
    InputsState inputs;
    SelectionState selection;
    ColorControlsState colors;
    FormsState forms;
    NavigationState navigation;
    PaginationControlsState pagination;
    StatusState feedback;
    PopoverControlsState popovers;
    OverlayControlsState overlays;
    WorkspaceState workspace;
    TableControlsState table;
};
// Optional one-frame scroll request is example navigation, in logical units.
void DrawDemo(Context &ui, DemoState &state, const meldra::display::DisplayMetrics &display,
              std::optional<float> scrollTo = std::nullopt);
} // namespace violet_ui::example
