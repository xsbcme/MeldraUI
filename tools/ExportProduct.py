"""Export and verify one self-contained source product before publishing it."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import tempfile
import zipfile
from delivery.CustomerPackage import write_customer_package
from delivery.CustomerContents import select_customer_files, validate_customer_documents


def workspace_path(root, name):
    if not isinstance(name, str) or not name or Path(name).is_absolute():
        raise ValueError(f"Expected a relative workspace path: {name!r}")
    path = (root / name).resolve()
    if not path.is_relative_to(root):
        raise ValueError(f"Manifest path escapes workspace: {name}")
    return path


def collect_files(root, selection, with_demos, with_integrations=False):
    files = {}
    for name in selection:
        source = workspace_path(root, name)
        if not source.exists():
            raise ValueError(f"Required export path does not exist: {name}")
        candidates = sorted(source.rglob("*")) if source.is_dir() else [source]
        included = 0
        for file in candidates:
            if not file.resolve().is_relative_to(root):
                raise ValueError(f"Export file escapes workspace: {file}")
            if not file.is_file():
                continue
            relative = file.relative_to(root)
            if {"build", "out", "dist", "tests", ".git", "__pycache__", ".vs", ".idea",
                ".vscode", "local", "local-artifacts"}.intersection(relative.parts):
                continue
            if file.name in {"AGENTS.md", "AGENTS.override.md", "CMakeUserPresets.json"}:
                continue
            if not with_demos and "examples" in relative.parts:
                continue
            if not (with_demos or with_integrations) and "backends" in relative.parts:
                continue
            files[relative] = file
            included += 1
        if not included:
            raise ValueError(f"Required export path has no deliverable files: {name}")
    return files


def write_project(stage, manifest, shared, demo_modules, with_demos, integration_modules=()):
    name = manifest["name"]
    lines = ["cmake_minimum_required(VERSION 3.24)",
             f"project({name}Source VERSION {manifest['version']} LANGUAGES CXX)",
             "set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)",
             "set(BUILD_TESTING OFF)", "include(cmake/Dependencies.cmake)"]
    lines += [f'add_subdirectory("{path.as_posix()}")' for path in shared]
    lines += [f"add_subdirectory(products/{name})"]
    if integration_modules:
        default = "OFF" if with_demos else "ON"
        lines += [f'option(MELDRA_UI_BUILD_INTEGRATIONS "Build optional platform/render adapters" {default})']
    if with_demos:
        lines += ['option(MELDRA_UI_BUILD_DEMOS "Build bundled visual examples" ON)',
                  'option(MELDRA_UI_DEMO_VULKAN "Build Vulkan example/submitter" ON)',
                  'if(MELDRA_UI_BUILD_DEMOS)']
        lines += [f'    add_subdirectory("{path.as_posix()}")' for path in demo_modules]
        lines += [f"    add_subdirectory(products/{name}/examples)", "endif()"]
    if integration_modules:
        condition = "MELDRA_UI_BUILD_INTEGRATIONS AND NOT MELDRA_UI_BUILD_DEMOS" if with_demos else "MELDRA_UI_BUILD_INTEGRATIONS"
        lines += [f"if({condition})"]
        lines += [f'    add_subdirectory("{path.as_posix()}")' for path in integration_modules]
        lines += ["endif()"]
    (stage / "CMakeLists.txt").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    write_readme(stage, name)


def write_readme(stage, name):
    """Keep integration-relative links intact by linking to the original guide."""
    product = Path("products") / name
    english = (stage / product / "docs/Integration.en.md").is_file()
    for language in ("zh", "en") if english else ("zh",):
        suffix = ".en.md" if language == "en" else ".md"
        if language == "en":
            lines = [f"# {name} source package", "", "[中文](README.md) | **English**", "",
                     "Self-contained source package. Build with CMake 3.24+ and C++20.", "",
                     f"- [Integration guide]({product.as_posix()}/docs/Integration{suffix})"]
        else:
            switch = "**中文** | [English](README.en.md)" if english else ""
            lines = [f"# {name} 源码包", "", switch, "",
                     "独立源码包，使用 CMake 3.24+ 和 C++20 构建。", "",
                     f"- [接入指南]({product.as_posix()}/docs/Integration{suffix})"]
        if (stage / product / f"README{suffix}").is_file():
            label = "Product overview" if language == "en" else "产品说明"
            lines.append(f"- [{label}]({product.as_posix()}/README{suffix})")
        if (stage / f"docs/Host-Integration-Migration{suffix}").is_file():
            label = "Host interface refactor and migration" if language == "en" else "宿主接口重构与迁移"
            lines.append(f"- [{label}](docs/Host-Integration-Migration{suffix})")
        if (stage / f"THIRD_PARTY_NOTICES{suffix}").is_file():
            label = "Third-party notices" if language == "en" else "第三方声明"
            lines.append(f"- [{label}](THIRD_PARTY_NOTICES{suffix})")
        if (stage / "LICENSE").is_file():
            label = "MIT license" if language == "en" else "MIT 许可证"
            lines.append(f"- [{label}](LICENSE)")
        lines += ["", "```text", "cmake -S . -B build -DMELDRA_UI_BUILD_SAMPLES=ON",
                  "cmake --build build --config Release", "```", "",
                  "Included files and SHA-256 digests: source-manifest.json." if language == "en"
                  else "随附文件和 SHA-256 摘要见 source-manifest.json。"]
        (stage / f"README{suffix}").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def included_lock(root, stage):
    lock = json.loads((root / "dependencies.lock.json").read_text(encoding="utf-8"))
    included = {}
    for key, entry in lock.items():
        if "path" not in entry:
            raise ValueError(f"Dependency lock needs a source path: {key}")
        relative = workspace_path(root, entry["path"]).relative_to(root)
        path = stage / relative
        if path.exists():
            if path.is_file() and "sha256" in entry:
                if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
                    raise ValueError(f"Locked dependency digest does not match: {key}")
            included[key] = entry
    return included


def write_archive(stage, archive, folder_name, manifest, with_demos, with_integrations=False):
    hashes = {p.relative_to(stage).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
              for p in sorted(stage.rglob("*")) if p.is_file()}
    record = {"product": manifest["name"], "version": manifest["version"],
              "withDemos": with_demos, "withIntegrations": with_demos or with_integrations, "files": hashes}
    (stage / "source-manifest.json").write_text(json.dumps(record, indent=2) + "\n",
                                              encoding="utf-8", newline="\n")
    with zipfile.ZipFile(archive, "x", zipfile.ZIP_DEFLATED) as result:
        for p in sorted(stage.rglob("*")):
            if p.is_file():
                result.write(p, Path(folder_name) / p.relative_to(stage))
    # Verify archived bytes before publishing either delivery artifact.
    with zipfile.ZipFile(archive) as result:
        expected = {f"{folder_name}/{name}" for name in hashes}
        expected.add(f"{folder_name}/source-manifest.json")
        if set(result.namelist()) != expected:
            raise ValueError("Archive file list does not match the delivery manifest")
        for name, digest in hashes.items():
            if hashlib.sha256(result.read(f"{folder_name}/{name}")).hexdigest() != digest:
                raise ValueError(f"Archive digest does not match: {name}")
        if json.loads(result.read(f"{folder_name}/source-manifest.json")) != record:
            raise ValueError("Archived source manifest does not match")


def export_product(root, product_name, output, with_demos=False, with_integrations=False,
                   customer=False, maintainer=None):
    root, output = Path(root).resolve(), Path(output).resolve()
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", product_name):
        raise ValueError("Product must name a direct child of products/")
    product = workspace_path(root, f"products/{product_name}")
    manifest = json.loads((product / "product.json").read_text(encoding="utf-8"))
    if manifest["name"] != product_name or not re.fullmatch(r"\d+\.\d+\.\d+", manifest["version"]):
        raise ValueError("Product manifest name/version does not match its build directory")
    if maintainer is not None and (not maintainer.strip() or any(c in maintainer for c in "\r\n\0")):
        raise ValueError("Source attribution must be a nonempty single-line --maintainer value")
    if maintainer and not customer:
        raise ValueError("--maintainer requires --customer")
    archive = output.with_name(output.name + ".zip")
    if output.exists() or archive.exists():
        raise ValueError("Output already exists; choose a new directory")
    if output == root or root in output.parents and "dist" not in output.relative_to(root).parts:
        raise ValueError("Export inside the workspace must be under dist/")
    shared = []
    for name in manifest["shared"]:
        path = workspace_path(root, name)
        if not path.is_relative_to(root / "shared") or not (path / "CMakeLists.txt").is_file():
            raise ValueError(f"Shared build module is missing CMakeLists.txt: {name}")
        shared.append(path.relative_to(root))
    selection = [f"products/{product_name}", *manifest["shared"], *manifest["dependencies"],
                 *manifest.get("buildModules", []),
                 *manifest.get("documentation", []), "cmake/Dependencies.cmake",
                 "dependencies.lock.json", ".clang-format", ".editorconfig", "LICENSE"]
    integration_modules = []
    if with_integrations or with_demos:
        for name in manifest.get("integrationModules", []):
            path = workspace_path(root, name)
            if not (path / "CMakeLists.txt").is_file():
                raise ValueError(f"Integration build module is missing CMakeLists.txt: {name}")
            integration_modules.append(path.relative_to(root))
        selection += [*manifest.get("integrationModules", []), *manifest.get("integrationDependencies", [])]
    demo_modules = []
    required = [product / "CMakeLists.txt", product / "docs/Integration.md"]
    if with_demos:
        selection += [*manifest["demoModules"], *manifest["demoDependencies"]]
        for name in manifest["demoModules"]:
            path = workspace_path(root, name)
            if not (path / "CMakeLists.txt").is_file():
                raise ValueError(f"Demo build module is missing CMakeLists.txt: {name}")
            demo_modules.append(path.relative_to(root))
        required.append(product / "examples/CMakeLists.txt")
    for path in required:
        if not path.is_file():
            raise ValueError(f"Required build/documentation file is missing: {path.relative_to(root).as_posix()}")
    files = collect_files(root, selection, with_demos, with_integrations)
    if customer:
        files = select_customer_files(files, root, manifest)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=f".{output.name}-", dir=output.parent) as temporary:
        stage = Path(temporary) / "source"
        stage.mkdir()
        for relative, source in files.items():
            destination = stage / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, destination)
        write_project(stage, manifest, shared, demo_modules, with_demos, integration_modules)
        lock = included_lock(root, stage)
        (stage / "dependencies.lock.json").write_text(json.dumps(lock, indent=2) + "\n",
                                                     encoding="utf-8", newline="\n")
        if customer:
            write_customer_package(stage, manifest, with_demos, with_demos or with_integrations, maintainer)
            validate_customer_documents(stage)
        staged_archive = Path(temporary) / "source.zip"
        write_archive(stage, staged_archive, output.name, manifest, with_demos, with_integrations)
        if output.exists() or archive.exists():
            raise ValueError("Output appeared during export; choose a new directory")
        stage.rename(output)
        try:
            # Exclusive creation preserves an archive that appeared during publication.
            with archive.open("xb") as destination:
                try:
                    with staged_archive.open("rb") as source:
                        shutil.copyfileobj(source, destination)
                except BaseException:
                    destination.close()
                    archive.unlink()
                    raise
        except BaseException:
            output.rename(stage)
            raise
    return archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("product")
    parser.add_argument("--output", type=Path, required=True, help="New output directory; never overwritten")
    parser.add_argument("--with-demos", action="store_true", help="Include internal Windows comparison hosts")
    parser.add_argument("--with-integrations", action="store_true", help="Include optional platform and renderer adapters")
    parser.add_argument("--customer", action="store_true", help="Add consumer entry points and source status")
    parser.add_argument("--maintainer", help="Optional source-package attribution")
    args = parser.parse_args()
    try:
        archive = export_product(Path(__file__).resolve().parents[1], args.product,
                                 args.output, args.with_demos, args.with_integrations,
                                 args.customer, args.maintainer)
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
    print(f"Exported {args.product}: {archive.with_suffix('')}")


if __name__ == "__main__":
    main()
