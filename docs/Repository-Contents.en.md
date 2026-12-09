# Repository contents and contribution files

[中文](Repository-Contents.md) | **English**

The full source tree contains products, shared mechanisms, engine, integrations, demo hosts, tests, build tools and usage guides. `product.json` and the exporter define single-product package scope.

## Retain with source

- `products/`, `shared/`, `engines/`, `integration/` and `support/`, including required `internal/` and `detail/` implementations.
- Pinned `third_party/` sources and original licenses, demo font/OFL, dependency lock and curated screenshots.
- CMake, build scripts, tests, bilingual guides, public API references, usage skills and compilable templates.
- Root MIT `LICENSE`, dependency notices, formatting and version-control rules.

`internal` describes API visibility, not missing source. Tests belong in the full repository even when omitted from single-product packages.

## Generated and local exclusions

Exclude build trees, distribution ZIPs, compiled objects/libraries/executables, PDBs, IDE state, user presets, logs, caches and credentials. `.gitignore` controls admission rules and does not replace content review. Store temporary material in separate output directories.

## Integrity checks

`.gitattributes` normalizes owned text to LF and checks out Windows launchers as CRLF. Preserve original bytes for third-party sources, fonts and PNGs. Add narrow exceptions for necessary binary assets.

```powershell
git status --short --untracked-files=all
git diff --check
python -B tools/ci/VerifyDocs.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/UpdateReadmeGallery.py --check
```

New documentation updates bilingual navigation, relative links and export lists. See [publishing](Publishing.en.md) and [contributing](../CONTRIBUTING.en.md).
