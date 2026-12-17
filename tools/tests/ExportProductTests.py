"""Exercise delivery isolation and failure cleanup with tiny independent workspaces."""
import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import ExportProduct as exporter


class ExportProductTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        # Windows TEMP may use an 8.3 alias; compare canonical filesystem paths.
        self.parent = Path(self.temporary.name).resolve()
        self.root = self.parent / "workspace"
        self.output = self.parent / "delivery"
        self.write(".clang-format", "BasedOnStyle: LLVM\n")
        self.write(".editorconfig", "root = true\n")
        self.write("LICENSE", "MIT License\n\nCopyright (c) Test project contributors\n")
        self.write("cmake/Dependencies.cmake", "# pinned core\n")
        self.write("shared/Geometry/CMakeLists.txt", "# geometry\n")
        self.write("third_party/imgui/imgui.cpp", "// core\n")
        self.write("third_party/imgui/backends/renderer.cpp", "// backend\n")
        self.write("third_party/loader/loader.c", "// demo dependency\n")
        self.write("support/demo/CMakeLists.txt", "# hosts\n")
        for name in ("Amber", "Slate"):
            self.write(f"products/{name}/CMakeLists.txt", "# product\n")
            self.write(f"products/{name}/docs/Integration.md", f"{name} integration\n")
            self.write(f"products/{name}/include/Widget.h", f"// {name} only\n")
            self.write(f"products/{name}/tests/Private.cpp", "// private\n")
            self.write(f"products/{name}/examples/CMakeLists.txt", "# demo\n")
            self.write(f"products/{name}/product.json", json.dumps({
                "name": name, "version": "1.2.3", "shared": ["shared/Geometry"],
                "dependencies": ["third_party/imgui"],
                "demoModules": ["support/demo"], "demoDependencies": ["third_party/loader"]}))
        self.write("products/Amber/assets/font.bin", "font")
        self.lock = {
            "imgui": {"path": "third_party/imgui", "version": "pinned"},
            "loader": {"path": "third_party/loader", "version": "pinned"},
            "font": {"path": "products/Amber/assets/font.bin",
                     "sha256": hashlib.sha256(b"font").hexdigest()}}
        self.write("dependencies.lock.json", json.dumps(self.lock))

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")

    def manifest(self, **changes):
        path = self.root / "products/Amber/product.json"
        value = json.loads(path.read_text(encoding="utf-8"))
        value.update(changes)
        path.write_text(json.dumps(value), encoding="utf-8")

    def assert_clean(self):
        self.assertFalse(self.output.exists())
        self.assertFalse(self.output.with_name("delivery.zip").exists())
        self.assertEqual(list(self.parent.glob(".delivery-*")), [])

    def test_independent_products_and_actual_locks(self):
        for name, expected in (("Amber", {"imgui", "font"}), ("Slate", {"imgui"})):
            output = self.parent / name
            archive = exporter.export_product(self.root, name, output)
            self.assertEqual(set(json.loads((output / "dependencies.lock.json").read_text())), expected)
            self.assertEqual([p.name for p in (output / "products").iterdir()], [name])
            self.assertFalse((output / "products" / name / "examples").exists())
            self.assertFalse((output / "products" / name / "tests").exists())
            self.assertFalse((output / "third_party/imgui/backends").exists())
            cmake = (output / "CMakeLists.txt").read_text()
            self.assertIn('add_subdirectory("shared/Geometry")', cmake)
            self.assertNotIn("shared/Layout", cmake)
            self.assertNotIn("shared/UiCore", cmake)
            record = json.loads((output / "source-manifest.json").read_text())
            with zipfile.ZipFile(archive) as result:
                for path, digest in record["files"].items():
                    self.assertEqual(hashlib.sha256(result.read(f"{name}/{path}")).hexdigest(), digest)

    def test_product_build_modules_are_delivered(self):
        self.write("cmake/ProductVersion.cmake", "# product identity\n")
        self.manifest(buildModules=["cmake/ProductVersion.cmake"])
        exporter.export_product(self.root, "Amber", self.output)
        self.assertTrue((self.output / "cmake/ProductVersion.cmake").is_file())

    def test_bilingual_readmes_preserve_guide_relative_links(self):
        self.write("products/Amber/docs/Integration.md", "[Details](Details.md)\n")
        self.write("products/Amber/docs/Integration.en.md", "[Details](Details.en.md)\n")
        self.write("products/Amber/docs/Details.md", "中文\n")
        self.write("products/Amber/docs/Details.en.md", "English\n")
        exporter.export_product(self.root, "Amber", self.output)
        for suffix in (".md", ".en.md"):
            readme = (self.output / f"README{suffix}").read_text(encoding="utf-8")
            self.assertIn(f"products/Amber/docs/Integration{suffix}", readme)
            self.assertNotIn("](" + f"Details{suffix}" + ")", readme)
            guide = self.output / f"products/Amber/docs/Integration{suffix}"
            self.assertEqual(guide.read_text(encoding="utf-8"), f"[Details](Details{suffix})\n")

    def test_missing_build_module_fails_before_publication(self):
        self.manifest(buildModules=["cmake/Missing.cmake"])
        with self.assertRaisesRegex(ValueError, "does not exist"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_demo_selection(self):
        exporter.export_product(self.root, "Amber", self.output, with_demos=True)
        self.assertTrue((self.output / "products/Amber/examples/CMakeLists.txt").is_file())
        self.assertTrue((self.output / "third_party/imgui/backends/renderer.cpp").is_file())
        self.assertTrue((self.output / "support/demo/CMakeLists.txt").is_file())
        self.assertIn('add_subdirectory("support/demo")', (self.output / "CMakeLists.txt").read_text())
        self.assertEqual(set(json.loads((self.output / "dependencies.lock.json").read_text())),
                         {"imgui", "loader", "font"})

    def test_optional_integrations_without_demos(self):
        self.write("integration/platform/CMakeLists.txt", "# platform\n")
        self.write("integration/renderers/CMakeLists.txt", "# adapters\n")
        self.manifest(integrationModules=["integration/platform", "integration/renderers"],
                      integrationDependencies=["third_party/loader"])
        exporter.export_product(self.root, "Amber", self.output, with_integrations=True)
        self.assertTrue((self.output / "integration/renderers/CMakeLists.txt").is_file())
        self.assertTrue((self.output / "third_party/imgui/backends/renderer.cpp").is_file())
        self.assertFalse((self.output / "products/Amber/examples").exists())
        self.assertFalse((self.output / "support/demo").exists())
        cmake = (self.output / "CMakeLists.txt").read_text()
        self.assertIn('add_subdirectory("integration/renderers")', cmake)
        self.assertNotIn('support/demo', cmake)
        self.assertTrue(json.loads((self.output / "source-manifest.json").read_text())["withIntegrations"])

    def test_missing_integration_module_fails_before_publication(self):
        self.manifest(integrationModules=["integration/missing"])
        with self.assertRaisesRegex(ValueError, "CMakeLists"):
            exporter.export_product(self.root, "Amber", self.output, with_integrations=True)
        self.assert_clean()

    def test_missing_dependency_fails_before_publication(self):
        self.manifest(dependencies=["third_party/missing"])
        with self.assertRaisesRegex(ValueError, "does not exist"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_missing_shared_build_file(self):
        (self.root / "shared/Geometry/CMakeLists.txt").unlink()
        with self.assertRaisesRegex(ValueError, "CMakeLists"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_missing_demo_entry(self):
        (self.root / "products/Amber/examples/CMakeLists.txt").unlink()
        with self.assertRaisesRegex(ValueError, "examples/CMakeLists"):
            exporter.export_product(self.root, "Amber", self.output, True)
        self.assert_clean()

    def test_escaping_dependency(self):
        self.manifest(dependencies=["../outside"])
        with self.assertRaisesRegex(ValueError, "escapes workspace"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_copy_failure_cleans_staging(self):
        with patch.object(exporter.shutil, "copy2", side_effect=OSError("copy failed")):
            with self.assertRaisesRegex(OSError, "copy failed"):
                exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_archive_failure_cleans_staging(self):
        with patch.object(exporter, "write_archive", side_effect=OSError("archive failed")):
            with self.assertRaisesRegex(OSError, "archive failed"):
                exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_publication_failure_rolls_back_both_outputs(self):
        original = shutil.copyfileobj
        archive = self.output.with_name("delivery.zip")

        def fail_final_copy(source, destination, *args):
            if getattr(destination, "name", None) == str(archive):
                destination.write(b"partial")
                raise OSError("publication failed")
            return original(source, destination, *args)

        with patch.object(exporter.shutil, "copyfileobj", side_effect=fail_final_copy):
            with self.assertRaisesRegex(OSError, "publication failed"):
                exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def test_existing_outputs_are_preserved(self):
        self.output.mkdir()
        marker = self.output / "customer.txt"
        marker.write_text("keep")
        with self.assertRaisesRegex(ValueError, "already exists"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assertEqual(marker.read_text(), "keep")
        archive = self.parent / "existing.zip"
        archive.write_bytes(b"keep archive")
        with self.assertRaisesRegex(ValueError, "already exists"):
            exporter.export_product(self.root, "Amber", self.parent / "existing")
        self.assertEqual(archive.read_bytes(), b"keep archive")

    def test_invalid_lock_digest_cleans_staging(self):
        self.lock["font"]["sha256"] = "0" * 64
        self.write("dependencies.lock.json", json.dumps(self.lock))
        with self.assertRaisesRegex(ValueError, "digest does not match"):
            exporter.export_product(self.root, "Amber", self.output)
        self.assert_clean()

    def customer_materials(self):
        self.manifest(target="Amber::Amber", delivery={"demoBackends": ["Dx11"],
                      "description": {"zh": "示例产品", "en": "Example product"}},
                      shared=["shared/Geometry", "shared/Layout", "shared/UiCore", "shared/UiRuntime"])
        for module in ("Layout", "UiCore", "UiRuntime"):
            self.write(f"shared/{module}/CMakeLists.txt", "# shared\n")
        self.write("products/Amber/docs/usage.json", json.dumps({"skill": "amber-ui", "groups": [], "recipes": []}))
        self.write("products/Amber/skills/amber-ui/SKILL.md", "# Customer API skill\n")
        for name in ("Integration", "Usage", "api/index"):
            for suffix in (".md", ".en.md"):
                self.write(f"products/Amber/docs/{name}{suffix}", "# Customer usage\n")
        self.write("third_party/imgui/LICENSE.txt", "Original ImGui license\n")
        self.write("third_party/loader/LICENSE.md", "Original dependency license\n")
        self.write("products/Amber/assets/OFL.txt", "Original font license\n")
        # The tiny loader fixture stands in for the optional Vulkan loader.
        self.lock["volk"] = self.lock.pop("loader")
        self.write("dependencies.lock.json", json.dumps(self.lock))

    def test_customer_allowlist_omits_process_material_but_keeps_skill_and_implementation(self):
        self.customer_materials()
        rejected = ("docs/Development.md", "docs/notes.txt", "skills/amber-ui/references/Validation.md",
                    "skills/amber-ui/assets/PrivateNotes.cpp", "README.md")
        for path in rejected:
            self.write("products/Amber/" + path, "Internal development record\n")
        self.write("docs/Architecture.md", "Private architecture record\n")
        self.manifest(documentation=["docs/Architecture.md"])
        self.write("products/Amber/src/detail/Widget.cpp", "// required implementation\n")
        self.write("products/Amber/skills/amber-ui/assets/Frame.cpp", "// public template\n")
        exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        for path in rejected[:-1]:
            self.assertFalse((self.output / "products/Amber" / path).exists(), path)
        self.assertNotIn("Internal development record", (self.output / "products/Amber/README.md").read_text(encoding="utf-8"))
        self.assertFalse((self.output / "docs/Architecture.md").exists())
        for path in ("src/detail/Widget.cpp", "skills/amber-ui/SKILL.md", "skills/amber-ui/assets/Frame.cpp"):
            self.assertTrue((self.output / "products/Amber" / path).is_file(), path)
        self.assertEqual((self.root / "docs/Architecture.md").read_text(), "Private architecture record\n")
        metadata = json.loads((self.output / "products/Amber/product.json").read_text())
        self.assertNotIn("documentation", metadata)
        self.assertTrue((self.output / "AI-Guide.md").is_file())

    def test_customer_exports_linked_component_checklists(self):
        self.customer_materials()
        self.write("products/Amber/docs/usage.json", json.dumps({
            "skill": "amber-ui", "groups": [], "recipes": [], "componentChecks": {}}))
        self.write("products/Amber/skills/amber-ui/SKILL.md",
                   "[Checks](references/component-checklists.en.md)\n")
        for suffix in (".md", ".en.md"):
            self.write(f"products/Amber/skills/amber-ui/references/component-checklists{suffix}",
                       "# Component checks\n")
        exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        for suffix in (".md", ".en.md"):
            self.assertTrue((self.output / "products/Amber/skills/amber-ui/references" /
                             f"component-checklists{suffix}").is_file())

    def test_customer_renderer_exports_keep_compiled_program_inputs(self):
        self.customer_materials()
        self.write("integration/renderers/CMakeLists.txt", "# optional adapters\n")
        self.manifest(integrationModules=["integration/renderers"])
        required = {}
        for backend in ("Dx11", "Dx12"):
            base = f"integration/renderers/{backend}"
            required[f"{base}/shaders/generated/Shaders.h"] = "// offline program bytes\n"
            required[f"{base}/shaders/ui.vert.hlsl"] = "// original shader source\n"
            self.write(f"{base}/src/Renderer.cpp", '#include "../shaders/generated/Shaders.h"\n')
        for name, content in required.items():
            self.write(name, content)
        self.write("integration/renderers/Dx11/shaders/PrivateNotes.md", "Development notes\n")
        exporter.export_product(self.root, "Amber", self.output, customer=True)
        self.assertFalse((self.output / "integration").exists())
        for mode in ("integrations", "demos"):
            output = self.parent / mode
            archive = exporter.export_product(self.root, "Amber", output, customer=True,
                                              with_integrations=mode == "integrations",
                                              with_demos=mode == "demos")
            with zipfile.ZipFile(archive) as result:
                for name, content in required.items():
                    self.assertEqual((output / name).read_bytes(), content.encode())
                    self.assertEqual(result.read(f"{mode}/{name}"), content.encode())
            for backend in ("Dx11", "Dx12"):
                source = output / f"integration/renderers/{backend}/src/Renderer.cpp"
                self.assertIn('../shaders/generated/Shaders.h', source.read_text())
                self.assertTrue((source.parent / '../shaders/generated/Shaders.h').is_file())
            self.assertFalse((output / "integration/renderers/Dx11/shaders/PrivateNotes.md").exists())

    def test_project_license_survives_every_source_package_profile(self):
        self.customer_materials()
        expected = (self.root / "LICENSE").read_bytes()
        for customer in (False, True):
            for mode in ("ui", "integrations", "demos"):
                output = self.parent / f"license-{customer}-{mode}"
                archive = exporter.export_product(self.root, "Amber", output, customer=customer,
                                                  with_integrations=mode == "integrations",
                                                  with_demos=mode == "demos")
                with self.subTest(customer=customer, mode=mode):
                    self.assertEqual((output / "LICENSE").read_bytes(), expected)
                    record = json.loads((output / "source-manifest.json").read_text())
                    self.assertEqual(record["files"]["LICENSE"], hashlib.sha256(expected).hexdigest())
                    with zipfile.ZipFile(archive) as result:
                        self.assertEqual(result.read(f"{output.name}/LICENSE"), expected)
                    if customer:
                        delivery = json.loads((output / "delivery.json").read_text())
                        self.assertEqual(delivery["licenseStatus"], "MIT")
                        self.assertEqual(delivery["licenseFile"], "LICENSE")

    def test_missing_project_license_rejects_export_before_publication(self):
        self.customer_materials()
        (self.root / "LICENSE").unlink()
        for customer in (False, True):
            with self.subTest(customer=customer):
                with self.assertRaisesRegex(ValueError, "LICENSE"):
                    exporter.export_product(self.root, "Amber", self.output, customer=customer)
                self.assert_clean()

    def test_customer_rejects_a_usage_link_to_development_docs_before_publication(self):
        self.customer_materials()
        self.write("products/Amber/docs/Usage.md", "[Internal](../../../docs/Architecture.md)\n")
        with self.assertRaisesRegex(ValueError, "development material"):
            exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        self.assert_clean()

    def test_customer_rejects_missing_original_dependency_license(self):
        self.customer_materials()
        (self.root / "third_party/imgui/LICENSE.txt").unlink()
        with self.assertRaisesRegex(ValueError, "license is missing"):
            exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        self.assert_clean()

    def test_customer_skill_provenance_matches_delivered_metadata(self):
        self.customer_materials()
        inputs = {"products/Amber/product.json", "products/Amber/include/Widget.h"}
        digests = {name: hashlib.sha256((self.root / name).read_bytes()).hexdigest() for name in inputs}
        self.write("products/Amber/skills/amber-ui/references/source-manifest.json",
                   json.dumps({"inputs": digests}))
        exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        record = json.loads((self.output / "products/Amber/skills/amber-ui/references/source-manifest.json").read_text())
        for name, digest in record["inputs"].items():
            self.assertEqual(digest, hashlib.sha256((self.output / name).read_bytes()).hexdigest())
        self.assertNotEqual(record["inputs"]["products/Amber/product.json"], digests["products/Amber/product.json"])

    def test_customer_rejects_stale_skill_parameters(self):
        self.customer_materials()
        self.write("products/Amber/skills/amber-ui/references/source-manifest.json",
                   json.dumps({"inputs": {"products/Amber/include/Widget.h": "0" * 64}}))
        with self.assertRaisesRegex(ValueError, "differs from its reference"):
            exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        self.assert_clean()

    def test_customer_archive_has_terms_scripts_and_product_scope(self):
        self.customer_materials()
        self.write("products/Amber/AGENTS.md", "Private development instructions\n")
        self.write("products/Amber/local/customer.txt", "Private notes\n")
        archive = exporter.export_product(self.root, "Amber", self.output, with_demos=True,
                                          customer=True, maintainer="Example Maintainer")
        self.assertFalse((self.output / "products/Amber/AGENTS.md").exists())
        self.assertFalse((self.output / "products/Amber/local").exists())
        record = json.loads((self.output / "delivery.json").read_text(encoding="utf-8"))
        self.assertEqual(record["maintainer"], "Example Maintainer")
        self.assertEqual(record["demoBackends"], ["Dx11"])
        self.assertEqual(record["licenseStatus"], "MIT")
        self.assertEqual(record["licenseFile"], "LICENSE")
        self.assertNotIn("authorization", record)
        for path in ("README.md", "README.en.md", "Delivery.md", "Delivery.en.md",
                     "SOURCE-STATUS.md", "SOURCE-STATUS.en.md", "Build.cmd", "RunDemo.cmd"):
            content = (self.output / path).read_text(encoding="utf-8")
            self.assertNotRegex(content, r"@[A-Z_]+@")
            with zipfile.ZipFile(archive) as result:
                self.assertEqual(result.read("delivery/" + path), (self.output / path).read_bytes())
        terms = (self.output / "SOURCE-STATUS.en.md").read_text(encoding="utf-8")
        self.assertIn("third-party rights", terms)
        self.assertIn("not a project license", terms)
        for path in ("Build.cmd", "RunDemo.cmd"):
            raw = (self.output / path).read_bytes()
            self.assertIn(b"\r\n", raw)
            self.assertNotIn(b"\r\r\n", raw)

    def test_customer_export_uses_default_attribution(self):
        self.customer_materials()
        exporter.export_product(self.root, "Amber", self.output, customer=True)
        record = json.loads((self.output / "delivery.json").read_text(encoding="utf-8"))
        self.assertEqual(record["maintainer"], "MeldraUI maintainers")
        self.assertEqual(record["licenseStatus"], "MIT")
        self.assertNotIn("authorization", record)
        status = (self.output / "SOURCE-STATUS.en.md").read_text(encoding="utf-8")
        self.assertIn("MeldraUI maintainers", status)
        self.assertNotRegex(status, r"@[A-Z_]+@")

    def test_customer_rejects_invalid_attribution(self):
        for maintainer in ("", " ", "Maintainer\nOther"):
            with self.assertRaisesRegex(ValueError, "maintainer"):
                exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer=maintainer)
            self.assert_clean()

    def test_customer_requires_product_profile(self):
        with self.assertRaisesRegex(ValueError, "delivery.description"):
            exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        self.assert_clean()

    def test_customer_requires_usage_skill(self):
        self.customer_materials()
        (self.root / "products/Amber/skills/amber-ui/SKILL.md").unlink()
        with self.assertRaisesRegex(ValueError, "usage skill"):
            exporter.export_product(self.root, "Amber", self.output, customer=True, maintainer="Maintainer")
        self.assert_clean()


if __name__ == "__main__":
    unittest.main()
