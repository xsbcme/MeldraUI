#include "DemoMenu.h"
#include <array>
#include <cassert>
#include <string>
#include <violet_ui/Version.h>
namespace violet_ui::example
{
namespace
{
using DrawPage = void (*)(Context &, DemoState &);
struct ExamplePage
{
    DemoPage key;
    Page page;
    DrawPage draw;
    DrawPage overlay = nullptr;
};
const std::array catalog{
    ExamplePage{
        DemoPage::Style,
        {"style", "设计 · 样式标准", "DESIGN / 色板、语义、字号、间距、状态与组件覆盖", IconName::Palette},
        [](Context &ui, DemoState &s) { DrawStyleControls(ui, s.style); }},
    ExamplePage{DemoPage::Layout,
                {"layout", "布局 · 盒模型", "LAYOUT / 弹性布局、嵌套、间距与菜单移动配置", IconName::Grid},
                [](Context &ui, DemoState &s) { DrawLayoutExamples(ui, s.layout); }},
    ExamplePage{
        DemoPage::Containers,
        {"containers", "布局 · 内容容器", "CONTAINERS / Card、尺寸检测、滚动与折叠内容", IconName::Folder},
        [](Context &ui, DemoState &s) { DrawContainerControls(ui, s.containers); }},
    ExamplePage{
        DemoPage::Actions,
        {"actions", "基础 · 操作", "ACTIONS / Button、Icon、IconButton 与 CloseButton", IconName::Plus},
        [](Context &ui, DemoState &s) { DrawActions(ui, s.actions); }},
    ExamplePage{DemoPage::Display,
                {"display", "基础 · 展示", "DISPLAY / Text、Avatar、Tag、Badge 与 Divider", IconName::User},
                [](Context &ui, DemoState &s) { DrawDisplay(ui, s.display); }},
    ExamplePage{
        DemoPage::Inputs,
        {"inputs", "表单 · 输入", "INPUT / Input、Textarea、InputNumber 与 Slider", IconName::Sliders},
        [](Context &ui, DemoState &s) { DrawInputs(ui, s.inputs); }},
    ExamplePage{DemoPage::Selection,
                {"selection", "表单 · 选择", "SELECTION / Switch、Checkbox、Radio、Segmented 与 Select",
                 IconName::Check},
                [](Context &ui, DemoState &s) { DrawSelection(ui, s.selection); }},
    ExamplePage{DemoPage::Colors,
                {"colors", "表单 · 颜色", "COLOR / 颜色字段、HEX、透明度与 RGBA 输入", IconName::Palette},
                [](Context &ui, DemoState &s) { DrawColorControls(ui, s.colors); }},
    ExamplePage{
        DemoPage::Forms,
        {"forms", "表单 · 组合与校验", "FORM / Form、FormItem、禁用联动与调用方校验", IconName::Settings},
        [](Context &ui, DemoState &s) { DrawForms(ui, s.forms); }},
    ExamplePage{
        DemoPage::Navigation,
        {"navigation", "导航 · 菜单与标签", "NAVIGATION / NavigationMenu、Dropdown 与 Tabs", IconName::Menu},
        [](Context &ui, DemoState &s) { DrawNavigation(ui, s.navigation); }},
    ExamplePage{
        DemoPage::Pagination,
        {"pagination", "导航 · 分页", "PAGINATION / 页码、条数、跳页与自动简约", IconName::ChevronRight},
        [](Context &ui, DemoState &s) { DrawPaginationControls(ui, s.pagination); }},
    ExamplePage{DemoPage::Feedback,
                {"feedback", "反馈 · 页面状态", "FEEDBACK / Progress、Spinner、Loading、Empty 与 Alert",
                 IconName::Info},
                [](Context &ui, DemoState &s) { DrawStatus(ui, s.feedback); }},
    ExamplePage{
        DemoPage::Popovers,
        {"popovers", "浮层 · 提示与气泡", "POPOVER / Tooltip、Popover、自定义内容与嵌套", IconName::Folder},
        [](Context &ui, DemoState &s) { DrawPopoverControls(ui, s.popovers); }},
    ExamplePage{
        DemoPage::Overlays,
        {"overlays", "浮层 · 消息与弹窗", "OVERLAYS / API 消息、Dialog 与 ConfirmDialog", IconName::Warning},
        [](Context &ui, DemoState &s) { DrawOverlayControls(ui, s.overlays); },
        [](Context &ui, DemoState &s) { DrawOverlayDialogs(ui, s.overlays); }},
    ExamplePage{
        DemoPage::Workspace,
        {"workspace", "组合 · 工作空间", "COMPOSITION / 多个组件组成可操作的功能菜单", IconName::Grid},
        [](Context &ui, DemoState &s) { DrawWorkspace(ui, s.workspace); }},
    ExamplePage{
        DemoPage::Table,
        {"table", "数据 · 表格", "TABLE / 稳定行键、单选与多选、筛选、列宽和固定分页", IconName::Grid},
        [](Context &ui, DemoState &s) { DrawTableControls(ui, s.table); }},
};
static_assert(catalog.size() == DemoPageCount);
const auto pages = [] {
    std::array<Page, DemoPageCount> result{};
    for (size_t i = 0; i < result.size(); ++i)
    {
        assert(static_cast<size_t>(catalog[i].key) == i);
        result[i] = catalog[i].page;
    }
    return result;
}();
} // namespace
void DrawDemo(Context &ui, DemoState &state, const meldra::display::DisplayMetrics &display,
              std::optional<float> scrollTo)
{
    const auto build = GetBuildInfo();
    const std::string version =
        "v" + std::string(build.version) + "\nBuild " + std::to_string(build.revision);
    DrawMenu(
        ui, "VioletUI.Menu", pages, state.menu, display,
        [&](Context &context, int page) {
            assert(page >= 0 && page < DemoPageCount);
            if (state.lastDrawnPage != page)
            {
                ui.Runtime().Draw().ScrollToY(0);
                state.lastDrawnPage = page;
            }
            if (scrollTo)
                ui.Runtime().Draw().ScrollToY(ui.Scale().Px(*scrollTo));
            catalog[page].draw(context, state);
        },
        {.movable = state.layout.movable,
         .resizable = state.layout.resizable,
         .footerText = version,
         .pageScroll = state.menu.selectedPage != static_cast<int>(DemoPage::Table),
         .sidebarCollapsible = true,
         .sidebarCollapseLabel = "收起菜单",
         .sidebarExpandLabel = "展开菜单",
         .brandText = "VioletUI"},
        [&](Context &context) {
            const auto page = state.menu.selectedPage;
            if (page >= 0 && page < DemoPageCount && catalog[page].overlay)
                catalog[page].overlay(context, state);
        });
    // The full frame uses one consistent style; changes apply after all scopes have ended.
    if (state.style.pending)
    {
        ui.SetTheme(state.style.draft);
        state.style.pending = false;
    }
}
} // namespace violet_ui::example
