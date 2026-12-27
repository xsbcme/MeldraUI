# SlateUI 0.5.0

**中文** | [English](README.en.md)

SlateUI 是独立浅色、偏方形风格的架构验证产品，提供 Button、Input、Select、Card、Menu 五类组件。它不是完整第二组件库，不依赖另一套产品，也不会因为使用同一 Runtime 就自动获得其他产品的控件。

0.5.0 统一使用所属 Runtime 的绘制入口，并复用公共布局、输入与提交缓冲；保持当前五类组件的架构验证范围。

## 快速入口

- [接入指南](docs/Integration.md)：帧、系统输入、资源和宿主边界。
- [完整参数索引](docs/api/index.md)：从实际公开头文件生成的重载、类型和默认值。
- [组合模板](docs/Usage.md)：菜单、主题、卡片、输入与选择。
- [独立使用 Skill](skills/slate-ui/SKILL.md)：供 AI 查找真实能力与模板。

## 当前可用 API

| 组件 | 用法与状态 | 能力边界 |
|---|---|---|
| Button | `Button(ui,id,text,ButtonOptions)`；width 默认 100，selected 默认 false；返回激活 | 不支持另一产品的宽度/primary 便捷重载 |
| Input | `Input(ui,id,span<char>,width)`；返回实际编辑变化 | 缓冲区可写且零结尾；没有 InputResult、placeholder 或 clearable Options |
| Select | `Select(ui,id,items,optional<int>&,width=0)`；支持禁用选项 | 没有 SelectOptions；value/id 应唯一 |
| Card | `Card(ui,id,title,sizeLU,body)` | 固定标题与可滚动正文，没有 CardSlots/CardOptions |
| Menu | Page 只有 id/title；MenuState 持有页面和 Placement | DrawMenu 没有 MenuOptions、overlay 回调或 footerText |
| Context/StyleScope/Theme | 实例配置与样式生命周期 | 使用本产品 Palette 和简单尺寸值，不能套用另一产品 Theme 结构 |

具体签名见[基础](docs/api/basic.md)、[容器](docs/api/containers.md)和[配置](docs/api/foundation.md)。目前没有 Form、Text 组件、ColorPicker、Popover、Dialog、Message 或 Pagination；需要新增时应单独实现本产品视觉，不能偷偷引入另一产品。

## 构建与运行

工作区根目录或独立源码包根目录执行：

```powershell
cmake -S . -B build/usage -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/usage --config Release --target SlateUI.Sample SlateUI.Recipes
./build/usage/bin/Release/SlateUI.Sample.exe
./build/usage/bin/Release/SlateUI.Recipes.exe
```

需要 CMake 3.24+ 和 C++20；当前验证环境是 Windows x64 / Visual Studio 2022。两个样例是无窗口 API 程序，只验证生成绘制帧；其他生成器的可执行文件目录可能不同。

可视演示目标仅为 `SlateUI.Demo.Dx11`，包含两页；在工作区构建后运行 `build/vs2022/bin/Release/SlateUI.Demo.Dx11.exe`。`--with-integrations` 可附四个正式图形提交器，仍不代表已有 SlateUI 的四套可视演示。

## 接入应用

```cmake
add_subdirectory(path/to/SlateUI-source slate-source)
target_link_libraries(MyApplication PRIVATE SlateUI::SlateUI)
```

添加源码包根目录，或在已配置依赖的工作区链接目标；仅复制产品 include 不足以完成接入。公开头为 `slate_ui/...`，命名空间为 `slate_ui`，不会向普通客户目标传播原生 UI 或图形后端类型。

## 最小公开 API 程序

以下与 [samples/Frame.cpp](samples/Frame.cpp) 一致。固定系统显示参数仅用于无窗口验证，真实宿主应自动提供当前窗口的数据。

```cpp
#include <array>
#include <iostream>
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>
#ifdef IMGUI_VERSION
#error Public product headers must keep the UI engine private.
#endif
int main()
{
    meldra::Runtime runtime;
    slate_ui::Context ui(runtime);
    slate_ui::MenuState state;
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::array<slate_ui::Page, 1> pages{{{"main", "Controls"}}};
    for (int n = 0; n < 3; ++n)
    {
        auto frame = runtime.BeginFrame(info);
        slate_ui::DrawMenu(ui, "main", pages, state, info.display,
                           [&](auto &, int) { slate_ui::Button(ui, "save", "Save"); });
        auto output = frame.End();
        if (n == 2)
        {
            std::cout << output.VertexCount() << " vertices\n";
            return output.VertexCount() ? 0 : 1;
        }
    }
}
```

宿主每帧先完整转发输入，再 BeginFrame → DrawMenu → End → 应用 hostEffects → 提交绘制帧 → Present。Runtime 活得比 Context 更久，Context/MenuState 和业务数据跨帧持有。DrawMenu 内部管理 StyleScope，独立控件需样式作用域与有效容器。

## 设置菜单模板

[Menu.h](samples/recipes/Menu.h) 将菜单与 Card 组合；[Settings.h](samples/recipes/Settings.h) 用公开 Drawing.Text 画标签，再组合 Input、Select 和 Button。两者由 [Recipes.cpp](samples/Recipes.cpp) 一起编译。

`saveRequested` 仅表示调用方请求；应用在绘制外处理并清零。组件本身不执行保存、请求数据或规则校验。所有 ID 稳定且与文案分离，借用 span/string_view/插槽不跨同步调用保存。

## 修改本产品主题

```cpp
// 本实例没有活动 StyleScope 时替换。
auto theme = ui.GetTheme();
theme.palette.accent = meldra::Rgba8(20, 125, 145, 255);
theme.radius = 3;
ui.SetTheme(theme);
```

公开 Theme 包含 palette、fontSize、gap、padding、radius、controlHeight、borderWidth、menuWidth/menuHeight/railWidth，以及 hovered/pressed/selected 可选颜色。参数都归本产品，尺寸为 LU；系统 DPI 自动换算一次。Card 的 sizeLU 不能直接传 AvailablePx 像素值。

## AI 使用资料

把整个 [skills/slate-ui](skills/slate-ui/SKILL.md) 目录复制到支持的 Skill 目录，保持 references/assets/agents 的结构，可通过 `$slate-ui` 指定使用。Skill 会明确哪些控件不存在，避免 AI 生成不可编译的接口或跨产品依赖；本身不包含 UI 实现，也不授权发布操作。

```powershell
cmake -S products/SlateUI/skills/slate-ui/assets -B build/skill-slate -DMELDRA_UI_SOURCE_DIR="${PWD}"
cmake --build build/skill-slate --config Release
```

从工作区/包根执行；Skill 单独安装后调整 `-S` 为实际 assets 目录。模板工程依赖匹配版本的源码包。参数来源摘要位于 Skill 的 `references/source-manifest.json`，版本不同时应以实际公开头文件为准。

## 目录、资源与交付

`include/slate_ui/` 为公开 API，`src/` 为本产品实现，`samples/` 为 API 程序与模板，`examples/` 为 DX11 演示，`docs/`/`skills/` 为使用资料。产品不附带其他产品的中文字体；需要中文时由调用方通过 Runtime.AddFont 注册自己的合法字体。

`product.json` 声明版本与闭包，默认源码包附本产品 Skill 和公开共享机制、不含另一产品；`--with-integrations` 加正式接入，`--with-demos` 加本产品 DX11 演示。默认包离线构建，带逐文件 SHA-256 摘要。

维护者在完整工作区运行 `python -B tools/UpdateUsageSkills.py SlateUI` 或 `--check` 更新/检查资料，客户构建无需这些工具。当前只有 ImGui UI 引擎，Windows x64 已验证；项目自有代码采用根 MIT LICENSE；[第三方声明](../../THIRD_PARTY_NOTICES.md)按随附范围适用。
