# Consumer source packages

[中文](Customer-Delivery.md) | **English**

Project-owned code uses the [MIT license](../LICENSE), and source packages must retain the root LICENSE. Preserve original dependency licenses. Packaging copies the chosen license without selecting or rewriting terms.

Export each product separately with its declared shared modules, engine, pinned dependencies and selected integrations. VioletUI contains the current complete component implementation; SlateUI is a small independent component architecture sample. Actual scope follows public headers and bundled documents.

```powershell
python -B tools/ExportProduct.py VioletUI --customer --with-demos --output dist/VioletUI-consumer-source
python -B tools/ExportProduct.py SlateUI --customer --output dist/SlateUI-consumer-source
```

The existing `--customer` mode selects consumer-focused materials: bilingual entry points, usage guides, source status, Build.cmd and delivery.json. Optional `--maintainer` supplies attribution only. Use a fresh output directory; verify file and ZIP digests before producing the package.

Keep public APIs, necessary internal/detail implementation, parameter references, recipes, independent usage skills and original notices. Exclude other product implementations, Git history, workspace development instructions, temporary material, machine settings and build caches. Use document allowlists and verify every added guide has a closed set of package-local links.

Extract the actual ZIP to a fresh directory, check hashes, build with package-local source/dependencies and run Sample/Recipes plus selected demos. Record UI-only, graphics execution and manual visual checks separately. Generate and validate each release from its matching source version.

See [publishing](Publishing.en.md) for the complete export workflow.
