#include "LayoutExamples.h"
#include <algorithm>
#include <string>
#include <violet_ui/Layout.h>
#include <violet_ui/Widgets.h>
#include <violet_ui/components/FormItem.h>
namespace violet_ui::example
{
using namespace meldra::layout;
void LayoutPrimitives(Context &ui)
{
    ui.Runtime().Draw().PushWrap(0);
    const float width = ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x);
    const float buttonHeight = MeasureButton(ui, "示例").preferred.height;
    const auto &theme = ui.GetTheme();
    Text("盒模型：margin → border → padding → content；两侧按 1:2 分配剩余宽度", true);
    Node weighted = Row({}, {.gap = theme.spacing.md});
    for (float weight : {1.f, 2.f})
    {
        Node button;
        button.preferred = {32, buttonHeight};
        weighted.children.push_back(
            Box(button, {.width = Dimension::Fill(weight, 32 + 2 * (theme.spacing.xs + theme.border.width)),
                         .box = {.margin = Insets::Uniform(theme.spacing.xxs),
                                 .border = Insets::Uniform(theme.border.width),
                                 .padding = Insets::Uniform(theme.spacing.xs)}}));
    }
    Arrange(weighted, {0, 0, width, Measure(weighted, width).height});
    DrawLayout(ui, weighted, [&](size_t i, const Rect &, meldra::Vec2 size) {
        const auto p = ui.Runtime().Draw().CursorPx();
        auto draw = ui.Runtime().Painter();
        draw.AddRectFilled(p, {p.x + size.x, p.y + size.y}, theme.palette.primary);
        const auto &boxes = weighted.children[i].box;
        const meldra::Vec2 inner{p.x + ui.Scale().Px(boxes.padding.x - boxes.border.x),
                                   p.y + ui.Scale().Px(boxes.padding.y - boxes.border.y)};
        draw.AddRectFilled(
            inner,
            {inner.x + ui.Scale().Px(boxes.padding.width), inner.y + ui.Scale().Px(boxes.padding.height)},
            theme.palette.control);
        ui.Runtime().Draw().PushId(static_cast<int>(i));
        DrawLayout(
            ui, weighted.children[i],
            [&](size_t, const Rect &, meldra::Vec2 size) {
                Button(ui, "weighted", i == 0 ? "1 份" : "2 份", ui.Scale().Lu(size.x));
            },
            meldra::layout::LayoutAnchor::Border);
        ui.Runtime().Draw().PopId();
    });
    for (bool flexible : {false, true})
    {
        ui.Runtime().Draw().PushId(flexible ? "flexible-space" : "fixed-space");
        Text(flexible ? "FlexibleSpacer：空白占据剩余空间" : "Spacer：两项之间增加 20 LU 空白", true);
        Node row;
        row.kind = Kind::Row;
        row.spec.gap = 4;
        Node button;
        button.spec.width = Dimension::Fixed(56);
        button.preferred = {56, buttonHeight};
        row.children = {button, flexible ? FlexibleSpacer() : Spacer(20), button};
        Arrange(row, {0, 0, width, buttonHeight});
        DrawLayout(ui, row, [&](size_t i, const Rect &, meldra::Vec2 size) {
            if (i == 1)
                return;
            Button(ui, i == 0 ? "left" : "right", i == 0 ? "左侧" : "右侧", ui.Scale().Lu(size.x));
        });
        ui.Runtime().Draw().PopId();
    }
    ui.Runtime().Draw().PopWrap();
}
void DrawLayoutExamples(Context &ui, LayoutExamplesState &state)
{
    Form(ui, "form", {}, [&](FormContext &form) {
        FormItem(form, "movable", "允许整体移动", [&](float) { Switch(ui, "value", state.movable); });
        FormItem(form, "resizable", "允许调整大小", [&](float) { Switch(ui, "value", state.resizable); });
        FormItem(form, "width", "预览区域宽度",
                 [&](float w) { Slider(ui, "value", state.previewWidth, 180, 760, w); });
        FormItem(form, "gap", "子项间距", [&](float w) { Slider(ui, "value", state.gap, 0, 30, w); });
        FormItem(form, "vertical", "纵向排列", [&](float) { Switch(ui, "value", state.vertical); });
        Divider(ui);
        float width = std::min(state.previewWidth, ui.Scale().Lu(ui.Runtime().Draw().AvailablePx().x));
        Node root;
        root.kind = state.vertical ? Kind::Column : Kind::Row;
        root.spec.wrap = !state.vertical;
        root.spec.gap = static_cast<float>(state.gap);
        root.spec.box.padding = {12, 12, 12, 12};
        for (int i = 0; i < 4; ++i)
        {
            Node box;
            box.kind = Kind::Column;
            box.spec.gap = 8;
            box.spec.box.padding = {10, 10, 10, 10};
            box.spec.width = Dimension::Fixed(140);
            box.spec.height = Dimension::Fixed(86);
            Node a;
            a.preferred = {100, 20};
            Node b;
            b.preferred = {100, 26};
            box.children = {a, b};
            root.children.push_back(box);
        }
        Size measured = Measure(root, width);
        Arrange(root, {0, 0, width, measured.height});
        auto origin = ui.Runtime().Draw().CursorPx();
        ui.Runtime().Painter()->AddRectFilled(
            origin, {origin.x + ui.Scale().Px(width), origin.y + ui.Scale().Px(measured.height)},
            ui.GetTheme().palette.background, ui.Scale().Px(ui.GetTheme().radii.lg));
        DrawLayout(ui, root, [&](size_t i, const Rect &rect, meldra::Vec2 size) {
            auto pos = ui.Runtime().Draw().CursorPx();
            ui.Runtime().Painter()->AddRectFilled(pos, {pos.x + size.x, pos.y + size.y},
                                                  ui.GetTheme().palette.control,
                                                  ui.Scale().Px(ui.GetTheme().radii.xs));
            ui.Runtime().Draw().PushId(static_cast<int>(i));
            DrawLayout(
                ui, root.children[i],
                [&](size_t child, const Rect &, meldra::Vec2) {
                    if (child == 0)
                        Text("嵌套 Column " + std::to_string(i + 1), true);
                    else
                        Button(ui, "sample", "示例按钮", 100, i == 0);
                },
                meldra::layout::LayoutAnchor::Border);
            ui.Runtime().Draw().PopId();
            (void)rect;
        });
        ui.Runtime().Draw().Gap();
        ui.Runtime().Draw().PushWrap(0);
        Text("外层 Row 管理换行与间距；每个子项内部是独立 Column。预览宽度仅用于展示布局，不改变系统缩放。",
             true);
        ui.Runtime().Draw().PopWrap();
        Divider(ui);
        LayoutPrimitives(ui);
    });
}
} // namespace violet_ui::example
