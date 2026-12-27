# UiRuntime

**中文** | [English](README.en.md)


公开目标：`MeldraUI.UiRuntime`，公开依赖 UiCore。Runtime 拥有 UI 会话、输入、资源和帧；应用拥有系统窗口、图形设备、交换链与 Present。当前引擎实现在 engines/ImGui，客户公开接口不包含原生 UI 类型。

## 入口与职责

| 头目录 | 能力 |
|---|---|
| `meldra/runtime/Runtime.h` | Runtime、FrameInfo、FrameScope、剪贴板平台服务 |
| `meldra/containers/Container.h` | ContainerRuntime、Placement、WindowContainer、ChildContainer、纯测量 MeasureChildSize |
| `meldra/containers/ScrollArea.h` | 无视觉裁剪/滚动、度量、低层滚动条交互 |
| `meldra/containers/Scrollbar.h` | 独立轨道滚动条、颜色选项与纯视口测量 MeasureScrollbarContent |
| `meldra/layout/AutoResizer.h` | 当前调用位置可用尺寸的同步 LU 回调 |
| `meldra/layout/DrawLayout.h` | 将已分配布局矩形接入绘制 |
| `meldra/overlays/` | FloatingContainer、DialogContainer、OverlayContainer 机制 |

目标已由工作区/源码包根定义后链接 `MeldraUI.UiRuntime`。只使用产品时直接链接产品公开目标。`internal/meldra/detail` 的 Engine 与私有能力协议仅供实现，不作为客户依赖。

## 无设备最小例子

```cpp
#include <meldra/containers/Scrollbar.h>
#include <meldra/layout/AutoResizer.h>
#include <meldra/runtime/Runtime.h>

int main()
{
    meldra::Runtime runtime;
    meldra::containers::ContainerRuntime containers(runtime);
    meldra::containers::Placement placement;
    meldra::FrameInfo info{{96, {1280, 800}, {1920, 1080}}};
    meldra::display::ScaleContext scale(info.display.dpi);
    auto frame = runtime.BeginFrame(info);
    {
        meldra::containers::WindowContainer window(containers, "root", placement,
            {.preferred = {640, 480}, .movable = true, .resizable = true},
            meldra::containers::Surface::FromDisplay(info.display, {0, 0}));
        if (window)
        {
            meldra::layout::AutoResizer(scale, [&](meldra::geometry::Size available) {
                if (available.width <= 0 || available.height <= 0)
                    return;
                meldra::containers::Scrollbar(containers, "content", available, scale, [&] {
                    runtime.Draw().Text("Caller-owned content");
                });
            });
        }
    }
    const auto output = frame.End();
    return output.VertexCount() ? 0 : 1;
}
```

此程序只生成 CPU 绘制数据，不显示窗口。各 RAII 容器必须先退出，再 End 帧。真实平台按当前系统 DPI/尺寸更新 FrameInfo，转发输入并提交 RenderFrame；上面固定 DisplayMetrics 仅用于无设备例子。字体未注册时默认字体不代表已支持中文。

## 生命周期与容器

`BindPlatformServices` 返回可移动绑定，持有宿主剪贴板回调；引擎仅持有可撤销转发器。
绑定 Reset、析构和移动赋值可在任意线程或帧内撤销，无需访问原生上下文。
撤销等待当前回调返回，允许回调撤销自身；旧绑定不清除后来安装的服务。
绑定对象本身仍须串行访问。捕获资源在撤销线程释放，宿主安排有线程要求的资源释放。
SetPlatformServices 的无绑定回调由 Runtime 持有至替换或销毁；回调异常向 UI 调用边界传播。

Runtime 先创建、后销毁；Context/ContainerRuntime 等依赖对象在其生命周期内使用。UI 线程串行访问，不重叠同线程的两个活动 Runtime 帧。FrameScope 未结束或异常退出时取消本帧，End 只能执行一次。

Placement 由调用方跨帧保存位置和 LU 尺寸；Reset 后按规则重新初始化。movable/resizable 独立开关，整个根容器可移动，子控件保留自己的交互。Window/Child 不提供产品背景、描边、标题或调整装饰。Child 可嵌套但不会独立移动或重排兄弟项。

容器快照为当前帧几何，事件只同步通知目标到父级；不保存回调，不实现 DOM 原始输入捕获/冒泡总线，Stop 也不撤销已经发生的控件行为。

## 大小检测与滚动

AutoResizer 只同步报告调用位置的可用 LU，不创建窗口、ID、监听器或布局占位；不是异步 ResizeObserver，也不探测回调随后绘制的内容。回调按调用执行一次。
在 `DrawLayout` 子回调中，可用尺寸和换行起点取自当前子项的边框盒。嵌套布局再扣自身内边距；局部排版不裁剪超大控件。

Scrollbar 默认垂直、4 LU 粗、2 LU 内缩、24 LU 最小滑块；内部固定预留独立轨道区域，不覆盖正文。只有实际溢出且区域/后代 hover 才显示，拖动保持；产品提供未经 Alpha 预乘的 RGBA 颜色，共享绘制应用 Alpha 一次。可用 ScrollbarOptions 独立启用轴、设置显隐和尺寸。宽 0 填满，height 必须为正；每个启用轴固定预留 thickness + 2 * inset LU（默认 8 LU），正文可用尺寸与 Metrics.viewport 排除轨道；不随溢出或显隐改变，无需外部避让。

MeasureChildSize 将显式 LU 分配转换为当前引擎实际使用的像素取整尺寸；MeasureScrollbarContent 在此基础上计算扣除轨道后的正文视口。两者不读取会话、光标或可用空间，不创建容器，零尺寸保持零；测量换行内容时使用实际视口宽度，不再重复扣除 padding 或轨道。

ScrollMetrics 的 viewport/content/offset/maximum 为 LU，ScrollbarGeometry 是绘制/输入像素。内容后查询最新度量；每轴每帧最多提交一次 Bar，变更命中几何先 PrepareBar。初次溢出命中区使用上一完成帧，提交后更新度量；ScrollTo 下一次进入时生效。PaintOverlay 仅借用局部裁剪的非交互层，不扩展内容或覆盖无关窗口。

滚轮由库内部沿用原生滚动状态处理，包括嵌套容器到边界后的父级接续、轨道区域滚轮、拖动捕获与 DPI 换算。标准平台接入自动转发系统滚轮；自定义宿主只需将输入送入 Runtime.Input().Wheel，无需为每个滚动容器编写事件处理。

## 浮层与验证

机制不画产品气泡、遮罩、标题或按钮。Popover 类非模态浮层失焦关闭；Dialog 失焦取消拖动但保留打开状态。产品 Dialog 在菜单 overlay 回调组合，模态输入范围为 Runtime，不承诺同 Runtime 多菜单分别拥有独立模态栈。

完整工作区通过 `ctest --preset release -N` 查测试名称；ContainerTests/ScrollAreaTests 使用受限原生桥接覆盖真实输入、嵌套、滚动、裁剪、DPI、异常和销毁。源码包允许省略内部测试。详见[容器](../../docs/Containers.md)和[架构](../../docs/Architecture.md)。

## 自定义绘制与背景画布

在活动帧中调用 `Runtime::BackgroundCanvas()`，可使用 `Canvas` 的绘制像素接口在客户区绘制。该画布不创建输入项，位于所有 UI 窗口和浮层之下，提交顺序不影响其层级。`Painter()` 仍绘制当前窗口。画布仅在本帧有效，字体和图片使用该 Runtime 的句柄。位置和线宽采用绘制坐标，主题逻辑尺寸由调用方按当前 DPI 转换。

在菜单、Card 或无视觉容器的内容回调中，通过 `Painter()` 组合自绘图形；先用 `Draw().CursorPx()` 取得绘制原点，再用 `ReservePx()` 预留占位。Canvas 不自行推进布局或添加交互。能力范围、局部绘制示例及 GPU 扩展边界见 [UiCore 自定义绘制](../UiCore/README.md)。


`Canvas::MeasureText` 返回文字布局的像素尺寸。测量和 `AddText` 应使用相同的字体句柄、像素字号、文本范围及换行宽度。空字体句柄和零字号使用当前默认字体与字号。可根据测量结果和所需内边距先绘制背景矩形，再绘制文字。空文本返回零尺寸，画布和测量仅在当前帧有效。
