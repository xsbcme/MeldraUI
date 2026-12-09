# Third-party dependencies and notices

[中文](THIRD_PARTY_NOTICES.md) | **English**

This lists major dependencies included in the full workspace and does not replace original copyright/license texts. A single-product package is covered only for content actually included, as shown by its dependencies.lock.json and source-manifest.json. Absent fonts or optional graphics sources are not implicitly part of that package.

Project-owned code uses the [MIT license](LICENSE). These notices apply to their respective dependencies; the project license does not replace original third-party terms. Preserve original notices and independently granted third-party rights.

| Dependency | Purpose | Pinned source | License and package location |
|---|---|---|---|
| Dear ImGui | Current private UI engine and optional private submission code | 1.92.5-docking, 3912b3d9a9c1b3f17431aebafd86d2f40ee6e59c | MIT; third_party/imgui/LICENSE.txt |
| volk | Vulkan demo and native-test loader | 59d26900f53c7621a8ba8ab0e3f18d3bd883fa9a | MIT; third_party/volk/LICENSE.md |
| Vulkan-Headers | Optional Vulkan headers | 1d9bcc9af77d93ba355b15994b9f82a130e9df3a | File-specific SPDX, Apache-2.0 or MIT; third_party/vulkan-headers/LICENSE.md and LICENSES |
| Noto Sans SC | VioletUI Chinese demo font | notofonts/noto-cjk, f8d157532fbfaeda587e826d4cd5b21a49186f7c | SIL Open Font License 1.1; products/VioletUI/assets/OFL.txt |

Vulkan-Headers does not apply one identical license to every file. Its top-level notice distinguishes files; many use Apache-2.0 OR MIT, while files such as parse_dependency.py require reading their own declaration. Full texts are LICENSES/Apache-2.0.txt and MIT.txt in that directory. This table does not override file-specific terms.

NotoSansSC-Regular.otf has its exact SHA-256 recorded in dependencies.lock.json alongside pinned source snapshots. Retain OFL copyright/license/font-naming terms; demo usage does not justify dropping them. System fonts are not copied into product packages.

## Distribution and updates

Derived DX11, DX12 and Vulkan submission adaptations reside in the corresponding integration/renderers src/backend directories and retain Dear ImGui notices. Sources under third_party are unchanged. Generation and checking are described in integration/renderers/README.en.md, included with integration modules. The Vulkan adapter uses the system loader or host function source without linking volk's global table.

- Default source packages include the current engine and required closure. VioletUI includes its font; SlateUI does not borrow VioletUI assets.
- --with-integrations/--with-demos include optional dependencies and original notices as selected. Merely listing Vulkan here does not add it to a default package.
- Executable bundles also carry notices for included code/resources. Static linking does not remove notice requirements.
- Upgrades update pinned commits/digests, compatibility, original notices, package selection and this inventory. Do not modify third-party sources to change product appearance.

See docs/Publishing.en.md for package scope. Dependency upgrades update the lock, original licenses and selected distribution packages.
