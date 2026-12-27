# VioletUI 0.16.0

**中文** | [English](README.en.md)

VioletUI 是 MeldraUI 的完整独立深色菜单产品，提供紫色强调、实例主题、基础控件、组合组件、菜单与浮层。普通使用只依赖公开 C++20 API，不需要包含 `imgui.h` 或调用原生帧函数。窗口、设备、提交、GPU 同步和 Present 由宿主负责。

0.15.0 新增自定义 Logo、品牌行与菜单图标，以及固定展开宽度的可折叠侧栏。窗口过窄时临时折叠并隐藏不可用按钮，保留调用方的手动偏好；品牌与导航默认留白为 24 LU。用法见[菜单品牌与折叠](#菜单品牌与折叠)。

0.16.0 优化表格选择查询与可测量自定义行裁剪，统一常规绘制，并复用文字、布局、输入和提交缓冲。迁移时注意：Table 内容回调直接修改选择会在下次调用呈现；变高行裁剪要求所有自定义列提供纯 cellMeasure，缺少测量时保持完整提交。详见[表格说明](docs/Table.md)。

## 快速入口

- 接入现有应用：[接入指南](docs/Integration.md)。
- 查询控件签名、Options 和默认值：[完整 API 索引](docs/api/index.md)。
- 复制组合模板：[用法与模板](docs/Usage.md)；可编译源码位于 `samples/recipes/`。
- 配置视觉：[主题](docs/Theme.md)；复杂交互：[消息与弹窗](docs/Overlays.md)、[分页](docs/Pagination.md)。
- 录入键盘、鼠标及组合键：[按键绑定](docs/Keybind.md)。
- 展示类型化记录、选择与分页：[表格](docs/Table.md)。
- 卡片自然高度、按行等高与瀑布流：[卡片布局](docs/Cards.md)。
- 让 AI 辅助使用：[VioletUI Skill](skills/violet-ui/SKILL.md)。

## 有哪些组件

| 分类 | 已实现内容 | 参数与默认值 |
|---|---|---|
| 基础 | Text、Icon、Button/IconButton/CloseButton、Avatar、Divider、Tag、Badge | [基础 API](docs/api/basic.md) |
| 表单 | Input、Textarea、InputNumber、Keybind、Switch、Slider、Checkbox/Radio、Segmented、ColorSwatch/ColorPicker/ColorField、选择组、Form/FormItem、Select | [表单 API](docs/api/forms.md) |
| 导航 | NavigationMenu/Group、Dropdown、Tabs/TabPane、Pagination | [导航 API](docs/api/navigation.md) |
| 数据 | Table、类型化列、稳定键选择与固定插槽 | [表格指南](docs/Table.md) |
| 容器 | Menu、Card（Auto/Fixed/Fill）/MeasureCard、通用 Grid/Masonry 布局、Scrollbar、Collapse/CollapseItem、布局适配 | [容器 API](docs/api/containers.md) |
| 反馈 | Progress、Spinner、Loading、Empty、Alert、Message、Tooltip | [反馈 API](docs/api/feedback.md) |
| 浮层 | Popover、Dialog、DialogActions、ConfirmDialog | [浮层 API](docs/api/overlays.md) |
| 配置 | Context、StyleScope、Theme、GetBuildInfo | [基础配置](docs/api/foundation.md) |
| 公共机制 | Runtime、输入/资源、盒模型、弹性布局、AutoResizer、无视觉容器与滚动 | [运行](docs/api/runtime.md) · [布局机制](docs/api/mechanisms.md) |

参数索引从公开头文件生成，包括完整重载、结构体字段、类型、默认值和原注释；不会把“建议实现”列为现有组件。[组件指南](docs/Components.md)解释组合关系，能力列表不表示所有控件都有完全相同的 Options 或返回值。

## 构建样例和演示

工作区根目录或独立源码包根目录执行：

```powershell
cmake -S . -B build/usage -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/usage --config Release --target VioletUI.Sample VioletUI.Recipes
./build/usage/bin/Release/VioletUI.Sample.exe
./build/usage/bin/Release/VioletUI.Recipes.exe
```

需要 CMake 3.24+、C++20；当前实际验证环境为 Windows x64 / Visual Studio 2022。两个程序是无窗口公开 API 客户程序：生成非空绘制帧并退出，用于验证接入和模板，不呈现可点击窗口。其他生成器的可执行文件子目录可能不同。

工作区的可视演示使用 `Build.cmd Release`、`RunDemo.cmd Dx11 Release`。VioletUI 提供 DX9、DX11、DX12、Vulkan 四后端和 16 页内容；仅源码包默认没有演示宿主，需要导出时选择 `--with-demos`。DX11/DX12 演示支持 `--warp`。工作区可执行文件的 `--page=10` 可定位分页页，`--page=15` 定位表格页，其他页见[演示目录](../../docs/Component-Demos.md)。


## CMake 接入

```cmake
# 在应用 CMake 中接入源码包根目录，而不是仅复制 include。
add_subdirectory(path/to/VioletUI-source violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

公开头前缀为 `violet_ui/`，C++ 命名空间为 `violet_ui`。默认产品目标不传播图形后端依赖；已有宿主可选用正式平台/提交模块，也可以自己消费 RenderFrame。把完整工作区作为子目录使用时，先按需要关闭内部演示和测试。不能把产品目录单独复制到任意工程而漏掉它的依赖闭包。

## 最小公开 API 用法

下面与 [samples/Frame.cpp](samples/Frame.cpp) 一致，可作为无图形设备的完整程序。固定显示参数仅为样例输入；真实宿主应从当前系统窗口采集 DPI、客户区和时间。

```cpp
#include <array>
#include <iostream>
#include <violet_ui/Layout.h>
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<violet_ui::Page, 1> pages{{{"main", "Controls", "Customer-owned data"}}};
    bool enabled = false;
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        violet_ui::DrawMenu(ui, "main", pages, state, info.display, [&](auto &, int) {
            violet_ui::Switch(ui, "enabled", enabled);
            namespace l = meldra::layout;
            l::Node action;
            action.preferred = violet_ui::MeasureButton(ui, "Save").preferred;
            action.spec.width = l::Dimension::Fixed(120);
            auto box = l::Box(action, {.box = {.margin = l::Insets::Uniform(ui.GetTheme().spacing.xxs),
                                               .padding = l::Insets::Uniform(ui.GetTheme().spacing.sm)}});
            const float width = ui.Scale().Lu(runtime.Draw().AvailablePx().x);
            l::Arrange(box, {0, 0, width, l::Measure(box, width).height});
            violet_ui::DrawLayout(ui, box, [&](size_t, const l::Rect &rect, meldra::Vec2) {
                violet_ui::Button(ui, "save", "Save", rect.width);
            });
        });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
```

真实每帧流程为：完整转发平台输入 → `BeginFrame` → `DrawMenu` → `End` → 应用 `hostEffects` → 提交 RenderFrame → Present。`DrawMenu` 已建立产品样式作用域，不需要再包同一层 StyleScope；独立控件要放在活动帧中的 StyleScope 与有效容器内。详细窗口/设备接入见[接入指南](docs/Integration.md)。

## 常用组合

| 场景 | 模板 | 注意事项 |
|---|---|---|
| 统一菜单外壳、页面、卡片 | [Menu.h](samples/recipes/Menu.h) | MenuState 跨帧保留；Card 大小传 LU |
| 设置表单 | [Settings.h](samples/recipes/Settings.h) | Form 负责联动，FormItem 组合标签/字段；measure 不绘制 |
| 颜色气泡、确认框、消息 | [Overlays.h](samples/recipes/Overlays.h) | 颜色立即生效；确认框在菜单 overlay 回调提交 |
| 分页与数据刷新意图 | [Pagination.h](samples/recipes/Pagination.h) | 调用方持有页码/总数，业务请求在绘制外执行 |
| 表格、筛选与选择 | [Table.h](samples/recipes/Table.h) | 父容器有界且不滚动；行键稳定；调用方切片分页并消费单元格请求 |

[samples/Recipes.cpp](samples/Recipes.cpp) 会组合并编译这些模板。模板中的 `saveRequested`、`applyRequested`、`refreshRequested` 是调用方状态示例：应用消费后清零，不由组件执行文件保存或网络请求。

## 参数和状态约定

- `ui` 是本产品 Context；Runtime 先创建后销毁。Context、MenuState、业务值都跨帧持有，UI 线程串行访问。
- `id` 与显示文案分开，在当前作用域内保持稳定且唯一。借用的 `span`、`string_view`、同步插槽上下文不能跨调用保存。
- `width/sizeLU` 使用 96 DPI 基准逻辑单位；0、负数继承标记和最小尺寸逐控件读取声明，不能统一当作 CSS 数值处理。
- Input 的可写缓冲区必须含零结尾。带 Options 的 Input 返回 changed/submitted/cleared；Button 返回激活，Slider/Select 返回实际值变化。
- Form 的 required/status/help/message 用来展示调用方状态，不提供规则校验、模型注册或自动保存。
- Popover 外宽包含 padding，内部用 `ContentWidth()`；ColorPicker 不自带浮层或完成按钮；ColorField 提供可见当前颜色的字段与浮层，见[颜色控件参数](docs/Colors.md)。Dialog 打开时在菜单内居中，失焦保留打开状态；模态输入范围为所属 Runtime。
- Card/Dialog 的头尾固定，正文独立滚动；公共滚动条默认 hover 显示、4 LU，内部固定预留 8 LU 轨道区域，正文自动避让。
- Table 的 `height=0` 填满有界父区域，只有正文纵向滚动、表头横向同步；自动列按权重分配剩余宽度并遵守最小/最大值，放不下时横向溢出。调用方用稳定键持有单选/多选，本页全选保留跨页键。明确插槽高度或纯测量避免自然高度的一帧收敛，插槽只执行一次且不执行业务。详见[表格指南](docs/Table.md)。

## 菜单品牌与折叠

默认仍是图标栏。设置 `MenuOptions::sidebarCollapsible=true` 后使用带文字的侧栏：展开宽度由项目通过 `sidebarExpandedWidth` 指定（默认 200 LU），折叠宽度来自 `Theme.components.menu.railWidth`（默认 88 LU，并保留图标最小空间）。改变窗口大小只触发折叠，不按窗口比例挤压侧栏。

导航独立滚动；折叠按钮固定在导航下方、版本信息上方，隐藏版本信息也保留按钮。按钮文案可用 `sidebarCollapseLabel/sidebarExpandLabel` 本地化。`sidebarAutoCollapse=true` 时，低于 `sidebarBreakpoint`（默认 760 LU），或展开后无法保留 `minimum.width` 在图标栏模式下的正文宽度时，临时折叠；此时隐藏展开按钮并归还导航空间。窗口恢复后回到手动偏好。

`MenuState::sidebarCollapsed` 只保存手动偏好，调用方跨帧持有；需要重启后保留时由项目写入自己的设置。自动折叠不覆盖它，也不改变窗口 Placement 或页面选择。手动按钮释放后更新偏好，下一帧切换布局；插槽不重放。

默认品牌区使用紧凑横排；设置 `brandText` 显示名称，`brandIconSlot` 自定义 Logo。Logo 对齐导航图标列，折叠后居中；品牌行与导航之间使用主题 `spacing.xl` 分区留白，默认为 24 LU，展开和折叠时一致。

`brandSlot(Context&, widthLU, heightLU, collapsed)` 可覆盖整行，在带内边距和裁剪的固定顶部区域执行一次，可按折叠状态选择完整品牌或紧凑 Logo；传入宽高已扣留白。`Page::iconSlot` 使用与独立 NavigationMenu 相同的 `NavigationIconSlot`：只通过 Canvas 在已缩放、裁剪的屏幕像素矩形中画矢量图或 Runtime 注册的图片，使用传入 tint 继承状态颜色与透明度，不提交控件或输入项。`Page` 包含回调，使用 `const` 而非 `constexpr` 数组。完整可编译组合见 [Menu 模板](samples/recipes/Menu.h)。

## 修改样式

```cpp
// 在本实例所有 StyleScope 之外，修改副本后整体替换。
auto theme = ui.GetTheme();
theme.palette.primary = meldra::Rgba8(135, 145, 250, 255);
theme.spacing.md = 12;
ui.SetTheme(theme);
```

主题属于当前产品 Context；基础值 → 语义/组件覆盖 → 当前调用 Options。显式覆盖保留，清除 optional 覆盖恢复继承。系统 DPI 自动采集且只缩放一次，不额外提供应用分辨率或缩放开关。配置范例见[主题指南](docs/Theme.md)。

## AI 使用资料

本产品提供独立 [skills/violet-ui](skills/violet-ui/SKILL.md)：入口按任务选择 API 分组，references 包含参数和约定，assets 包含已编译模板及最小 CMake 工程。把整个目录复制到 AI 工具支持的 Skill 目录，保留结构；可通过 `$violet-ui` 指定使用。Skill 仅是使用资料，不包含产品实现，也不授权发布或其他外部操作。

模板工程需指定匹配版本源码包或工作区：

```powershell
cmake -S products/VioletUI/skills/violet-ui/assets -B build/skill-violet -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-violet --config Release
```

以上命令的路径从源码包/工作区根计算；在别处安装 Skill 后，`-S` 改为其 assets 的真实位置。API 快照记录在 Skill 的 `references/source-manifest.json`；发现版本不同时，AI 应先查实际包内公开头文件。

## 源码交付与维护

`include/violet_ui/` 为公开接口；`src/` 按职责拆分实现；`samples/` 为客户 API 程序与模板；`examples/` 是内部可视演示；`docs/` 和 `skills/` 提供使用资料；`assets/` 带中文字体和 OFL 原始声明。

`product.json` 声明版本及导出依赖闭包。`tools/ExportProduct.py VioletUI` 默认导出 UI、依赖、说明和本产品 Skill；`--with-integrations` 加正式接入，`--with-demos` 加宿主，不带另一产品。包内不联网、不回退工作区，附 SHA-256 清单。

维护者在完整工作区运行 `python -B tools/UpdateUsageSkills.py VioletUI`，再用 `--check` 检查 API 覆盖和快照同步；这不是客户构建的前置步骤。GetBuildInfo 的 revision 仅是当前构建目录内的变化计数，不替代基础发布版本。

当前只有 ImGui UI 引擎，尚未保证所有驱动和混合 DPI 机器的逐像素视觉一致。项目自有代码采用根 MIT LICENSE；[第三方声明](../../THIRD_PARTY_NOTICES.md)按实际包含内容适用。
