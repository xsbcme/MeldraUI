# VioletUI static development package

[中文](README.md) | **English**

Run `tools/binary-package/Build.ps1 -Output <new-directory>` to build the Windows x64 MSVC package. The output must not exist; `-BuildDirectory` selects the build directory. Debug and Release libraries use the dynamic MSVC runtime (/MDd and /MD). The completed staging directory is moved into place after both installations succeed; failed staging is retained for diagnosis.

Set `VioletUI_DIR` to the package's `lib/cmake/VioletUI`, then use `find_package(VioletUI CONFIG REQUIRED)`. It supplies `VioletUI::VioletUI`, `MeldraUI.Renderer.Dx11`, `MeldraUI.Execution` and optional `MeldraUI.Execution.SerialWorker`. Product targets do not require a worker. Match the recorded compiler version, architecture and runtime. Fonts and notices are included; `VioletUI_ASSETS_DIR` identifies assets.

Bilingual contracts are installed under `docs/execution` and `docs/renderers`. Only DX11 graphics integration is included in this binary package; build other graphics targets from a source package. Generate updates in a new directory, replace the consumer's complete package and rerun its tests. Version comes from product.json and libraries reflect the source used for that build.

Bilingual refactor guidance is installed as `docs/Host-Integration-Migration.md/.en.md`; see the repository's [host migration guide](../../docs/Host-Integration-Migration.en.md).

The project MIT license is installed at the package root as `LICENSE`; original dependency and font notices remain alongside their contents.
