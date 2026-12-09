"""Exercise build identity updates without a compiler or a writable source checkout."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[2] / "cmake/UpdateBuildVersion.cmake"


class BuildVersionTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="version test ")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "菜单.cpp"
        self.source.write_text("// initial\n", encoding="utf-8")
        self.inputs = self.root / "inputs.txt"
        self.inputs.write_text(str(self.source) + "\n", encoding="utf-8")
        self.state = self.root / "build/state.txt"
        self.header = self.root / "build/Version.generated.h"

    def update(self, version="1.2.3", header=None, check=True):
        return subprocess.run(
            [shutil.which("cmake"), f"-DINPUTS={self.inputs}", f"-DSTATE={self.state}",
             f"-DOUTPUT={header or self.header}", f"-DVERSION={version}", "-P", str(SCRIPT)],
            capture_output=True, text=True, encoding="utf-8", check=check)

    def revision(self):
        return int(self.state.read_text().splitlines()[0])

    def test_content_changes_and_noop(self):
        self.update()
        self.assertEqual(self.revision(), 1)
        initial = self.header.stat().st_mtime_ns
        self.source.touch()
        self.update()
        self.assertEqual(self.revision(), 1)
        self.assertEqual(self.header.stat().st_mtime_ns, initial)
        self.source.write_text("// changed\n", encoding="utf-8")
        self.update()
        self.assertEqual(self.revision(), 2)
        self.assertIn('"v1.2.3+2"', self.header.read_text())
        self.header.unlink()
        self.update()
        self.assertEqual(self.revision(), 2)
        self.assertIn('"v1.2.3+2"', self.header.read_text())
        self.update(version="1.2.4")
        self.assertEqual(self.revision(), 3)

    def test_parallel_targets_share_one_revision(self):
        headers = [self.root / f"backend-{index}/Version.generated.h" for index in range(4)]
        with ThreadPoolExecutor(max_workers=4) as pool:
            list(pool.map(lambda header: self.update(header=header), headers))
        self.assertEqual(self.revision(), 1)
        self.assertEqual(len({header.read_bytes() for header in headers}), 1)

    def test_failure_preserves_existing_identity(self):
        self.update()
        original = self.header.read_bytes()
        self.assertNotEqual(self.update(version='bad"version', check=False).returncode, 0)
        self.assertEqual(self.revision(), 1)
        self.assertEqual(self.header.read_bytes(), original)
        self.source.unlink()
        self.assertNotEqual(self.update(check=False).returncode, 0)
        self.assertEqual(self.revision(), 1)
        self.assertEqual(self.header.read_bytes(), original)

    def test_malformed_counter_is_not_reset_silently(self):
        self.update()
        self.state.write_text("broken\n", encoding="utf-8")
        result = self.update(check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Malformed build version state", result.stderr)


if __name__ == "__main__":
    unittest.main()
