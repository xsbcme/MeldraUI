# Contributing and maintenance

[中文](CONTRIBUTING.md) | **English**

Report reproducible issues and feature requests through repository Issues, and propose changes through Pull Requests. Project-owned code uses the [MIT license](LICENSE). Read the guidelines below before contributing.

## Before editing

Read [Architecture](docs/Architecture.en.md), [Development](docs/Development-Standards.en.md), [Components](docs/Component-Standards.en.md) and [Styles](docs/Style-Standards.en.md). Keep maintained guides bilingual: unsuffixed Markdown is Chinese, .en.md is its English counterpart. Update both when semantics change and preserve language links.

Choose the owner: pure geometry in Layout, neutral data in UiCore, unstyled contracts in UiRuntime, engine behavior in engines, product visuals in that product, window/device policy in hosts. Products do not depend on one another. Short similarities do not justify a common styled control or universal Theme base.

## Reports and proposals

Provide minimal steps, expected/actual behavior, product/GetBuildInfo, configuration, backend, system DPI/window size and relevant screenshots. State hardware versus WARP and whether the host is custom. Exclude secrets, personal paths, unrelated project sources and complete build trees.

A proposal explains the scenario, existing composition, why a new responsibility is needed and its effects on state/theme/measurement/input/DPI/resources/delivery. New products declare their independent scope; every product need not implement every component at once.

## Implementation rules

Use C++20, UTF-8 without BOM, LF, four spaces and repository formatting. Public headers are self-contained; IDs are independent of labels and callers own business data. Prefer values, composition, pure measurement, RAII and narrow adapters.

Measure without side effects and submit slots/interaction at most once per frame. Save LU and convert DPI once. Theme belongs to an instance and changes outside its scopes. Product include/src contains no native ImGui API. Never cast GPU addresses into resource handles; the host synchronizes before submission-cache release.

Avoid universal managers, mutable global registries, cross-product inheritance, speculative empty interfaces or unnecessary reactive/DOM frameworks. Do not edit pinned third-party sources for appearance. Document ownership, validity, results and failure semantics.

## Validation and review

For host interface changes, update [migration guidance](docs/Host-Integration-Migration.en.md) and its Chinese counterpart, then regenerate usage skills and check drift. Optional adapter headers also have source digests. Release notes distinguish actual targets in pure UI, optional source integration and static SDK packages.

Select [validation](docs/Validation.en.md) by impact: actual geometry for layout, focus/disabled/focus-loss for input, real consumers for style, customer compilation for public APIs and offline packages for delivery. Report automated and manual visual scope separately; a build does not establish cross-backend or multi-monitor visual identity.

Review descriptions begin with a concrete problem and result, explaining trigger, changed behavior, migration, checks and limits. Keep changes focused and exclude generated outputs, logs, user presets and unrelated formatting.

Follow [repository contents](docs/Repository-Contents.en.md): retain curated documentation assets, fonts, pinned dependencies and tests; exclude build/dist, machine-local configuration, logs and credentials.

## New controls and products

Define responsibility, caller values, Options/Result, pure measurement and theme roles first, then implement composition examples and necessary regressions. Place demos under foundation/layout/basic/form/navigation/feedback/overlays/composition rather than chronological miscellaneous pages.

New products have independent namespace, include prefix, target, Theme, product.json, integration guide and sample. Reuse stable mechanisms and independently implement visuals. Update indices/export closure and do not borrow another product's resources implicitly.

Dependency changes update the lock, original licenses and [notices](THIRD_PARTY_NOTICES.en.md). Distributions retain MIT and dependency notices; see [publishing](docs/Publishing.en.md).
