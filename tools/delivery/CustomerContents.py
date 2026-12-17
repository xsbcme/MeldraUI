"""An explicit consumer-content boundary, separate from development exports."""

import hashlib
import json
from pathlib import Path
import re
from urllib.parse import unquote


def select_customer_files(files, root, manifest):
    description = manifest.get("delivery", {}).get("description", {})
    if not all(description.get(lang) for lang in ("zh", "en")):
        raise ValueError("Customer delivery needs bilingual delivery.description metadata")
    product = Path("products") / manifest["name"]
    catalog = json.loads((root / product / "docs/usage.json").read_text(encoding="utf-8"))
    skill = catalog["skill"]
    if not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", skill):
        raise ValueError("Invalid customer usage skill name")
    documents = {product / "docs/usage.json"}
    for title in ("Usage", "Integration"):
        documents.update(product / f"docs/{title}{suffix}" for suffix in (".md", ".en.md"))
    skill_root = product / "skills" / skill
    documents.update(skill_root / p for p in ("SKILL.md", "agents/openai.yaml", "references/source-manifest.json"))
    assets = {skill_root / "assets" / p for p in ("Frame.cpp", "Recipes.cpp", "CMakeLists.txt")}
    assets.update(skill_root / "assets" / Path(recipe["file"]).relative_to("samples") for recipe in catalog.get("recipes", []))
    for group in ["index", *(g["id"] for g in catalog.get("groups", []))]:
        for suffix in (".md", ".en.md"):
            documents.add(product / f"docs/api/{group}{suffix}")
            documents.add(skill_root / f"references/api-{group}{suffix}")
    for suffix in (".md", ".en.md"):
        if "componentChecks" in catalog:
            documents.add(skill_root / f"references/component-checklists{suffix}")
        documents.add(skill_root / f"references/recipes{suffix}")
        documents.add(skill_root / f"references/host-integration{suffix}")
        documents.add(skill_root / f"references/api-host{suffix}")
        documents.add(Path(f"docs/Host-Integration-Migration{suffix}"))
    for name in manifest.get("delivery", {}).get("customerGuides", []):
        path = Path(name)
        if path.is_absolute() or ".." in path.parts or path.suffix != ".md":
            raise ValueError(f"Invalid customer guide: {name}")
        relative = product / "docs" / path
        if relative not in files:
            raise ValueError(f"Missing customer guide: {relative}")
        documents.add(relative)

    def allowed(path):
        if path.parts[0] == "third_party":
            return True  # Upstream notices remain byte-for-byte with their source snapshot.
        if path in documents or path in {Path(".clang-format"), Path(".editorconfig"), Path("LICENSE"), product / "product.json"}:
            return True
        if path.is_relative_to(product / "skills"):
            return path in assets
        if path.name == "CMakeLists.txt" or path.suffix == ".cmake":
            return True
        if path.is_relative_to(Path("integration/renderers")) and "shaders" in path.parts:
            # Checked-in shader headers are build inputs, even outside src/include.
            return path.suffix in {".h", ".hpp", ".hlsl"}
        if path.suffix in {".h", ".hpp", ".cpp", ".c", ".inl"}:
            return bool({"include", "internal", "src", "common", "samples", "examples", "assets"}.intersection(path.parts))
        if path.is_relative_to(product / "assets"):
            return path.name in {"OFL.txt", "LICENSE.txt"} or path.suffix in {".otf", ".ttf", ".png", ".svg", ".ico"}
        return False

    return {path: source for path, source in files.items() if allowed(path)}


def write_customer_metadata(stage, manifest, skill):
    """Keep build inputs; remove development export inventories from customer metadata."""
    fields = ("name", "version", "target", "shared", "dependencies", "buildModules", "integrationModules", "demoModules")
    metadata = {key: manifest[key] for key in fields if key in manifest}
    for key in ("shared", "dependencies", "buildModules", "integrationModules", "demoModules"):
        if key in metadata:
            metadata[key] = [p for p in metadata[key] if (stage / p).exists()]
    product_path = stage / "products" / manifest["name"] / "product.json"
    product_path.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8", newline="\n")
    provenance = product_path.parent / "skills" / skill / "references/source-manifest.json"
    if provenance.is_file():
        record = json.loads(provenance.read_text(encoding="utf-8"))
        for name, digest in record["inputs"].items():
            source = (stage / name).resolve()
            if not source.is_relative_to(stage.resolve()) or not source.is_file():
                raise ValueError(f"Customer skill source is missing: {name}")
            actual = hashlib.sha256(source.read_bytes()).hexdigest()
            if source != product_path.resolve() and actual != digest:
                raise ValueError(f"Customer skill source differs from its reference: {name}")
            record["inputs"][name] = actual
        provenance.write_text(json.dumps(record, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")


def validate_customer_documents(stage):
    """Do not publish documents that lead clients to excluded development material."""
    for path in stage.rglob("*.md"):
        if path.relative_to(stage).parts[0] == "third_party":
            continue
        content = path.read_text(encoding="utf-8")
        if re.search(r"tools/(?:ExportProduct|UpdateUsageSkills)|docs/(?:Architecture|Validation|Development-Standards|Component-Standards|Style-Standards|Engine-Isolation-Design|Publishing)\b", content):
            raise ValueError(f"Customer document refers to development material: {path.relative_to(stage)}")
        # Ignore fenced examples: their text can include Markdown syntax as sample data.
        content = re.sub(r"```.*?```", "", content, flags=re.S)
        for target in re.findall(r"\]\(([^)]+)\)", content):
            target = unquote(target.split("#", 1)[0].strip("<>"))
            if not target or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                continue
            resolved = (path.parent / target).resolve()
            if not resolved.is_relative_to(stage.resolve()) or not resolved.is_file():
                raise ValueError(f"Broken customer document link: {path.relative_to(stage)} -> {target}")
