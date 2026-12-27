"""Build portable product usage references from public headers and compiled recipes."""

import argparse
import hashlib
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]


def relative_file(root, name):
    path = (root / name).resolve()
    if not path.is_relative_to(root.resolve()) or not path.is_file():
        raise ValueError(f"Expected an existing source file inside {root.name}: {name}")
    return path


def public_headers(root, manifest):
    files = list((root / "include").rglob("*.h"))
    for module in manifest["shared"]:
        files.extend((ROOT / module / "include").rglob("*.h"))
    return {path.resolve() for path in files}


def load_product(root):
    manifest = json.loads((root / "product.json").read_text(encoding="utf-8"))
    config = json.loads((root / "docs/usage.json").read_text(encoding="utf-8"))
    if not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", config["skill"]):
        raise ValueError("Invalid skill name")
    expected = public_headers(root, manifest)
    assigned = []
    ids = set()
    for group in config["groups"]:
        if group["id"] in ids or not re.fullmatch(r"[a-z][a-z0-9-]*", group["id"]):
            raise ValueError("Invalid or repeated API group")
        ids.add(group["id"])
        for name in group["headers"]:
            assigned.append(relative_file(ROOT, name))
    if len(set(assigned)) != len(assigned) or set(assigned) != expected:
        missing = sorted(str(p.relative_to(ROOT)) for p in expected - set(assigned))
        extra = sorted(str(p.relative_to(ROOT)) for p in set(assigned) - expected)
        raise ValueError(f"Public API coverage mismatch: missing={missing}, extra={extra}")
    checks = config.get("componentChecks")
    if checks is not None:
        components = {p.stem for p in (root / "include").rglob("*.h")}
        if set(checks) != components:
            raise ValueError(f"Component checklist coverage mismatch: "
                             f"missing={sorted(components - set(checks))}, "
                             f"extra={sorted(set(checks) - components)}")
        for component, localized in checks.items():
            for language in ("zh", "en"):
                items = localized.get(language)
                if not isinstance(items, list) or not items or any(
                        not isinstance(item, str) or not item.strip() for item in items):
                    raise ValueError(f"Invalid {language} checklist: {component}")
    assets = [root / "samples/Frame.cpp", root / "samples/Recipes.cpp"]
    assets += [relative_file(root, recipe["file"]) for recipe in config["recipes"]]
    if len({p.name for p in assets}) != len(assets):
        raise ValueError("Recipe asset names must be distinct")
    return manifest, config, assigned, assets


def include_name(path):
    return path.as_posix().split("/include/", 1)[1]


def api_group(manifest, group, language):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    title = group["title"][language]
    intro = ("Generated from public headers. Declarations, parameter types, default values and comments "
             "are copied without C++ parsing. Do not edit this generated reference." if english else
             "从公开头文件生成，保留声明、参数类型、默认值和原注释，不用正则猜测 C++ 接口。请勿手改生成内容。")
    lines = [f"# {manifest['name']} {manifest['version']} · {title}", "",
             "[中文](" + group["id"] + ".md) | **English**" if english else
             "**中文** | [English](" + group["id"] + ".en.md)", "",
             f"[API index](index{suffix})", "", intro, ""]
    lines += ["- " + note for note in group["notes"][language]]
    for name in group["headers"]:
        path = ROOT / name
        lines += ["", f"## {include_name(path)}", "", "```cpp",
                  path.read_text(encoding="utf-8").rstrip(), "```"]
    return "\n".join(lines) + "\n"


def api_index(manifest, config, language, portable):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    title = "Public API index" if english else "公开 API 索引"
    lines = [f"# {manifest['name']} {manifest['version']} · {title}", "",
             "[中文](index.md) | **English**" if english else "**中文** | [English](index.en.md)", "",
             config["scope"][language], "",
             ("Open only the relevant group. Exact overloads and options follow the source headers; "
              "do not infer another product's API." if english else
              "按任务读取对应分组；完整重载和 Options 以各分组中的源码头声明为准，不能推断其他产品拥有相同接口。"), "",
             "| Group | Public headers |" if english else "| 分组 | 公开头文件 |",
             "|---|---|"]
    for group in config["groups"]:
        names = ", ".join("`" + Path(p).name + "`" for p in group["headers"])
        lines.append(f"| [{group['title'][language]}]({group['id']}{suffix}) | {names} |")
    lines += ["", ("Every public header of this product and its shared modules is assigned once. "
                    "The source manifest records the product version and input SHA-256 digests." if english else
                    "本产品与所依赖共享模块的每个公开头都恰好归入一个分组。来源清单记录产品版本和输入文件 SHA-256。"), ""]
    if portable:
        lines += [("This skill is a usage aid, not the C++ library. Add the matching product source "
                   "package to the application and link its public CMake target." if english else
                   "Skill 是使用资料，不包含 C++ 库实现；应用仍需接入匹配版本的产品源码包并链接公开 CMake 目标。"), ""]
    return "\n".join(lines)


def recipes_document(manifest, config, language, portable):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    filename = "recipes" if portable else "Usage"
    title = "Usage and recipes" if english else "用法与组合模板"
    asset_prefix = "../assets/recipes/" if portable else "../samples/recipes/"
    lines = [f"# {manifest['name']} · {title}", "",
             f"[中文]({filename}.md) | **English**" if english else
             f"**中文** | [English]({filename}.en.md)", "", config["scope"][language], "",
             "## Frame and state" if english else "## 帧与状态", ""]
    lines += ["- " + note for note in config["rules"][language]]
    lines += ["", "## Parameters and results" if english else "## 参数与返回值", "",
              "| Parameter | Contract |" if english else "| 参数 | 约定 |", "|---|---|"]
    for parameter in config["parameters"]:
        lines.append(f"| `{parameter['name']}` | {parameter[language]} |")
    lines += ["", "## Composable recipes" if english else "## 可组合模板", ""]
    for recipe in config["recipes"]:
        lines += [f"### {recipe['title'][language]}", "", recipe["notes"][language], "",
                  f"[{Path(recipe['file']).name}]({asset_prefix}{Path(recipe['file']).name})", ""]
    if portable:
        lines += [("Copy the assets directory while preserving its structure. `Recipes.cpp` includes "
                   "`recipes/Menu.h`. `Frame.cpp` is the minimal headless example. "
                   "These programs generate render data without opening a window or presenting pixels." if english else
                   "按原目录结构复制 assets，即可组合模板；`Recipes.cpp` 引用 `recipes/Menu.h`。"
                   "`Frame.cpp` 是最小无图形设备样例。两者生成绘制数据，不创建窗口或呈现画面。"), ""]
    else:
        lines += [("The templates are compiled together by `samples/Recipes.cpp`. Build the public sample "
                   "target with `MELDRA_UI_BUILD_SAMPLES=ON`; the recipe target is `" + manifest['name'] +
                   ".Recipes`. All examples link only the public product target." if english else
                   "模板由 `samples/Recipes.cpp` 一起编译；打开 `MELDRA_UI_BUILD_SAMPLES=ON`，构建 `" +
                   manifest['name'] + ".Recipes`。所有样例只链接产品公开目标。"), ""]
    lines += [("API declarations: " if english else "参数声明：") +
              f"[API]({'api-' if portable else 'api/'}index{suffix})", ""]
    return "\n".join(lines)


def component_checklists(root, config, language):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    lines = ["# Component checklists" if english else "# 组件核对清单", "",
             "[中文](component-checklists.md) | **English**" if english else
             "**中文** | [English](component-checklists.en.md)", "",
             ("Read only affected rows, then the linked API. Shared contracts: LU once, stable IDs, "
              "caller-owned state, pure measurement, single content submission. "
              "After a verified issue, update its row in docs/usage.json; regenerate instead of editing this file."
              if english else
              "只读受影响组件及所链 API。共同约定：LU 只换算一次、稳定 ID、状态由调用方持有、纯测量、内容只提交一次。"
              "新问题验证后更新 docs/usage.json 对应条目并重新生成，不手改此文件。"), ""]
    for group in config["groups"]:
        headers = [p for p in group["headers"] if (ROOT / p).is_relative_to(root / "include")]
        if not headers:
            continue
        lines += [f"## {group['title'][language]}", "",
                  "| Component | Check |" if english else "| 组件 | 核对项 |", "|---|---|"]
        for header in headers:
            component = Path(header).stem
            items = " ".join("☐ " + item for item in config["componentChecks"][component][language])
            lines.append(f"| [{component}](api-{group['id']}{suffix}) | {items} |")
        lines.append("")
    return "\n".join(lines)


def load_skill_catalog(root):
    path = root / "skills-src/catalog.json"
    if not path.is_file():
        raise ValueError("Missing shared skill catalog: skills-src/catalog.json")
    catalog = json.loads(path.read_text(encoding="utf-8"))
    for key in ("guides", "adapters", "schemes"):
        if not catalog.get(key):
            raise ValueError(f"Skill catalog needs a nonempty {key} section")
    for collection, id_key in (("adapters", "adapters"), ("schemes", "schemes")):
        ids = [item["id"] for item in catalog[collection]]
        if len(set(ids)) != len(ids):
            raise ValueError(f"Repeated {id_key} id in skills-src/catalog.json")
    return catalog


def select_skill_schemes(manifest, catalog):
    declared = manifest.get("skillSchemes")
    if not isinstance(declared, list) or not declared:
        raise ValueError(f"{manifest['name']} product.json must declare skillSchemes")
    schemes = {item["id"]: item for item in catalog["schemes"]}
    adapters = {item["id"]: item for item in catalog["adapters"]}
    modules = set(manifest.get("integrationModules", []))
    selected = []
    used_adapter_ids = []
    for scheme_id in declared:
        if scheme_id in selected:
            raise ValueError(f"Repeated skill scheme: {scheme_id}")
        scheme = schemes.get(scheme_id)
        if scheme is None:
            raise ValueError(f"Unknown skill scheme for {manifest['name']}: {scheme_id}")
        for module in scheme.get("requiresModules", []):
            if module not in modules:
                raise ValueError(f"Scheme {scheme_id} requires absent integration module: {module}")
        for guide in scheme.get("guides", []):
            if guide not in catalog["guides"]:
                raise ValueError(f"Scheme {scheme_id} references unknown guide: {guide}")
        for adapter_id in scheme.get("adapters", []):
            adapter = adapters.get(adapter_id)
            if adapter is None:
                raise ValueError(f"Scheme {scheme_id} references unknown adapter: {adapter_id}")
            if adapter["module"] not in modules:
                raise ValueError(f"Scheme {scheme_id} adapter {adapter_id} needs absent module: {adapter['module']}")
            if adapter_id not in used_adapter_ids:
                used_adapter_ids.append(adapter_id)
        selected.append(scheme_id)
    covered_modules = {adapters[adapter_id]["module"] for adapter_id in used_adapter_ids}
    uncovered = sorted(modules - covered_modules)
    if uncovered:
        raise ValueError("Integration modules missing from declared skill schemes: " + ", ".join(uncovered))
    ordered_adapters = [adapters[item["id"]] for item in catalog["adapters"] if item["id"] in used_adapter_ids]
    return [schemes[scheme_id] for scheme_id in selected], ordered_adapters


def adapter_header_paths(root, adapter):
    include_rel = adapter.get("include")
    include_dir = root / include_rel if include_rel else root / adapter["module"] / "include"
    if not include_dir.is_dir():
        raise ValueError(f"Adapter {adapter['id']} include directory is missing: {include_dir.relative_to(root)}")
    headers = sorted(include_dir.rglob("*.h"))
    if not headers:
        raise ValueError(f"Adapter {adapter['id']} has no public headers under {include_dir.relative_to(root)}")
    return headers


def guide_text(root, guide_id, guide, language):
    suffix = ".en.md" if language == "en" else ".md"
    source_base = guide["source"]
    source = root / f"{source_base}{suffix}"
    if not source.is_file():
        raise ValueError(f"Missing guide source: {source.relative_to(root)}")
    text = source.read_text(encoding="utf-8")
    stem = Path(source_base).name
    text = text.replace(f"]({stem}.md)", f"]({guide_id}.md)")
    text = text.replace(f"]({stem}.en.md)", f"]({guide_id}.en.md)")
    return text, source


def schemes_document(manifest, selected, catalog, language):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    heading = "Hosting schemes" if english else "宿主接入方案"
    intro = ("Only schemes declared by this product manifest are listed. Source packages and the installed "
             "static SDK expose different targets; never infer an unlisted target."
             if english else
             "这里只列出本产品清单声明的方案。源码包与已安装静态 SDK 暴露的目标不同，不要推断未列出的目标存在。")
    lines = [f"# {manifest['name']} {manifest['version']} · {heading}", "",
             "[中文](schemes.md) | **English**" if english else "**中文** | [English](schemes.en.md)", "",
             f"[API index](api-index{suffix})", "", intro, "",
             "| Scheme | Package | Targets | References | Template |" if english else
             "| 方案 | 包形态 | 目标 | 参考 | 模板 |", "|---|---|---|---|---|"]
    for scheme in selected:
        title = scheme["title"][language]
        name = f"**{title}**<br>`{scheme['id']}`"
        package = scheme["package"][language]
        targets = "<br>".join("`" + item.replace("{product.target}", manifest["target"]) + "`"
                             for item in scheme["targets"])
        references = [f"[{guide}]({guide}{suffix})" for guide in scheme.get("guides", [])]
        if scheme.get("adapters"):
            references.append(f"[adapters](api-adapters{suffix})")
        reference_cell = " · ".join(references) if references else "—"
        asset = scheme.get("asset")
        if asset == "source-ui":
            template = "[assets/](../assets/CMakeLists.txt)"
        elif asset:
            template = f"[assets/{asset}/](../assets/{asset}/CMakeLists.txt)"
        else:
            template = "—"
        lines.append(f"| {name} | {package} | {targets} | {reference_cell} | {template} |")
    for scheme in selected:
        lines += ["", f"### {scheme['title'][language]} (`{scheme['id']}`)", "", scheme["notes"][language]]
    return "\n".join(lines) + "\n"


def adapters_document(manifest, adapters, selected, language):
    english = language == "en"
    suffix = ".en.md" if english else ".md"
    heading = "Optional adapter API index" if english else "可选适配器 API 索引"
    intro = ("Only adapters used by schemes declared in this product manifest are listed. Adapter snapshots "
             "do not mean the default source package or static SDK contains them."
             if english else
             "这里只列出本产品清单声明的方案实际使用的适配器。出现快照不代表默认源码包或静态 SDK 包含它。")
    lines = [f"# {manifest['name']} {manifest['version']} · {heading}", "",
             "[中文](api-adapters.md) | **English**" if english else "**中文** | [English](api-adapters.en.md)",
             "", f"[API index](api-index{suffix}) · [Schemes](schemes{suffix})", "", intro, "",
             "| Adapter | Module | API snapshot | Used by |" if english else
             "| 适配器 | 模块 | API 快照 | 用于方案 |", "|---|---|---|---|"]
    for adapter in adapters:
        used_by = [scheme['title'][language] for scheme in selected if adapter["id"] in scheme.get("adapters", [])]
        lines.append(f"| {adapter['title'][language]} | `{adapter['module']}` | "
                     f"[{adapter['id']}](api-adapter-{adapter['id']}{suffix}) | {', '.join(used_by)} |")
    return "\n".join(lines) + "\n"


def file_digests(root, paths):
    unique = {path.resolve() for path in paths}
    return {path.relative_to(root).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
            for path in sorted(unique)}


def outputs(product_root):
    product_root = Path(product_root)
    workspace = product_root.parents[1]
    manifest, config, headers, assets = load_product(product_root)
    catalog = load_skill_catalog(workspace)
    selected, adapters = select_skill_schemes(manifest, catalog)
    skill = product_root / "skills" / config["skill"]
    result = {}
    adapter_headers = {adapter["id"]: adapter_header_paths(workspace, adapter) for adapter in adapters}
    guides = catalog["guides"]
    used_guides = []
    for scheme in selected:
        for guide_id in scheme.get("guides", []):
            if guide_id not in used_guides:
                used_guides.append(guide_id)
    for language in ("zh", "en"):
        suffix = ".en.md" if language == "en" else ".md"
        if "componentChecks" in config:
            result[skill / f"references/component-checklists{suffix}"] = component_checklists(
                product_root, config, language)
        for guide_id in used_guides:
            content, _ = guide_text(workspace, guide_id, guides[guide_id], language)
            result[skill / f"references/{guide_id}{suffix}"] = content
        result[skill / f"references/schemes{suffix}"] = schemes_document(manifest, selected, catalog, language)
        result[skill / f"references/api-adapters{suffix}"] = adapters_document(manifest, adapters, selected, language)
        for adapter in adapters:
            adapter_group = {"id": f"api-adapter-{adapter['id']}", "title": adapter["title"],
                             "headers": [path.relative_to(workspace).as_posix()
                                         for path in adapter_headers[adapter["id"]]],
                             "notes": adapter["notes"]}
            content = api_group(manifest, adapter_group, language).replace("](index", "](api-index")
            result[skill / f"references/api-adapter-{adapter['id']}{suffix}"] = content
        result[product_root / f"docs/api/index{suffix}"] = api_index(manifest, config, language, False)
        index = api_index(manifest, config, language, True)
        # Portable references live together and use api- prefixes for all API pages.
        for group in config["groups"]:
            content = api_group(manifest, group, language)
            result[product_root / f"docs/api/{group['id']}{suffix}"] = content
            portable = content.replace("](index", "](api-index").replace("](" + group["id"], "](api-" + group["id"])
            result[skill / f"references/api-{group['id']}{suffix}"] = portable
            index = index.replace("](" + group["id"], "](api-" + group["id"])
        index = index.replace("](index", "](api-index")
        result[skill / f"references/api-index{suffix}"] = index
        result[product_root / f"docs/Usage{suffix}"] = recipes_document(manifest, config, language, False)
        result[skill / f"references/recipes{suffix}"] = recipes_document(manifest, config, language, True)
    asset_sources = []
    template_sources = []
    for scheme in selected:
        asset = scheme.get("asset")
        if asset == "source-ui":
            for source in assets:
                result[skill / "assets" / source.relative_to(product_root / "samples")] = source.read_text(
                    encoding="utf-8")
                asset_sources.append(source)
            result[skill / "assets/CMakeLists.txt"] = "\n".join([
                "cmake_minimum_required(VERSION 3.24)",
                f"project({manifest['name']}Usage LANGUAGES CXX)",
                'if(NOT MELDRA_UI_SOURCE_DIR)',
                '    message(FATAL_ERROR "Pass -DMELDRA_UI_SOURCE_DIR=<matching product package or workspace>")',
                "endif()",
                'set(MELDRA_UI_BUILD_DEMOS OFF CACHE BOOL "Internal demos")',
                'set(MELDRA_UI_BUILD_SAMPLES OFF CACHE BOOL "Product samples")',
                'set(BUILD_TESTING OFF CACHE BOOL "Internal tests")',
                'add_subdirectory("${MELDRA_UI_SOURCE_DIR}" product-source)',
                "add_executable(Usage Recipes.cpp)",
                f"target_link_libraries(Usage PRIVATE {manifest['target']})",
                "target_compile_features(Usage PRIVATE cxx_std_20)",
                'target_compile_options(Usage PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")', ""])
        elif asset:
            template_dir = workspace / "skills-src/templates" / manifest["name"] / asset
            if not template_dir.is_dir():
                raise ValueError(f"Missing skill template for {manifest['name']} asset {asset}")
            files = sorted(path for path in template_dir.rglob("*") if path.is_file())
            if not files:
                raise ValueError(f"Empty skill template for {manifest['name']} asset {asset}")
            for source in files:
                result[skill / "assets" / asset / source.relative_to(template_dir)] = source.read_text(
                    encoding="utf-8")
                template_sources.append(source)
    inputs = headers + asset_sources + [product_root / "product.json", product_root / "docs/usage.json"]
    optional_paths = [path for adapter in adapters for path in adapter_headers[adapter["id"]]]
    skill_paths = [workspace / "skills-src/catalog.json", *template_sources]
    for guide_id in used_guides:
        source_base = guides[guide_id]["source"]
        matches = list(workspace.glob(f"{source_base}.*md"))
        for source in matches:
            if source_base.startswith("integration/"):
                optional_paths.append(source)
            elif source_base.startswith("skills-src/"):
                skill_paths.append(source)
            else:
                inputs.append(source)
    record = {"product": manifest["name"], "version": manifest["version"], "skill": config["skill"],
              "inputs": file_digests(workspace, inputs),
              "optionalInputs": file_digests(workspace, optional_paths),
              "skillSources": file_digests(workspace, skill_paths),
              "schemes": {scheme["id"]: {
                  "targets": [item.replace("{product.target}", manifest["target"]) for item in scheme["targets"]],
                  "adapters": scheme.get("adapters", []),
                  "guides": scheme.get("guides", []),
                  "asset": scheme.get("asset")} for scheme in selected},
              "adapters": {adapter["id"]: {
                  "module": adapter["module"],
                  "headers": [path.relative_to(workspace).as_posix() for path in adapter_headers[adapter["id"]]]}
                  for adapter in adapters}}
    result[skill / "references/source-manifest.json"] = json.dumps(record, indent=2) + "\n"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("product", nargs="?", help="Product directory name; default: all configured products")
    parser.add_argument("--check", action="store_true", help="Check coverage and generated content without writing")
    args = parser.parse_args()
    roots = [ROOT / "products" / args.product] if args.product else sorted((ROOT / "products").iterdir())
    if args.product and (not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", args.product)):
        parser.error("Expected a direct product directory name")
    generated = {}
    for root in roots:
        if (root / "docs/usage.json").is_file():
            generated.update(outputs(root))
        elif args.product:
            parser.error("Product has no usage catalog")
    stale = []
    for path, content in generated.items():
        if not path.is_file() or path.read_text(encoding="utf-8") != content:
            stale.append(path.relative_to(ROOT).as_posix())
            if not args.check:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(content, encoding="utf-8", newline="\n")
    if args.check and stale:
        raise SystemExit("Stale usage references:\n" + "\n".join(stale))
    print(f"{len(generated)} generated usage files checked; {len(stale)} " +
          ("stale" if args.check else "updated"))


if __name__ == "__main__":
    main()
