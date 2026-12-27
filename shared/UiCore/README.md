# UiCore

**中文** | [English](README.en.md)


公开目标：`MeldraUI.UiCore`，依赖 Layout。提供中立类型、显示、几何、输入和绘制数据，不创建窗口或 UI 引擎会话，不实现产品控件。

## 公开接口

| 头目录 | 内容 |
|---|---|
| `meldra/core/Types.h` | Vec2、Color、FontHandle/ImageHandle、ItemRef |
| `meldra/display/Display.h` | DisplayMetrics、ScaleContext |
| `meldra/geometry/Geometry.h` | 点、矩形、约束和变换 |
| `meldra/input/Input.h` | InputQueue、Key、HostEffects |
| `meldra/graphics/Canvas.h` | 当前帧的形状、文字、图片与网格绘制 |
| `meldra/graphics/Drawing.h` | 内容位置、占位、文字、ID/禁用等流式辅助 |
| `meldra/graphics/RenderFrame.h` | 自有网格、批次、纹理版本快照与宿主效果 |

在工作区/源码包根定义目标后链接 `MeldraUI.UiCore`。需要实际生成绘制帧时链接 UiRuntime 或具体产品公开目标；它们已公开传递所需的 UiCore 头。`internal/` 是实现适配接口，不是客户 API。

## DPI 与输入

```cpp
#include <meldra/display/Display.h>
#include <meldra/input/Input.h>

float ContentWidthLU(const meldra::display::DisplayMetrics& systemMetrics)
{
    const meldra::display::ScaleContext scale(systemMetrics.dpi);
    return scale.Lu(systemMetrics.clientSizePx.x);
}

void QueuePointer(meldra::input::InputQueue& input, meldra::Vec2 clientPixels)
{
    input.Pointer(clientPixels);
    input.Button(0, true);
    input.Button(0, false);
}
```

DisplayMetrics 必须来自宿主当前窗口系统数据：dpi、客户区像素、工作区像素。尺寸保存在 96 DPI LU，ScaleContext 仅换算一次。不按屏幕分辨率额外放大，不累乘缩放后的 Theme；空间不足由布局重排/滚动。上述输入函数只是队列示例；真实程序转发每次实际按下、释放、移动，不凭空生成点击。

输入在 BeginFrame 前送入 Runtime.Input()。文字为 UTF-8，队列拥有载荷；平台负责焦点、按键、修饰键、滚轮、文字与输入法接入。End 后应用 RenderFrame.hostEffects 中的捕获意图、鼠标形状和 IME 位置，不能把想捕获输入等同于已经阻止宿主处理。

InputQueue 的 Take() 返回独立拥有事件的数组；Take(destination) 与调用方可复用数组交换存储并丢弃 destination 原事件，保持顺序与文字所有权。Runtime 内部自动使用可复用路径，客户宿主仍只需排队输入并调用 BeginFrame。

## 绘制与所有权

Runtime.Painter()/Draw() 提供当前帧的 Canvas/Drawing；它们以及 ItemRef 不能跨帧使用。Canvas 的位置、裁剪、线宽等使用绘制像素，带 Px 的 Drawing API 也使用绘制像素；布局和组件尺寸通常是 LU。framebufferScale 用于实际帧缓冲映射，不再次修改菜单逻辑尺寸。

RenderFrame 拥有 meshes、textures、hostEffects，可跨帧并在 Runtime 销毁后保留。DrawBatch 指出 clipPx、图片与顶点/索引范围；TextureSnapshot 保留不可变 CPU RGBA8 和 revision。自定义提交器应完整处理网格、索引、裁剪与纹理版本，不读取私有引擎对象。

FontHandle/ImageHandle 归所属 Runtime；不能把 GPU 指针强转成句柄。字体注册复制内存，图像从 CPU RGBA8 注册/更新；GPU 上传、缓存、完成等待和释放由宿主/提交器负责。RenderFrame 保留旧版本不意味着 GPU 缓存已自动等待释放。

## 自定义绘制

Canvas 是公开自绘入口。可组合线条、圆、矩形、渐变、文字和图片；任意形状可由调用方三角化后通过 `AddTriangles(image, vertices)` 提交，顶点包含绘制像素位置、UV 和颜色。它们和产品组件共用 RenderFrame、纹理快照及正式提交器，不需要创建另一套渲染循环。

| 使用位置 | 入口与布局 |
|---|---|
| 当前菜单、Card 或其他容器的内容 | `runtime.Painter()`，继承当前窗口的绘制裁剪；用 `runtime.Draw().ReservePx()` 预留流式空间 |
| 客户区背景 | `runtime.BackgroundCanvas()`，位于所有 UI 窗口之下，不占布局或创建输入项 |
| 滚动正文上方的局部装饰 | `ScrollArea::PaintOverlay()`，受所属区域裁剪，不扩展内容尺寸 |

下面片段在活动 Runtime 帧的容器内容回调中执行；`scale` 来自当前窗口 DPI，容器需提供足够空间：

```cpp
auto flow = runtime.Draw();
const auto origin = flow.CursorPx();
const auto size = scale.Px(120, 40);
flow.ReservePx(size);
auto canvas = runtime.Painter();
canvas.AddRectFilled(origin, {origin.x + size.x, origin.y + size.y},
                     meldra::Rgba8(80, 90, 160), scale.Px(6));
canvas.AddText({origin.x + scale.Px(8), origin.y + scale.Px(8)},
               meldra::Rgba8(255, 255, 255), "Custom drawing");
```

Canvas 本身不推进布局，也不自动生成按钮、拖拽、焦点或输入捕获。新增交互控件应复用所属引擎的交互机制；公开绘图回调不等于通用交互控件扩展接口，不另建竞争输入栈。`PushClipRect` / `PopClipRect` 只限制绘图且须配对；仅裁剪绘图不等于交互裁剪。

Canvas/Drawing 仅当帧有效。现有接口不提供客户自定义 shader、原生 GPU 命令回调或 GPU 纹理导入；自定义图形提交器可消费完整 RenderFrame，属于独立的接入方式。完整运行入口和背景画布约定见 [UiRuntime](../UiRuntime/README.md)。

## 阅读与验证

完整可运行流程见 [UiRuntime](../UiRuntime/README.md) 和产品 Frame.cpp；平台/提交接入见[架构](../../docs/Architecture.md)。实际项目选用的后端不改变公开组件 API。

UiCore 本身不单独拥有全部输入/资源回归，相关实际会话测试在引擎和 UiRuntime 中；用 `ctest --preset release -N` 查看完整工作区当前已注册测试。源码包可不含内部测试。不要从目录隔离推断已完成所有平台/驱动验证。
