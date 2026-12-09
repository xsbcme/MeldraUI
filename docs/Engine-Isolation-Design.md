# UI 引擎内部化设计与实施边界

**中文** | [English](Engine-Isolation-Design.en.md)

本文说明现行 UI 引擎隔离设计。完整仓库的 docs/Validation.md 说明验证范围。

## 两个独立替换点

| 边界 | 协议 | 替换所需工作 |
|---|---|---|
| UI 引擎 | 私有 Engine、Ui.h 能力，以及 containers/overlays/layout 的公开机制契约 | 实现输入归属、编辑/导航、浮层、字体测量/栅格化和绘制生成；保留产品 API、组合及视觉源码 |
| 图形提交 | 公开 graphics::RenderFrame | 消费顶点、索引、裁剪及 CPU 纹理快照；平台/产品/输入编辑不变 |

更换提交器不需要重写组件。彻底更换 UI 引擎需要完成其行为契约，不能只替换绘图对象。当前只实现 ImGui 引擎，未声称已经拥有自研输入法、导航或字体引擎。

## 已实施的隔离

1. 公开 Vec2、Color、FontHandle、ImageHandle、ItemRef 独立于原生类型；没有 ImFont、ImTextureRef、原生 flags 或设备指针进入组件 API。
2. Runtime 拥有会话、输入、资源与帧，FrameScope 提供一次性结束/异常取消。客户无 NewFrame/Render/上下文切换。
3. 产品实现不直接调用 ImGui，私有能力按职责提供 flow、appearance、interaction、overlay、paint。控件视觉和 Theme 保留在产品内，不抽取成公共有风格 Widgets。
4. 当前引擎的容器、浮层和布局适配集中 engines/ImGui；UiCore 保持纯类型、输入、几何与绘制值对象。
5. 正式可选 Win32 接入与四个提交器移到 integration。support/demo 只管理内部比较窗口和设备生命周期；Vulkan 演示的上游交换链助手仍是其私有依赖。
6. 两产品使用同一标准和运行机制，彼此独立。SlateUI 仍是少量组件的小样。
7. 原生互操作头仅位于 engines/ImGui/internal，供原生回归与高级适配；普通产品目标不传播该 include/config。
8. RenderFrame 不借用原生顶点布局，不携带原生回调；原生绘制统一显式转换。私有原生构建统一使用 32 位索引。

## 为什么采用这套组合

Runtime/Context 的 PImpl 隐藏实现和 ABI 字段；FrameScope/StyleScope/容器 RAII 定义结束顺序；值对象与纯函数负责布局、颜色计算和主题解析；窄策略只用于会话、画布与提交这一类实际变化点。

私有 UI 能力在构建时绑定一个引擎，由 FrameScope 绑定所属会话；不引入动态注册表、全局 Runtime、服务定位器、控件继承树或 DOM。该协议不是对外稳定 SDK，不向客户复刻所有 ImGui API。新增能力由具体组件需求驱动，原生位标志在引擎内显式翻译。

容器机制由选定引擎实现原生窗口/焦点/输入归属，避免另建一套互相竞争的事件系统。未来新引擎需要实现这些机制接口及回归，不能只实现 Engine::End 就宣称替换完成。

## 客户契约

- 客户创建 Runtime 后创建产品 Context/可选平台接入，按反序销毁；控件、消息和主题在 UI 线程使用。
- BeginFrame 收集系统显示信息与输入；在 FrameScope 内 DrawMenu 或 StyleScope + 无视觉容器；End 返回 RenderFrame。
- Runtime 不创建窗口、设备、交换链或 Present。客户可以选提供的提交器，或自行消费 RenderFrame。
- 字体内存复制进会话，ImageHandle 是 CPU 图片资源身份。默认字体为空句柄；其他句柄必须属于当前 Runtime。
- Canvas/Drawing 只能本帧同步使用；ItemRef 只属于当前帧的已登记项；RenderFrame 可以独立保留。
- End 重复、错误线程、外来句柄、过期绘图入口、跨实例重叠帧和非法尺寸明确拒绝；用户回调异常由帧 RAII 取消。原生绘图作用域错误在帧结束时转成异常。
- SetTheme、MessageService 排队允许在帧外执行，不依赖最后激活的原生会话。
- 图片目前为 RGBA8 直通透明度；纹理版本快照不表示 GPU 资源。提交器的同步与销毁仍由客户调度。

## 构建和源码分发

公开目标只传播本项目头文件和 C++20。引擎与提交实现私有引用精确 ImGui 1.92.5-docking；第三方源码保持原样，原生 ABI 配置集中 native/Config.h。

高阶客户如复用自己的 ImGui 源码目标，必须接受同一私有 ABI、固定版本和配置；CMake 解析实际目标后配置，预编译/导入目标不允许被重新配置。该高级入口不保证与任意已加载宿主 ImGui 二进制兼容。

交付默认包含选定产品 + Layout/UiCore/UiRuntime + ImGui 引擎和核心源码，不包含其他产品。可选正式接入与内部 demo 分别由清单声明；所有模式需脱离工作区独立构建。

## 已知范围

- 已建立替换切口，未实现或验收第二 UI 引擎。
- 四个现成提交器仍私有复用官方 ImGui 提交实现；客户自定义消费者测试验证中立帧，不等于已实现 CPU 光栅器。
- 尚无原生 GPU 图片导入、按 GPU 完成状态退休的资源协议、独立文本塑形、并发访问同一 Runtime、跨进程提交或符号重命名。可选执行层支持将 UI 操作串行调度至所属线程，并在关闭时排空会话清理；这不替代宿主 GPU 同步。
- 原生符号仍参与最终静态链接；客户程序另一份不兼容 ImGui 的符号共存未提供兼容保证。
- 图形一致性指相同几何/字体/资源/裁剪语义，不保证不同驱动、混合设置和屏幕的逐像素或物理毫米一致。
- 自定义图片缓存不会猜测 GPU fence；ResetResources 和销毁需要宿主先完成相关提交。
