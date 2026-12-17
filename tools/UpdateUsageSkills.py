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


def outputs(root):
    manifest, config, headers, assets = load_product(root)
    skill = root / "skills" / config["skill"]
    result = {}
    # Optional adapter snapshots document availability without adding a product dependency.
    host_headers = sorted({path.resolve() for module in manifest.get("integrationModules", [])
                           for include in (ROOT / module).rglob("include")
                           for path in include.rglob("*.h")})
    host_group = {"id": "host", "title": {"zh": "可选宿主接入", "en": "Optional host integration"},
                  "headers": [p.relative_to(ROOT).as_posix() for p in host_headers],
                  "notes": {
                      "zh": ["仅为清单声明的可选接入快照，不属于产品的强制依赖。先检查实际包内目标与头文件。"],
                      "en": ["Snapshot of optional manifest adapters, not mandatory product dependencies. Check targets and headers in the actual package first."]}}
    host_guides = []
    for language in ("zh", "en"):
        suffix = ".en.md" if language == "en" else ".md"
        if "componentChecks" in config:
            result[skill / f"references/component-checklists{suffix}"] = component_checklists(root, config, language)
        guide = relative_file(ROOT, f"docs/Host-Integration-Migration{suffix}")
        host_guides.append(guide)
        result[skill / f"references/host-integration{suffix}"] = guide.read_text(encoding="utf-8").replace(
            "](Host-Integration-Migration", "](host-integration")
        result[skill / f"references/api-host{suffix}"] = api_group(manifest, host_group, language).replace(
            "](index", "](api-index").replace("](host.", "](api-host.")
        result[root / f"docs/api/index{suffix}"] = api_index(manifest, config, language, False)
        index = api_index(manifest, config, language, True)
        # Portable references live together and use api- prefixes for all API pages.
        for group in config["groups"]:
            content = api_group(manifest, group, language)
            result[root / f"docs/api/{group['id']}{suffix}"] = content
            portable = content.replace("](index", "](api-index").replace("](" + group["id"], "](api-" + group["id"])
            result[skill / f"references/api-{group['id']}{suffix}"] = portable
            index = index.replace("](" + group["id"], "](api-" + group["id"])
        index = index.replace("](index", "](api-index")
        result[skill / f"references/api-index{suffix}"] = index
        result[root / f"docs/Usage{suffix}"] = recipes_document(manifest, config, language, False)
        result[skill / f"references/recipes{suffix}"] = recipes_document(manifest, config, language, True)
    for source in assets:
        result[skill / "assets" / source.relative_to(root / "samples")] = source.read_text(encoding="utf-8")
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
        "target_compile_features(Usage PRIVATE cxx_std_20)", ""])
    inputs = headers + assets + host_guides + [root / "product.json", root / "docs/usage.json"]
    record = {"product": manifest["name"], "version": manifest["version"], "skill": config["skill"],
              "inputs": {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                         for p in sorted(inputs)}}
    # These sources may be absent from pure-UI packages; their snapshots remain portable.
    record["optionalInputs"] = {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                                for p in host_headers}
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
