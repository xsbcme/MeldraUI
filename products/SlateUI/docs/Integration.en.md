# Integrating the SlateUI architecture sample

[中文](Integration.md) | **English**

SlateUI 0.5.0 is a small independent light-style product containing Button, Input, Select, Card and Menu. It is not a complete second library and does not link or inherit VioletUI implementation.

Use C++20/CMake 3.24+ and link SlateUI::SlateUI. Its public headers do not expose ImGui. Context explicitly borrows meldra::Runtime, which owns the UI session, input, fonts, images and frames; the host owns windows, GPU objects, submission and Present.

This fragment assumes system metrics, deltaSeconds and input are supplied by the host. Persistent objects are initialized once; only the frame block repeats.

```cpp
#include <slate_ui/Menu.h>
#include <slate_ui/widgets/Button.h>

meldra::Runtime runtime;
slate_ui::Context ui(runtime);
slate_ui::MenuState state;
constexpr slate_ui::Page pages[] = {{"main", "Main"}};

auto frame = runtime.BeginFrame({metrics, deltaSeconds});
slate_ui::DrawMenu(ui, "main", pages, state, metrics,
    [&](auto& context, int) {
        slate_ui::Button(context, "save", "Save");
    });
auto output = frame.End();
// Submit with your renderer or an optional supplied adapter.
```

Runtime outlives Context. Use the UI thread, forward all input before BeginFrame and end the frame once. FrameScope cancels during unwinding. Add fonts outside frames and pass the FontHandle to Context; Chinese requires an appropriate customer-provided font. Images use Runtime-local CPU RGBA8 ImageHandle. Canvas/Drawing/ItemRef last one frame; RenderFrame owns its snapshots and can be retained.

Theme uses neutral Color/Rgba8 and LU dimensions. Replace it outside this instance's StyleScopes. IDs are independent of labels. Input uses a writable zero-terminated buffer; Select uses caller-owned optional<int>. Card accepts LU, fixes its title and scrolls the body. Automatic system DPI preserves readable sizes; resolution changes available space.

Use `runtime.Painter()` for custom menu/Card content, reserving space with `Draw().ReservePx()`; use `BackgroundCanvas()` for the client-area background. Primitive composition and `AddTriangles()` meshes share RenderFrame. Canvas does not automatically add clicking, dragging or focus. See the bundled [UiCore custom drawing](../../../shared/UiCore/README.en.md) and [UiRuntime](../../../shared/UiRuntime/README.en.md) for units, lifetimes, examples and GPU extension boundaries.

MELDRA_UI_BUILD_SAMPLES=ON builds SlateUI.Sample without a GPU device. Default exports contain UI only; --with-integrations adds Win32/DX9/DX11/DX12/Vulkan adapters; --with-demos additionally includes SlateUI's DX11 host. No other product is included. The workspace root helper scripts primarily launch VioletUI; run SlateUI.Demo.Dx11 directly.

The host creates the window/device and presents. Wait for relevant GPU work before renderer ResetResources or destruction. See the delivered [architecture](../../../docs/Architecture.en.md). Only ImGui is implemented as a UI engine; removing it requires implementing the private engine contract and replacing selected adapters' private submission code.

`--with-integrations` also supplies the `MeldraUI.Hosting.Win32Overlay` static library. A business project can link it explicitly, pass its existing Runtime and compose its menu inside `Win32Overlay::Draw` to receive an independent D3D11/DirectComposition transparent overlay. It is topmost, zero-touch pointer-passthrough and covers the primary work area by default; `clickThrough=false` accepts input. Projects that do not link it gain no window or graphics dependency. See the [overlay host guide](../../../integration/hosting/Win32Overlay/README.en.md) for usage and boundaries.

Layout uses border-box: Spec.box declares margin/border/padding, Node.box stores four rectangles, Measure returns margin-inclusive occupancy and Arrange receives that occupancy. Migrate Spec.padding to Spec.box.padding and Node.rect to Node.box.border. Nested positioned DrawLayout subtrees use LayoutAnchor::Border. Do not double-count internal component insets. See the [box model](../../../docs/Box-Model.en.md).
