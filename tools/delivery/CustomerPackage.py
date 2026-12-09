"""Create product-consumer entry points before source manifest/ZIP verification."""

import json
from pathlib import Path
from .CustomerContents import write_customer_metadata


TEMPLATES = Path(__file__).resolve().parents[1] / "templates/customer"


def write_dependency_notices(stage):
    lock = json.loads((stage / "dependencies.lock.json").read_text(encoding="utf-8"))
    notices = {
        "imgui": ("Dear ImGui", "MIT", "LICENSE.txt"),
        "volk": ("volk", "MIT", "LICENSE.md"),
        "vulkan-headers": ("Vulkan-Headers", "Per-file SPDX; Apache-2.0 or MIT", "LICENSE.md"),
        "font": ("Noto Sans SC", "SIL Open Font License 1.1", "OFL.txt"),
    }
    for english in (False, True):
        suffix = ".en.md" if english else ".md"
        lines = (["# Included third-party notices", "", "[中文](THIRD_PARTY_NOTICES.md) | **English**", "",
                  "This inventory covers only dependencies included in this package. Original copyright, license and file-specific notices remain authoritative. Project-owned code has a separate license status; preserve independently granted third-party rights.", "",
                  "| Dependency | Version / pinned source | License | Original notice |", "|---|---|---|---|"] if english else
                 ["# 随包第三方说明", "", "**中文** | [English](THIRD_PARTY_NOTICES.en.md)", "",
                  "本清单只列本包实际包含的依赖。原始版权、许可与逐文件声明保持有效；项目自有代码的许可状态与第三方独立授予的权利分别说明。", "",
                  "| 依赖 | 版本 / 固定来源 | 许可 | 原始声明 |", "|---|---|---|---|"])
        for key, entry in lock.items():
            if key not in notices:
                raise ValueError(f"Customer dependency needs an original-license entry: {key}")
            title, license_name, filename = notices[key]
            path = Path(entry["path"])
            if (stage / path).is_file():
                path = path.parent
            notice = path / filename
            if not (stage / notice).is_file():
                raise ValueError(f"Customer dependency license is missing: {notice}")
            pinned = " / ".join(str(entry[p]) for p in ("version", "commit") if p in entry)
            lines.append(f"| {title} | {pinned} | {license_name} | [{filename}]({notice.as_posix()}) |")
        lines += ["", ("Exact dependency records are in dependencies.lock.json. Font bytes retain their SHA-256. Vulkan-Headers also carries LICENSES and per-file SPDX notices; retain those alongside the source. A static executable still needs notices for included dependencies." if english else
                       "完整固定记录见 dependencies.lock.json，字体文件保留 SHA-256。Vulkan-Headers 同时保留 LICENSES 与逐文件 SPDX 声明；分发时一并保留。静态可执行程序仍应保留所含依赖的许可声明。"), ""]
        (stage / f"THIRD_PARTY_NOTICES{suffix}").write_text("\n".join(lines), encoding="utf-8", newline="\n")


def write_customer_package(stage, manifest, with_demos, with_integrations, maintainer):
    name = manifest["name"]
    profile = manifest.get("delivery", {})
    backends = profile.get("demoBackends", []) if with_demos else []
    if with_demos and (not backends or any(b not in {"Dx9", "Dx11", "Dx12", "Vulkan"} for b in backends)):
        raise ValueError("Customer delivery needs valid delivery.demoBackends metadata")
    description = profile.get("description", {})
    if not all(description.get(lang) for lang in ("zh", "en")):
        raise ValueError("Customer delivery needs bilingual delivery.description metadata")
    product = stage / "products" / name
    catalog = json.loads((product / "docs/usage.json").read_text(encoding="utf-8"))
    skill = catalog["skill"]
    if not (product / "skills" / skill / "SKILL.md").is_file():
        raise ValueError("Customer delivery is missing its product usage skill")
    values = {
        "PRODUCT": name, "VERSION": manifest["version"], "TARGET": manifest["target"],
        "MAINTAINER": (maintainer or "MeldraUI maintainers").strip(), "SKILL": skill,
        "BACKENDS": ", ".join(backends) if backends else "—",
        "DEFAULT_MODE": "Demo" if with_demos else "Ui",
        "DEMO_AVAILABLE": "1" if with_demos else "0",
        "BACKEND_CHECKS": "\n".join(f'if /I "%backend%"=="{b}" set "supported=1"' for b in backends),
    }
    for template in sorted(TEMPLATES.rglob("*.in")):
        relative = template.relative_to(TEMPLATES).as_posix()
        if relative.startswith("products/") and relative.split("/")[1] not in {name, "@PRODUCT@"}:
            continue
        if relative.startswith("shared/") and not (stage / Path(relative).parent).exists():
            continue
        filename = relative.removesuffix(".in").replace("@PRODUCT@", name)
        english = filename.endswith(".en.md")
        language = "en" if english else "zh"
        content = template.read_text(encoding="utf-8")
        options = {**values, "DESCRIPTION": description[language]}
        for key, value in options.items():
            content = content.replace("@" + key + "@", value)
        destination = stage / filename
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(content, encoding="utf-8",
                                      newline="\r\n" if filename.endswith(".cmd") else "\n")
    write_customer_metadata(stage, manifest, skill)
    write_dependency_notices(stage)
    record = {
        "product": name, "version": manifest["version"], "profile": "customer-source",
        "maintainer": (maintainer or "MeldraUI maintainers").strip(), "sourceStatus": "SOURCE-STATUS.md",
        "licenseStatus": "MIT", "licenseFile": "LICENSE",
        "withDemos": with_demos, "withIntegrations": with_integrations, "demoBackends": backends,
        "skill": skill, "entry": "README.md",
    }
    (stage / "delivery.json").write_text(json.dumps(record, ensure_ascii=False, indent=2) + "\n",
                                         encoding="utf-8", newline="\n")
