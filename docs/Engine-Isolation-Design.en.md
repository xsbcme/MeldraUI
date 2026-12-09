# UI engine isolation and replacement boundaries

[中文](Engine-Isolation-Design.md) | **English**

This page describes the current UI engine isolation design. Coverage is documented in docs/Validation.en.md in the full repository.

## Two replacement points

| Boundary | Contract | Required work |
|---|---|---|
| UI engine | Private Engine/UI capability protocols plus public nonvisual container/overlay/layout contracts | Input ownership, editing/navigation, popup behavior, font measurement/rasterization, drawing generation, mechanism lifetimes |
| Graphics submission | Public `graphics::RenderFrame` | Consume vertices, indices, clipping, CPU texture snapshots; leave product composition and input editing intact |

A new submission adapter does not require rewriting widgets. A new UI engine must implement behavioral contracts, not merely replace a drawing object. Only the ImGui engine exists today; an independent input-method, navigation, or font engine is not claimed.

## Implemented isolation

1. Public Vec2/Color/FontHandle/ImageHandle/ItemRef do not expose ImGui types, native flags, or device pointers.
2. Runtime owns sessions, input, resources, and frames. FrameScope ends once or cancels on scope exit; applications do not call native NewFrame/Render or switch contexts.
3. Product implementations use private capabilities grouped into flow, appearance, interaction, overlay, and paint. Their visuals and Theme remain product-owned.
4. Current native container, overlay, and layout implementations live in engines/ImGui; UiCore contains neutral foundation values.
5. Win32 and four submission adapters live in integration. Internal demo hosts own only demo-specific windows/devices; Vulkan swap-chain helpers remain private demo dependencies.
6. Products share standards and mechanisms without depending on one another. SlateUI remains a small subset.
7. Restricted native interop is under engines/ImGui/internal and is not propagated through public product targets.
8. RenderFrame explicitly converts native geometry into neutral structures; no native draw callbacks cross the public boundary. The private native build uses 32-bit indices.

## Patterns and constraints

Runtime/Context use PImpl; FrameScope/StyleScope/container scopes use RAII. Value objects and pure functions handle layout, colors, and token resolution. Narrow strategies address actual session, canvas, and submission variation points.

The private capability protocol is bound at build time and is not a stable public SDK or a second copy of every ImGui API. New capabilities must follow concrete component needs. Native flags are translated inside the engine. No dynamic engine registry, service locator, global Runtime, DOM, or universal Widget hierarchy is introduced.

Container mechanisms reuse the selected engine's window, focus, and active-item ownership. A new engine must implement those contracts and pass behavioral regressions; implementing only Engine::End is insufficient.

## Application contract

- Create Runtime before Context/platform/mechanism instances and destroy it afterward. Use them on the UI thread.
- Forward input, acquire system display information, begin a frame, draw in a menu or StyleScope/container, and end it to obtain RenderFrame.
- The application owns window/device/swap chain/Present and may choose an adapter or its own frame consumer.
- Font registration copies memory. ImageHandle identifies CPU image resources and is not a GPU texture pointer; nonempty handles must belong to the Runtime.
- Canvas/Drawing and ItemRef are frame-scoped. RenderFrame owns data that can be retained independently.
- Repeated End, wrong-thread use, foreign handles, expired drawing access, overlapping frames, and invalid geometry are rejected. Frame RAII cancels exceptions; invalid native drawing scope state is reported at the frame boundary.
- Theme replacement and message queuing may occur outside frames on the UI thread and do not depend on the last active native session.
- Texture versions represent straight-alpha RGBA8 bytes, not synchronized GPU allocations. The application controls GPU completion and adapter destruction.

## Builds and delivery

Public targets expose project headers and C++20 only. Engine and submission implementations privately use pinned ImGui 1.92.5-docking; upstream files remain unmodified and native ABI settings live in native/Config.h.

Advanced users may provide a matching ImGui source target through `MELDRA_UI_IMGUI_TARGET`. CMake resolves aliases and configures the actual source target for the private ABI. Imported/prebuilt targets cannot be reconfigured. Arbitrary host ImGui binary compatibility is not promised.

Default export contains one product, Layout/UiCore/UiRuntime, and the current engine/core source. Optional integrations and demos are manifest-selected. Each delivery mode must build independently of the development checkout.

## Known boundaries

- No second UI engine is implemented or accepted.
- Existing submission adapters still privately reuse upstream ImGui backends; neutral-frame consumer tests do not constitute a CPU rasterizer.
- No native GPU image import, GPU-completion-based retirement protocol, separate text shaper, concurrent access to one Runtime, cross-process submission, or native symbol renaming is provided. Optional execution integration serializes UI work onto its owning thread and drains session cleanup at shutdown; it does not replace host GPU synchronization.
- Incompatible duplicate ImGui symbols in a host executable remain an integration concern.
- Consistency means matching geometry/font/resource/clipping semantics under equivalent settings, not guaranteed pixel equality or physical millimeters across drivers and displays.
- Resource reset and destruction require the host to complete relevant GPU work first.
