# VioletUI 源码接入

**中文** | [English](Integration.en.md)

VioletUI 0.16.0 提供独立菜单、组件和布局。客户只接触本项目 API：Runtime 内部管理 UI 会话和帧，客户管理窗口、设备、命令提交与 Present。普通接入不包含 imgui.h，也不调用原生帧函数。

## 构建

要求 C++20、CMake 3.24。包内附锁定引擎源码和依赖，构建无需联网。链接产品不会传递 Windows/DX/Vulkan 头文件、宏和库。

```cmake
add_subdirectory(path/to/package violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

开发工作区默认有比较演示，可通过 MELDRA_UI_BUILD_DEMOS=OFF、BUILD_TESTING=OFF 关闭；MELDRA_UI_BUILD_SAMPLES=ON 可编译仅依赖公开 API 的 VioletUI.Sample。samples/Frame.cpp 不创建图形设备，演示取得标准绘制帧。

## 最小运行契约

```cpp
#include <violet_ui/Menu.h>
#include <violet_ui/Widgets.h>

// 创建一次，按反序销毁；调用方持有业务值。
meldra::Runtime runtime;
// 中文字体：在帧外读取包内 OTF 为 span<const std::byte>，runtime.AddFont(bytes) 会复制内存。
// auto font = runtime.AddFont(fontBytes, 15);
violet_ui::Context ui(runtime); // 可选第二参数 FontHandle；完全空句柄表示默认字体。
violet_ui::MenuState menu;
bool enabled = true;
const violet_ui::Page pages[] = {{"general", "General", "Settings"}};

// 每帧，metrics 来自系统窗口；不提供应用内手动缩放设置。
meldra::FrameInfo info{metrics, deltaSeconds};
auto frame = runtime.BeginFrame(info);
violet_ui::DrawMenu(ui, "main", pages, menu, metrics,
    [&](auto &context, int) { violet_ui::Switch(context, "enabled", enabled); });
auto output = frame.End();
// 把 output 提交给所选 renderer 或客户自有引擎，随后由客户 Present。
```

BeginFrame 前把平台事件写入 runtime.Input()：Pointer 为客户区绘制像素、Button 为 0..4、Wheel 为滚轮增量、Keyboard 为中立 Key、Text 为 UTF-8、Focus 为应用焦点。所有输入始终完整转发，不能依据上一帧 capture 状态丢掉输入。End 返回的 hostEffects 供宿主决定业务输入是否继续处理，并提供光标和 IME 位置。

Runtime、Context、平台接入均在同一 UI 线程使用。Runtime 必须活得更久；同一线程不允许重叠两个活动 Runtime 帧。End 只执行一次；回调抛异常时 FrameScope 负责取消，调用方在运行边界捕获异常。Context/MenuState 不要每帧重新创建。

## 使用可选 Win32 和图形接入

导出 --with-integrations 会包含平台与四个正式提交器，不含内部 demo。--with-demos 额外附带演示宿主；默认包仅 UI。包内根 CMake 自动添加所附接入模块；在工作区自行 add_subdirectory 对应模块也可。

```cpp
#include <meldra/platforms/Win32.h>
#include <meldra/renderers/Dx11.h>

// hwnd/device/commands 由客户创建；Runtime 先于 platform 构造。
meldra::platforms::Win32 platform(runtime, hwnd);
meldra::renderers::Dx11 renderer(device, commands);
// WndProc: platform.ProcessMessage(message, wParam, lParam);
// 每帧：
auto info = platform.Frame(); // 自动 DPI、客户区/工作区、时间和系统输入状态。
auto frame = runtime.BeginFrame(info);
// DrawMenu(..., info.display, ...);
auto output = frame.End();
platform.Apply(output.hostEffects);
// 先由客户绑定 render target/准备命令，再提交：
renderer.Render(output);
// Present 及窗口缩放/设备恢复由客户负责。
```

DX9 借用设备，提供 Invalidate/Recreate；DX11 借用设备与上下文；DX12 接收设备、队列、SRV heap、目标格式、在途帧数及描述符分配/释放函数，Render 借用命令列表；Vulkan 接收实例/设备/队列/兼容 render pass 和图像数，Render 借用命令缓冲。各提交器不创建客户交换链。具体参数以各后端公开头为准。

DX11/DX12 默认使用内置预编译字节码，也支持宿主成对注入程序；Vulkan 支持外部 descriptor pool、SPIR-V 和按实例函数来源。具体契约见带接入模块包的 `integration/renderers/README.md`。宿主线程队列、库内工作线程及关闭排空契约见 `integration/execution/README.md`。

提交器消费中立 RenderFrame，私有复用官方提交实现。客户自有 renderer 可以只依赖 UiCore，自行上传 texture.pixels，按批次裁剪、索引和顶点偏移提交。网格索引为 uint32，颜色为直通透明度 RGBA8，framebufferScale 单独作用于裁剪与目标尺寸。不得保留借用的原生指针或穿透 GPU 回调。

ResetResources、DX9 Invalidate/Recreate 以及 renderer 销毁前，客户必须完成相关 GPU 提交；不要在 GPU 仍使用纹理时释放缓存。大量动态图片可在安全同步点重置。多帧并发由客户调度和各 adapter 的 framesInFlight 配置约束；本演示不替客户实现通用 fence 系统。

## 可选独立叠加层静态库

`--with-integrations` 同时带 `MeldraUI.Hosting.Win32Overlay` 静态库，供只需要独立透明 HUD 的业务项目显式选择；不链接它时产品仍只传播 UI 与 Runtime 依赖。它拥有顶层 HWND、D3D11 设备、DirectComposition composition 交换链和 DX11 提交器，借用调用方的 Runtime：

```cpp
#include <meldra/hosting/Win32Overlay.h>

meldra::hosting::Win32OverlayOptions options;
options.title = L"Inventory HUD";
options.x = 80;
options.y = 80;
options.width = 480;
options.height = 180;
meldra::hosting::Win32Overlay overlay(runtime, options); // runtime 必须先构造、后销毁
while (overlay.Draw([&](const meldra::hosting::Win32OverlayFrame &frame) {
    // Draw 已管理 Runtime 帧；这里用 frame.runtime 与 frame.display 提交本帧内容。
}))
{
}
```

默认 `topMost=true`、`clickThrough=true`：`WS_EX_NOREDIRECTIONBITMAP` 去掉 GDI 重定向表面，分层样式只负责跨进程鼠标穿透，预乘 Alpha 交换链交给 DWM 合成。宽高同时为 0 时铺满主显示器工作区。`options.clickThrough=false` 允许窗口激活并通过私有 Win32 绑定接收输入；空回调仍呈现透明帧。`RequestClose()` 可从其他线程调用。当前只实现 D3D11 硬件后端，不自动回退 WARP 或恢复设备丢失，普通顶层窗口不能覆盖真独占全屏；完整选项、同步与边界见[叠加层宿主说明](../../../integration/hosting/Win32Overlay/README.md)。

## 尺寸、图片和生命周期

所有组件尺寸及 Card 的 sizeLU 使用 96 DPI 基准逻辑单位，DrawLayout 回调的 Rect 为 LU、size 为绘制像素；传回 Card 前用 ui.Scale().Lu() 换算。系统 DPI 决定可读尺寸，分辨率只改变可用空间；不足时重排/滚动，不把整菜单按分辨率放大。

```cpp
// CPU RGBA8 字节由调用方读取，Runtime 复制并注册；句柄不可跨 Runtime。
auto image = runtime.AddImage(width, height, rgbaBytes);
violet_ui::Avatar(ui, "avatar", "AB", {.texture = image});
// 更新和移除后，已结束的旧 RenderFrame 仍保留自己的纹理版本。
runtime.UpdateImage(image, updatedBytes);
runtime.RemoveImage(image);
```

Canvas/Drawing 通过 runtime.Painter()/Draw() 取得，只有所属帧内有效。Canvas 的坐标为绘制像素；公开 Draw 提供占位、文字、ID、禁用和换行辅助。ItemRef 只在当前帧有效；RenderFrame 则拥有网格和纹理快照，可在下一帧及 Runtime 销毁后保留。当前图片只提供 CPU RGBA8，尚无 GPU 原生纹理导入接口。

自定义绘制可嵌入菜单或 Card 内容：`Painter()` 绘制当前窗口，`Draw().ReservePx()` 预留布局；全客户区背景使用 `BackgroundCanvas()`。Logo/菜单图标可使用各自绘图插槽。图元组合与 `AddTriangles()` 自定义网格均走现有提交链路；Canvas 不自动提供点击、拖拽或焦点。示例、单位及扩展边界见包内 [UiCore 自定义绘制](../../../shared/UiCore/README.md)与 [UiRuntime](../../../shared/UiRuntime/README.md)。

独立控件可在 FrameScope 内使用 StyleScope，组合 meldra::containers::ContainerRuntime(runtime) 与 WindowContainer/ChildContainer；无视觉容器用法见[公共容器](../../../docs/Containers.md)。不依赖 DrawMenu 的固定页面或宿主原生窗口。

## 组件和状态

widgets 逐项提供 Button、Switch、Input、InputNumber、Slider、ColorSwatch/ColorPicker、Text、Avatar、Checkbox/Radio 等；Widgets.h 仅便捷汇总。components 提供 Form/FormItem、ColorField、Select/Dropdown、Popover、Dialog/ConfirmDialog、Message、Pagination 等；containers 提供 Card/Menu/Scrollbar。完整职责见 Components.md 与包内[组件规范](../../../docs/Component-Standards.md)。

- ID 与文案独立，动态列表使用业务稳定 ID。业务值由调用方持有，bool 表示激活或实际变化；InputResult 区分编辑、提交和清空。
- Input 的可写 span 必须含零结尾；InputNumber 支持边界、精度、只读/禁用、步进与 Enter 提交；Slider 支持指针和键盘，连续浮点不按显示小数强制取整。
- Form 管标签布局、间距和禁用联动，FormItem 组合字段；不注册全局业务模型。measure 纯粹，内容只执行一次。
- ColorPicker 是内嵌 SV/色相/透明度和数值输入，可放入 Popover，自身不创建浮层。拖动立即写入，HEX/通道文本在 Enter 或失焦校验提交，不需要完成按钮。ColorField 已封装可见当前值的字段与 Popover，参数见[颜色控件](Colors.md)。
- Popover 外框宽度包含 padding，ContentWidth 为正文 LU；可移除产品表面。Select/Dropdown 复用所属浮层机制。
- Card/Dialog 头尾固定、正文独立滚动。公共 Scrollbar 默认 4 LU、hover 显示，内部固定预留 8 LU 轨道区域，正文自动避让；产品只提供颜色。
- ui.Messages().Info/Success/Warning/Error 可在 UI 线程帧外调用；最多三条，超限立即移除最旧。DrawMenu 自动提交消息。
- Dialog 在 DrawMenu 最后的 overlay 回调提交，每次打开在菜单内居中，可拖动；应用失焦保留打开状态。模态输入作用于该 UI Runtime。
- Pagination 数据由调用方持有；窄空间自动简约，恢复后完整显示，不请求业务数据。

主题入口为 ui.GetTheme()/SetTheme()；颜色使用 meldra::Rgba8，尺寸保持 LU。帧外、当前实例 StyleScope 之外替换，下一帧使用新配置。详见 Theme.md；弹窗/消息详见 Overlays.md，分页详见 Pagination.md。

## 从 0.9 迁移

Context(font) → Context(runtime, fontHandle)；RegisterFont → runtime.AddFont；ImVec2/ImU32/IM_COL32 → Vec2/Color/Rgba8；原生纹理 → runtime.AddImage 的 ImageHandle；Card 的像素尺寸改为 LU。删除客户原生上下文、NewFrame/Render 与直接原生绘图；统一使用 FrameScope、Canvas/Drawing 或产品组件。不要将同一 UI 重复提交到两套帧循环。

高级客户复用自有 ImGui 源码目标时可设置 MELDRA_UI_IMGUI_TARGET；配置会解析 CMake alias 并为实际源码目标应用本项目私有 ABI。必须同版本/配置，预编译 imported 目标不接受重新配置；与任意外部 ImGui 二进制的符号共存未提供兼容保证。普通客户无需此入口。

## 导出

```text
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.16.0
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.16.0-integrations --with-integrations
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.16.0-demos --with-demos
```

每个目标目录必须不存在。包仅含本产品及其依赖闭包，附 source-manifest.json 和 ZIP 摘要，禁止回退工作区或自动下载依赖。当前仅有 ImGui UI 引擎；完全替换 UI 引擎和替换图形提交的边界见包内[引擎隔离](../../../docs/Engine-Isolation-Design.md)。

## 公共盒模型

布局使用统一 border-box 语义；Spec.box 提供 margin/border/padding，Node.box 提供四层已排布矩形。Measure 返回包含 margin 的外占位，Arrange 接收外占位。旧 Spec.padding 迁为 Spec.box.padding，旧 Node.rect 迁为 Node.box.border。嵌套 DrawLayout 使用 LayoutAnchor::Border 防止外边距重复，完整契约及可组合示例见包内[盒模型](../../../docs/Box-Model.md)。组件内部已计入的边距不在外部叶节点重复添加。

## 编译版本与侧栏页脚

`#include <violet_ui/Version.h>` 后调用 `GetBuildInfo()`，取得本次编译库的 version、revision 与 label（如 v0.16.0+3）；字符串视图在库生命周期内有效，无需 UI 帧或图形设备。基础版本来自 product.json。源码修改后构建自动递增 revision；相同代码重编译不递增。一个构建目录的 Debug/Release/不同后端共用序号；新建或删除整个构建目录会开始新的计数。

`MenuOptions.footerText` 为当次调用借用的只读文本，空值隐藏，可自行组合版本或产品信息。示例分两行显示 v0.16.0 和 Build 3，固定在左侧底部，不随导航滚动。默认源码包包含所需的 CMake 生成逻辑，无需 Python、联网或原工作区。
