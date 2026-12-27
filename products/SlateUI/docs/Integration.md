# SlateUI 架构验证接入

**中文** | [English](Integration.en.md)

SlateUI 0.4.0 是独立浅色产品的小型架构验证，当前只提供 Button、Input、Select、Card 和菜单，不代表完整第二组件库。不链接 VioletUI，也不从其源码继承组件。

C++20/CMake 3.24，链接 SlateUI::SlateUI 即可。产品公开头不传播 ImGui，Context 显式借用 meldra::Runtime；Runtime 拥有 UI 会话、输入、字体、图片和帧，客户拥有窗口、设备、提交和 Present。

```cpp
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>

meldra::Runtime runtime;
slate_ui::Context ui(runtime);
slate_ui::MenuState state;
constexpr slate_ui::Page pages[]={{"main","Main"}};
// 系统自动提供 metrics 和 deltaSeconds，输入事件写入 runtime.Input()。
auto frame=runtime.BeginFrame({metrics,deltaSeconds});
slate_ui::DrawMenu(ui,"main",pages,state,metrics,[&](auto &context,int){
    slate_ui::Button(context,"save","Save");
});
auto output=frame.End(); // 交给客户提交器，或所附可选 adapter。
```

Runtime 必须先于 Context 创建、后于其销毁；仅 UI 线程使用，FrameScope.End 一次，异常自动取消。字体在帧外 runtime.AddFont 注册，构造 Context 时传 FontHandle；中文需注册包含中文字形的字体。图片采用 CPU RGBA8 ImageHandle。Canvas/Drawing/ItemRef 仅本帧有效，RenderFrame 拥有快照可保留。

Theme 使用 meldra::Color/Rgba8 和 LU 尺寸，在本实例 StyleScope 外 SetTheme。ID 与文案独立，Input 使用可写零结尾缓冲区，Select 使用调用方 optional<int>；Card 尺寸为 LU、标题固定、正文独立滚动。系统 DPI 自动适配，分辨率变化只改变空间。

菜单和 Card 内容可通过 `runtime.Painter()` 自绘，配合 `Draw().ReservePx()` 预留空间；`BackgroundCanvas()` 绘制客户区背景。图元组合与 `AddTriangles()` 网格共用 RenderFrame，Canvas 不自动添加点击、拖拽或焦点。单位、生命周期、示例及 GPU 扩展边界见包内 [UiCore 自定义绘制](../../../shared/UiCore/README.md)与 [UiRuntime](../../../shared/UiRuntime/README.md)。

MELDRA_UI_BUILD_SAMPLES=ON 编译不依赖图形设备的 SlateUI.Sample。默认源码包只带 UI，--with-integrations 带正式 Win32/DX9/DX11/DX12/Vulkan 接入，--with-demos 再带 SlateUI 的 DX11 比较演示；不存在其他产品。

可选接入与资源同步契约见包内[架构](../../../docs/Architecture.md)；客户自己提供设备、窗口和 Present。提交器 ResetResources/销毁前先等待相关 GPU 提交完成。当前只有 ImGui UI 引擎，完全移除它需要实现私有引擎契约并替换所选提交器的私有实现。

`--with-integrations` 同时提供 `MeldraUI.Hosting.Win32Overlay` 静态库。业务项目显式链接它，传入已有 Runtime 并在 `Win32Overlay::Draw` 回调中组合菜单，即可获得独立的 D3D11/DirectComposition 透明叠加层；默认置顶、零接触鼠标穿透并铺满主显示器工作区，`clickThrough=false` 可接收输入。不链接该目标时没有窗口或图形依赖；用法与边界见[叠加层宿主说明](../../../integration/hosting/Win32Overlay/README.md)。

## 公共盒模型

布局使用统一 border-box 语义；Spec.box 提供 margin/border/padding，Node.box 提供四层已排布矩形。Measure 返回包含 margin 的外占位，Arrange 接收外占位。旧 Spec.padding 迁为 Spec.box.padding，旧 Node.rect 迁为 Node.box.border。嵌套 DrawLayout 使用 LayoutAnchor::Border 防止外边距重复，完整契约及可组合示例见包内[盒模型](../../../docs/Box-Model.md)。组件内部已计入的边距不在外部叶节点重复添加。
