<p align="center">
  <img src="docs/assets/brand/meldraui-banner.svg" alt="MeldraUI — composable C++ UI" width="100%">
</p>

<p align="center"><a href="README.md">中文</a> · <strong>English</strong></p>
<p align="center"><strong>Independent UI products. Composable components. A renderer of your choice.</strong></p>
<p align="center">
  <a href="#preview">Runtime gallery</a> · <a href="#quick-start">Quick start</a> · <a href="#components">Components</a> · <a href="#architecture">Architecture</a> · <a href="docs/README.en.md">Documentation</a>
</p>

MeldraUI is a C++20 workspace for product-owned menu styles. Each product keeps its own components and theme, sharing nonvisual layout, containers, runtime and neutral drawing frames. The current Dear ImGui engine is private to the implementation. The library is independent of application projects; consumers own business state and supply threading, window and graphics environments through optional interfaces.

| VioletUI | SlateUI |
|---|---|
| Dark violet component library with **16 interactive pages**. [Explore the product →](products/VioletUI/README.en.md) | A separate, light-style implementation of a small component subset. [Explore the architecture sample →](products/SlateUI/README.en.md) |

> **License** — Project-owned code uses [MIT](LICENSE). Dependencies and fonts retain their own licenses. See [third-party notices](THIRD_PARTY_NOTICES.en.md).

<!-- gallery:start -->
<a name="preview"></a>

## See it running

Actual Windows x64 / DX11 / Release captures. Click an image for full size. Screenshots show the bundled demos, not visual parity across backends.

<a href="docs/assets/screenshots/violet-style.png"><img src="docs/assets/screenshots/violet-style.png" alt="Design tokens" width="100%"></a>

<table>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-containers.png"><img src="docs/assets/screenshots/violet-containers.png" alt="Content containers" width="100%"></a>
      <br><strong>Content containers</strong><br><sub>Size measurement, safe scrolling and fixed slots</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-colors.png"><img src="docs/assets/screenshots/violet-colors.png" alt="Color panels" width="100%"></a>
      <br><strong>Color panels</strong><br><sub>HSV selection, alpha and channel inputs</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-pagination.png"><img src="docs/assets/screenshots/violet-pagination.png" alt="Pagination" width="100%"></a>
      <br><strong>Pagination</strong><br><sub>Page size, direct navigation and automatic compact mode</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-popover-color.png"><img src="docs/assets/screenshots/violet-popover-color.png" alt="Color picker in a popover" width="100%"></a>
      <br><strong>Color picker in a popover</strong><br><sub>An open composition of Popover and ColorPicker</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/violet-dialog.png"><img src="docs/assets/screenshots/violet-dialog.png" alt="Centered draggable dialog" width="100%"></a>
      <br><strong>Centered draggable dialog</strong><br><sub>Fixed header and footer, scrolling content and actions</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/overlay-capture-visible.png"><img src="docs/assets/screenshots/overlay-capture-visible.png" alt="DirectComposition overlay + Canvas HUD" width="100%"></a>
      <br><strong>DirectComposition overlay + Canvas HUD</strong><br><sub>VioletUI menu, Canvas radar/text/moving skeleton and target buttons together; INSERT toggles menu, HUD and outside-menu clicks pass through</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/overlay-capture-excluded.png"><img src="docs/assets/screenshots/overlay-capture-excluded.png" alt="Screenshot / recording exclusion" width="100%"></a>
      <br><strong>Screenshot / recording exclusion</strong><br><sub>With WDA_EXCLUDEFROMCAPTURE, capture keeps the target with interactive buttons and omits both menu and HUD</sub>
    </td>
    <td width="50%" valign="top">
      <a href="docs/assets/screenshots/slate-components.png"><img src="docs/assets/screenshots/slate-components.png" alt="SlateUI · independent light sample" width="100%"></a>
      <br><strong>SlateUI · independent light sample</strong><br><sub>A small architecture sample, not a second full component library</sub>
    </td>
  </tr>
</table>

[View all 15 VioletUI pages, the SlateUI sample and the Win32 overlay demos →](docs/Screenshots.en.md)

<!-- gallery:end -->

## Current status

| Item | Implemented scope |
|---|---|
| VioletUI `0.15.0` | Full current component implementation; 16 component, layout, and composition demo pages |
| SlateUI `0.4.0` | Independent light-style architecture sample: Button, Input, Select, Card, and Menu |
| Workspace `0.8.0` (unreleased) | Multi-product builds, shared mechanisms, optional integrations, D3D11/D3D12 transparent overlay, and product source export |
| UI engine | Dear ImGui `1.92.5-docking`; no second UI engine implemented |
| Demo backends | Windows x64: Direct3D 9 / 11 / 12 and Vulkan |
| Application API | C++20, `Runtime`, `FrameScope`, product components, and `RenderFrame` |

The verified development environment is Windows x64 with Visual Studio 2022. UI-only targets do not require Windows or graphics-system linkage; this does not establish tested Linux/macOS integrations or hardware support.

## Features

- **Independent products**: each style has its own implementation and can be exported with its dependency closure, without another product.
- **Component composition**: basic widgets, Card, Form/FormItem, navigation, pagination, Popover, Dialog, and messages have separate responsibilities.
- **Flexible layout and box model**: Row/Column/Box, growth and shrinkage, wrapping, alignment, nesting, margin/border/padding/gap/Spacer.
- **Automatic display adaptation**: 96-DPI logical units with the system window DPI; resolution changes available space, with reflow or scrolling when needed.
- **Menu interaction**: whole-menu movement, independently configurable movement and resizing, and dialogs centered and constrained inside the menu.
- **Product-owned styling**: palette, semantic colors, spacing, typography, radii, borders, motion, and component overrides.
- **Scroll containers**: 4 LU bars with stable internal 8 LU rails outside the content viewport, hover visibility and persistent visibility during dragging; products supply colors.
- **Rendering separation**: the same product source produces neutral drawing frames for an optional adapter or an application renderer.
- **Custom drawing**: Canvas supports primitives, text, images and custom triangle meshes inside containers or on the client-area background. Compose layout reservation and interaction separately; see [UiCore usage](shared/UiCore/README.en.md).
- **Win32 transparent overlay**: one public `MeldraUI::Hosting::Win32Overlay` API links either the D3D11 default or `.D3D12` backend; a policy-free presentation surface plus built-in target geometry/visibility policy and higher-priority external `SetStateProvider` override. With a target and `topMost=false`, overlays are target-owned windows that stay above the target yet are covered with it by normal windows; supports region-scoped input passthrough, separate zero-touch Canvas HUD layers, built-in or custom menu toggles, runtime `WDA_EXCLUDEFROMCAPTURE` screenshot/recording exclusion (menu switch, `CaptureExclusion` readback and `Win32OverlayCaptureGroup` multi-layer apply/rollback), and standalone EXE, D3D12 direct and injected DLL demos.
- **Per-product skills**: VioletUI and SlateUI each carry an independently copyable skill that routes delivery form and hosting scheme to the matching API references and compilable templates.

This is an immediate-mode C++ UI. It does not implement browser DOM, CSS parsing, Vue reactivity, or an application business framework. Replacing a graphics submission adapter and replacing the UI engine are separate tasks.

<a name="quick-start"></a>

## Quick start

To try the UI, download the published version’s `MeldraUI-<version>-demos-windows-x64.zip` from Releases, extract it completely, and double-click `Start.cmd`. It includes the component demo, Canvas and SlateUI demos plus the overlay direct EXE, D3D12 direct EXE, injected DLL and injector: ten Release EXEs and one DLL with the font and licenses. No development tools or separate VC++ runtime installation is required. DX11 is the default; `Start-WARP.cmd` uses software rendering. `Start-Overlay-Direct.cmd`, `Start-Overlay-D3D12.cmd` and `Start-Overlay-Injected.cmd` launch the transparent overlay demos. Vulkan requires a system driver; overlay demos require a desktop GPU and DWM. See [automatic publishing](docs/GitHub-Actions.en.md).

To build from source:

Install Visual Studio 2022 with Desktop development with C++ and CMake 3.24+. Dependency source, Vulkan headers, and the demo font are bundled; normal builds do not download dependencies. Python 3 is used for source export and Python checks, not ordinary product builds.

From the repository root:

```powershell
.\Build.cmd
.\RunDemo.cmd Dx11
```

Select another backend or compare all four:

```powershell
.\RunDemo.cmd Dx9
.\RunDemo.cmd Dx12
.\RunDemo.cmd Vulkan
.\RunAllDemos.cmd
```

The default configuration is Debug. Use `Build.cmd Release` and `RunDemo.cmd Dx11 Release` for Release. The Vulkan demo needs a working Vulkan driver; a separate Vulkan SDK installation is not required.

CMake presets are also available:

```powershell
cmake --preset windows-vs2022
cmake --build --preset debug --parallel
ctest --preset debug
```

The initial page is the style standard page. Page indices start at zero:

```powershell
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=2
.\build\vs2022\bin\Debug\VioletUI.Demo.Dx11.exe --page=7
```

See the [16-page demo catalog](docs/Component-Demos.en.md) and [getting started guide](docs/Getting-Started.en.md) for requirements, build options, WARP, and troubleshooting.

## Use the UI library only

Disable demos and internal tests. Optionally enable the customer sample that requires no graphics device:

```powershell
cmake -S . -B build/ui-only -DMELDRA_UI_BUILD_DEMOS=OFF -DBUILD_TESTING=OFF -DMELDRA_UI_BUILD_SAMPLES=ON
cmake --build build/ui-only --config Release
.\build\ui-only\bin\Release\VioletUI.Sample.exe
```

The sample generates drawing data without opening a graphics window. Displaying it requires a host that submits the `RenderFrame` and presents the result.

Integrate an exported source package:

```cmake
add_subdirectory(path/to/VioletUI-source violet-source)
target_link_libraries(MyApplication PRIVATE VioletUI::VioletUI)
```

When adding the whole workspace, first disable `MELDRA_UI_BUILD_DEMOS` and `BUILD_TESTING`. For one product, prefer its source package or standalone product CMake entry. MSVC application targets with UTF-8 text in their source should also enable `/utf-8`.

The application owns business state. Runtime owns the UI session, input, resources, and frames; the host owns the window, device, swap chain, GPU synchronization, and Present. See [VioletUI integration](products/VioletUI/docs/Integration.en.md) and the [public API sample](products/VioletUI/samples/Frame.cpp).

<a name="components"></a>

## Component coverage

| Category | VioletUI components |
|---|---|
| Actions and input | Button, IconButton, CloseButton, Switch, Input, Textarea, InputNumber, Slider |
| Selection | Checkbox/CheckboxGroup, Radio/RadioGroup, Segmented, Select, ColorPicker |
| Display | Text, Icon, Avatar, Tag, Badge, Divider, Progress |
| Organization and navigation | Card, Form/FormItem, Tabs/TabPane, Collapse/CollapseItem, NavigationMenu/NavigationGroup, Dropdown |
| Feedback and overlays | Tooltip, Popover, Spinner, Loading, Empty, Alert, Message, Dialog, DialogActions, ConfirmDialog |
| Pagination | Pagination, pure measurement, page/range calculation, automatic compact mode |
| Shared nonvisual mechanisms | Layout, Window/Child containers, AutoResizer, ScrollArea, floating and modal containers |

Names and boundaries are defined in the [component standard](docs/Component-Standards.en.md). SlateUI implements only its stated subset, not feature parity with VioletUI.

<a name="architecture"></a>

## Directory structure

```mermaid
flowchart TB
    V["VioletUI · independent product"] --> R["Shared runtime + neutral drawing frames"]
    S["SlateUI · independent product"] --> R
    R --> L["Layout + box model"]
    R --> E["Private UI engine · current: ImGui"]
    R --> F["RenderFrame"]
    F --> D["DX9 / DX11 / DX12 / Vulkan / application renderer"]
    F -. Optional overlay .-> O["Win32Overlay facade"]
    O --> B11["D3D11 backend + Renderer.Dx11"]
    O --> B12["D3D12 backend + Renderer.Dx12"]
    B11 -. DirectComposition .-> T["Target window or owned transparent layer above it"]
    B12 -. DirectComposition .-> T
```

```text
products/            Product APIs, independent implementations, assets, examples, and docs
shared/Layout/       Pure nonvisual layout and box geometry
shared/UiCore/       Neutral types, display, input, and drawing data
shared/UiRuntime/    Runtime and nonvisual container/overlay contracts
engines/ImGui/       Private implementation of the current UI engine
integration/platforms/Win32/   Optional system input, DPI, clipboard, IME, and cursor
integration/execution/         Optional executor contract, host queue, and separate worker
integration/renderers/         Optional DX9/DX11/DX12/Vulkan frame consumers
integration/hosting/Win32Overlay/
  include/meldra/hosting/      Public Win32Overlay facade, SurfaceState, provider, target/input options (no D3D headers)
  src/Win32Overlay.cpp         Window, default target-follow/visibility policy, external provider override, input regions, drag
  src/OverlayGraphicsBackend.h Private backend contract isolating device/swap-chain/submission details
  src/backends/D3D11/          Default target: D3D11 device/context + composition + Renderer.Dx11
  src/backends/D3D12/          Exclusive target: D3D12 device/queue/descriptors/fences + composition + Renderer.Dx12
  tests/                       Core smoke and VioletUI E2E (one set each for D3D11 and D3D12)
support/demo/                  Internal demo windows, devices, swap chains, and frame loops
support/demo/overlay-demo/     Direct/D3D12/injected-DLL overlay demos and interactive target window
third_party/         Pinned dependency source and licenses
cmake/ tools/        Build configuration, version generation, export, and checks
```

`include/meldra/...` is a stable library include prefix, not a public Dear ImGui API. Products use `violet_ui/...` or `slate_ui/...`; implementation headers are isolated by private target dependencies. See [architecture](docs/Architecture.en.md).

Dependency boundaries:

- `VioletUI` and `SlateUI` never depend on each other; product PUBLIC dependencies propagate only `UiRuntime → UiCore → Layout`, with no dependency on demo hosts or the overlay.
- `MeldraUI::Hosting::Win32Overlay` PUBLIC borrows only `MeldraUI.UiRuntime`; `MeldraUI.Platform.Win32`, D3D/DXGI/DComp/DWM and the matching submitter are private dependencies.
- D3D11 and D3D12 are two exclusive build targets: `MeldraUI::Hosting::Win32Overlay` (D3D11 default) and `MeldraUI::Hosting::Win32Overlay.D3D12`. They expose the same public API and each links only its own `Renderer.Dx11` or `Renderer.Dx12`, never both device implementations.
- The overlay host depends only on UiRuntime/platform/submitter, never on product UI. Business code submits menu content as `RenderFrame`; HUDs may use a separate `clickThrough=true` overlay drawing with Canvas; each overlay that owns a platform/input binding uses its own `Runtime`.
- The static SDK contains only VioletUI, DX11, Execution and optional SerialWorker. The overlay, other renderers and SlateUI are built from source or `--with-integrations` packages; demo hosts never become SDK dependencies.

## Export one product

```powershell
python -B tools/ExportProduct.py VioletUI --output dist/VioletUI-0.15.0-source
python -B tools/ExportProduct.py VioletUI --with-integrations --output dist/VioletUI-0.15.0-integrations
python -B tools/ExportProduct.py VioletUI --with-demos --output dist/VioletUI-0.15.0-demos
```

Each output path must be new. Export produces a standalone source directory, a matching ZIP, and a SHA-256 source manifest; it is not a prebuilt SDK. The default contains one product, shared modules, the current engine, and required dependencies. Optional modes add integrations and demos, never another product or internal tests. Source packages retain project and dependency licenses.

## Documentation and development

- [AI usage and recipes](docs/AI-Usage.en.md): independent product skills, complete parameter indexes and compilable compositions.
- [Host interface refactor and migration](docs/Host-Integration-Migration.en.md): directory/target changes, execution, platform revocation, renderer injection and source/static package integration.
- [VioletUI API](products/VioletUI/docs/api/index.en.md) · [SlateUI API](products/SlateUI/docs/api/index.en.md).

- [Documentation index](docs/README.en.md): reading paths for users, component developers, and maintainers.
- [Getting started](docs/Getting-Started.en.md) · [Architecture](docs/Architecture.en.md) · [Box model](docs/Box-Model.en.md) · [Containers](docs/Containers.en.md).
- [VioletUI](products/VioletUI/README.en.md) · [SlateUI](products/SlateUI/README.en.md).
- [Development standard](docs/Development-Standards.en.md) · [Component standard](docs/Component-Standards.en.md) · [Style standard](docs/Style-Standards.en.md).
- [Contributing](CONTRIBUTING.en.md) · [Validation](docs/Validation.en.md) · [FAQ](docs/FAQ.en.md).
- [Publishing](docs/Publishing.en.md) · [Third-party notices](THIRD_PARTY_NOTICES.en.md).
- [GitHub builds and Releases](docs/GitHub-Actions.en.md): ordinary commits produce Actions artifacts; validated workspace version tags publish automatically.

See [validation](docs/Validation.en.md) for the version baseline and reproduction steps, including host refactoring, layout and four-backend execution. Automated results do not establish visual acceptance of every driver, component, or physical mixed-DPI display. The validation guide states the actual scope. Actual workflow results follow the Actions record for each commit.

<!-- project-boundaries -->
See [project boundaries](docs/Project-Boundaries.en.md) for responsibilities and documentation ownership. Consumer integration creates no dependency from the library to an application project. Version capabilities follow the matching commit’s public headers, source and validation records.
