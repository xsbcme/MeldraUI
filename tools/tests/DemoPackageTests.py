"""Check runnable-package closure, PE imports, integrity and failure atomicity."""

import importlib.util
import io
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile


ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("demo_packager", ROOT / "tools/ci/PackageDemos.py")
packager = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = packager
spec.loader.exec_module(packager)


def executable(imports=("KERNEL32.dll", "USER32.dll"), delayed=None):
    """Tiny PE fixture: exercise the real import reader, not a mocked dependency list."""
    data = bytearray(4096)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HH", data, 0x84, 0x8664, 1)
    struct.pack_into("<H", data, 0x94, 240)
    optional = 0x98
    struct.pack_into("<H", data, optional, 0x20B)
    struct.pack_into("<I", data, optional + 108, 16)
    struct.pack_into("<IIII", data, optional + 240 + 8, 0xE00, 0x1000, 0xE00, 0x200)
    struct.pack_into("<II", data, optional + 112 + 8, 0x1000, (len(imports) + 1) * 20)
    for i, name in enumerate(imports):
        struct.pack_into("<I", data, 0x200 + i * 20 + 12, 0x1100 + i * 64)
        encoded = name.encode("ascii") + b"\0"
        data[0x300 + i * 64:0x300 + i * 64 + len(encoded)] = encoded
    if delayed:
        struct.pack_into("<II", data, optional + 112 + 13 * 8, 0x1400, 64)
        struct.pack_into("<II", data, 0x600, 1, 0x1500)
        encoded = delayed.encode("ascii") + b"\0"
        data[0x700:0x700 + len(encoded)] = encoded
    return bytes(data)


class DemoPackageTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="demo package 测试 ")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name).resolve()
        self.source = self.root / "source"
        self.binaries = self.root / "binaries"
        self.output = self.root / "output/demo.zip"
        self.metadata = self.root / "release-info.json"
        self.metadata.write_text(json.dumps({"product": "MeldraUI", "version": "0.4.1",
            "commit": "a" * 40, "tag": "v0.4.1", "source_dirty": False}), encoding="utf-8")
        for name in packager.BINARIES:
            self.write(self.binaries / name, executable())
        self.write(self.binaries / "assets/NotoSansSC-Regular.otf", b"pinned font")
        self.write(self.binaries / "unrelated-tests.exe", b"must not ship")
        self.write(self.binaries / "developer.pdb", b"must not ship")
        self.write(self.source / "dependencies.lock.json", json.dumps({"font": {
            "sha256": packager.digest(b"pinned font")}}).encode())
        for name in ("LICENSE", "products/VioletUI/assets/OFL.txt", "third_party/imgui/LICENSE.txt",
                     "third_party/volk/LICENSE.md", "third_party/vulkan-headers/LICENSE.md",
                     "third_party/vulkan-headers/LICENSES/Apache-2.0.txt",
                     "third_party/vulkan-headers/LICENSES/MIT.txt"):
            self.write(self.source / name, (ROOT / name).read_bytes())
        for original in (ROOT / "tools/demo-package").glob("*.md"):
            self.write(self.source / "tools/demo-package" / original.name, original.read_bytes())

    def write(self, path, data):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def package(self):
        packager.package(self.binaries, self.output, self.metadata, self.source)

    def assert_no_output(self):
        self.assertFalse(self.output.exists())
        self.assertEqual(list(self.output.parent.glob("meldraui-demo-*")), [])

    def test_complete_package_and_portable_document_links(self):
        self.package()
        packager.verify_archive(self.output)
        with zipfile.ZipFile(self.output) as bundle:
            files = {name.split("/", 1)[1]: bundle.read(name) for name in bundle.namelist()}
        self.assertEqual(sorted(name for name in files if name.endswith(".exe")), sorted(packager.EXECUTABLES))
        self.assertTrue(all(name in files for name in packager.LIBRARIES))
        self.assertNotIn("developer.pdb", files)
        self.assertEqual(files["LICENSE"], (ROOT / "LICENSE").read_bytes())
        self.assertEqual(files["assets/NotoSansSC-Regular.otf"], b"pinned font")
        metadata = json.loads(files["release-info.json"])
        self.assertEqual(metadata["commit"], "a" * 40)
        self.assertEqual(metadata["demo_bundle"]["runtime"], "/MT")
        self.assertIn(b"--warp", files["Start-WARP.cmd"])
        self.assertIn(b'pushd "%~dp0"', files["Start.cmd"])
        self.assertIn(b"VioletUI.Overlay.DirectDemo.exe", files["Start-Overlay-Direct.cmd"])
        self.assertIn(b"VioletUI.Overlay.Injector.exe", files["Start-Overlay-Injected.ps1"])
        for name in ("README.md", "README.en.md", "THIRD_PARTY_NOTICES.md", "THIRD_PARTY_NOTICES.en.md"):
            for target in re.findall(r"\]\(([^)]+)\)", files[name].decode("utf-8")):
                self.assertIn(target, files, (name, target))

    def test_missing_executable_fails_without_publishing(self):
        (self.binaries / packager.EXECUTABLES[-1]).unlink()
        with self.assertRaises(FileNotFoundError):
            self.package()
        self.assert_no_output()

    def test_non_ascii_paths_work_with_legacy_windows_stdout(self):
        with io.TextIOWrapper(io.BytesIO(), encoding="cp1252") as output:
            with patch("sys.stdout", output):
                self.package()
            output.flush()
            log = output.buffer.getvalue().decode("ascii")
            self.assertIn("Validated standalone demo archive:", log)
        packager.verify_archive(self.output)

    def test_missing_font_or_notice_fails_without_publishing(self):
        for path in (self.binaries / "assets/NotoSansSC-Regular.otf", self.source / "third_party/volk/LICENSE.md"):
            with self.subTest(path=path):
                content = path.read_bytes()
                path.unlink()
                with self.assertRaises(FileNotFoundError):
                    self.package()
                self.assert_no_output()
                path.write_bytes(content)

    def test_changed_font_is_rejected(self):
        self.write(self.binaries / "assets/NotoSansSC-Regular.otf", b"wrong font")
        with self.assertRaisesRegex(ValueError, "font does not match"):
            self.package()
        self.assert_no_output()

    def test_dynamic_runtime_shader_compiler_and_unknown_dll_are_rejected(self):
        for dll in ("MSVCP140.dll", "VCRUNTIME140.dll", "ucrtbase.dll", "D3DCOMPILER_47.dll", "vendor.dll"):
            with self.subTest(dll=dll):
                self.write(self.binaries / packager.EXECUTABLES[0], executable(("KERNEL32.dll", dll)))
                with self.assertRaisesRegex(ValueError, "Unexpected DLL imports"):
                    self.package()
                self.assert_no_output()

    def test_delay_imports_are_checked_too(self):
        path = self.binaries / packager.EXECUTABLES[0]
        self.write(path, executable(delayed="D3DCOMPILER_47.dll"))
        self.assertIn("d3dcompiler_47.dll", packager.pe_imports(path))
        with self.assertRaisesRegex(ValueError, "Unexpected DLL imports"):
            self.package()
        self.assert_no_output()

    def test_invalid_executable_is_rejected(self):
        for data in (b"not a program", b"MZ", executable().replace(b"PE\0\0", b"BAD!", 1)):
            self.write(self.binaries / packager.EXECUTABLES[0], data)
            with self.assertRaises(ValueError):
                self.package()
            self.assert_no_output()

    def test_existing_archive_is_preserved(self):
        self.write(self.output, b"previous release")
        with self.assertRaisesRegex(ValueError, "already exists"):
            self.package()
        self.assertEqual(self.output.read_bytes(), b"previous release")

    def test_staged_verification_failure_leaves_no_archive(self):
        with patch.object(packager, "verify_archive", side_effect=ValueError("injected corruption")):
            with self.assertRaisesRegex(ValueError, "injected corruption"):
                self.package()
        self.assert_no_output()

    def test_corrupted_payload_and_extra_file_fail_integrity_check(self):
        self.package()
        with zipfile.ZipFile(self.output) as original:
            contents = {name: original.read(name) for name in original.namelist()}
        for mutation in ("tamper", "extra"):
            changed = dict(contents)
            prefix = next(iter(contents)).split("/", 1)[0]
            changed[prefix + ("/LICENSE" if mutation == "tamper" else "/extra.txt")] = b"changed"
            archive = self.root / f"{mutation}.zip"
            with zipfile.ZipFile(archive, "w") as bundle:
                for name, content in changed.items():
                    bundle.writestr(name, content)
            with self.assertRaises(ValueError):
                packager.verify_archive(archive)


if __name__ == "__main__":
    unittest.main()
