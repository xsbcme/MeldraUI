"""Check public API coverage, drift detection and portable skill resources."""

from pathlib import Path
import re
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import UpdateUsageSkills as usage


class UsageSkillsTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        # Windows TEMP may use an 8.3 alias; compare canonical filesystem paths.
        self.root = Path(self.temporary.name).resolve()
        for name in ("VioletUI", "SlateUI"):
            source = usage.ROOT / "products" / name
            target = self.root / "products" / name
            for folder in ("include", "samples", "docs"):
                shutil.copytree(source / folder, target / folder)
            shutil.copy2(source / "product.json", target / "product.json")
        for name in ("Layout", "UiCore", "UiRuntime"):
            shutil.copytree(usage.ROOT / "shared" / name / "include",
                            self.root / "shared" / name / "include")
        (self.root / "docs").mkdir()
        for suffix in (".md", ".en.md"):
            relative = f"docs/Host-Integration-Migration{suffix}"
            shutil.copy2(usage.ROOT / relative, self.root / relative)
        for source in (usage.ROOT / "integration").glob("**/include"):
            shutil.copytree(source, self.root / source.relative_to(usage.ROOT))

    def generated(self, name="VioletUI"):
        with patch.object(usage, "ROOT", self.root):
            return usage.outputs(self.root / "products" / name)

    def test_checked_in_references_are_current(self):
        result = subprocess.run([sys.executable, "-B", str(usage.ROOT / "tools/UpdateUsageSkills.py"), "--check"],
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_new_public_header_requires_catalog_assignment(self):
        (self.root / "products/VioletUI/include/violet_ui/New.h").write_text("#pragma once\n")
        with self.assertRaisesRegex(ValueError, "coverage mismatch"):
            self.generated()

    def test_component_checklist_requires_all_product_headers_and_both_languages(self):
        path = self.root / "products/VioletUI/docs/usage.json"
        original = json.loads(path.read_text(encoding="utf-8"))
        for language in (None, "zh", "en"):
            with self.subTest(language=language):
                catalog = json.loads(json.dumps(original))
                if language is None:
                    del catalog["componentChecks"]["Table"]
                else:
                    catalog["componentChecks"]["Table"][language] = []
                path.write_text(json.dumps(catalog), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "[Cc]hecklist"):
                    self.generated()

    def test_foreign_product_header_is_rejected(self):
        path = self.root / "products/SlateUI/docs/usage.json"
        source = path.read_text(encoding="utf-8")
        source = source.replace("products/SlateUI/include/slate_ui/Context.h",
                                "products/VioletUI/include/violet_ui/Context.h")
        path.write_text(source, encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "coverage mismatch"):
            self.generated("SlateUI")

    def test_changed_api_and_template_change_generated_snapshot(self):
        before = self.generated()
        header = self.root / "products/VioletUI/include/violet_ui/widgets/Input.h"
        header.write_text(header.read_text(encoding="utf-8") + "\n// Changed API contract.\n", encoding="utf-8")
        recipe = self.root / "products/VioletUI/samples/recipes/Settings.h"
        recipe.write_text(recipe.read_text(encoding="utf-8") + "\n// Changed recipe.\n", encoding="utf-8")
        after = self.generated()
        skill = self.root / "products/VioletUI/skills/violet-ui"
        for relative in ("references/api-forms.en.md", "references/source-manifest.json",
                         "assets/recipes/Settings.h"):
            self.assertNotEqual(before[skill / relative], after[skill / relative])

    def test_portable_links_and_includes_stay_inside_each_skill(self):
        for name, skill_name in (("VioletUI", "violet-ui"), ("SlateUI", "slate-ui")):
            generated = self.generated(name)
            skill = self.root / "products" / name / "skills" / skill_name
            entry = usage.ROOT / "products" / name / "skills" / skill_name / "SKILL.md"
            generated[skill / "SKILL.md"] = entry.read_text(encoding="utf-8")
            for path, content in generated.items():
                if not path.is_relative_to(skill) or path.suffix != ".md":
                    continue
                # Header snapshots contain source comments, so inspect only Markdown outside code.
                prose = re.sub(r"```[\s\S]*?```", "", content)
                for link in re.findall(r"\]\(([^)]+)\)", prose):
                    target = (path.parent / link).resolve()
                    self.assertTrue(target.is_relative_to(skill), link)
                    self.assertIn(target, generated, link)
            assets = skill / "assets"
            self.assertIn(assets / "recipes/Menu.h", generated)
            self.assertIn(assets / "CMakeLists.txt", generated)
            for path, content in generated.items():
                if path.is_relative_to(assets) and path.suffix in (".h", ".cpp"):
                    for include in re.findall(r'^#include "([^"]+)"', content, re.MULTILINE):
                        self.assertIn((path.parent / include).resolve(), generated, include)

    def test_host_guide_and_optional_headers_update_portable_snapshot(self):
        before = self.generated()
        guide = self.root / "docs/Host-Integration-Migration.en.md"
        guide.write_text(guide.read_text(encoding="utf-8") + "\nUpdated shutdown guidance.\n", encoding="utf-8")
        header = self.root / "integration/execution/include/meldra/execution/Executor.h"
        header.write_text(header.read_text(encoding="utf-8") + "\n// Updated optional contract.\n", encoding="utf-8")
        after = self.generated()
        skill = self.root / "products/VioletUI/skills/violet-ui"
        for relative in ("references/host-integration.en.md", "references/api-host.en.md",
                         "references/source-manifest.json"):
            self.assertNotEqual(before[skill / relative], after[skill / relative])
        record = json.loads(after[skill / "references/source-manifest.json"])
        self.assertIn("docs/Host-Integration-Migration.en.md", record["inputs"])
        self.assertIn(header.relative_to(self.root).as_posix(), record["optionalInputs"])
        self.assertFalse(any(p.startswith("integration/") for p in record["inputs"]))

    def test_host_snapshot_matches_product_optional_modules(self):
        skill = self.root / "products/SlateUI/skills/slate-ui"
        generated = self.generated("SlateUI")
        snapshot = generated[skill / "references/api-host.en.md"]
        self.assertIn("VulkanOptions", snapshot)
        self.assertNotIn("class Executor", snapshot)


if __name__ == "__main__":
    unittest.main()
