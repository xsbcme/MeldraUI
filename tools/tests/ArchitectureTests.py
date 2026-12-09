"""Keep native UI dependencies inside engines and private renderer adapters."""

from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
NATIVE = re.compile(
    r'#\s*include\s*[<"](?:imgui(?:_internal)?\.h|imgui_impl_|native/)'
    r'|\b(?:ImGui::|ImVec[24]|ImDrawList|ImFont|ImTextureRef|ImGuiID|ImU32|IM_COL32)\b'
)
COMMENTS = re.compile(r'/\*[\s\S]*?\*/|//[^\n]*')


def source_files(root):
    return (path for path in root.rglob('*') if path.suffix in ('.h', '.cpp'))


class ArchitectureTests(unittest.TestCase):
    def test_public_surface_and_product_implementation(self):
        roots = [ROOT / 'shared/UiCore/include', ROOT / 'shared/UiRuntime/include']
        roots += [
            product / name
            for product in (ROOT / 'products').iterdir() if product.is_dir()
            for name in ('include', 'src')
        ]
        roots += list((ROOT / 'integration').glob('**/include'))
        for root in roots:
            for path in source_files(root):
                with self.subTest(path=path.relative_to(ROOT)):
                    source = COMMENTS.sub('', path.read_text(encoding='utf-8'))
                    self.assertIsNone(NATIVE.search(source))

    def test_private_protocol_is_native_free(self):
        for path in (ROOT / 'shared/UiRuntime/internal').rglob('*.h'):
            with self.subTest(path=path.relative_to(ROOT)):
                self.assertIsNone(NATIVE.search(path.read_text(encoding='utf-8')))

    def test_products_do_not_use_each_other_or_demo(self):
        products = [path for path in (ROOT / 'products').iterdir() if path.is_dir()]
        for product in products:
            foreign_prefixes = [
                prefix.name
                for other in products if other != product
                for prefix in (other / 'include').iterdir() if prefix.is_dir()
            ]
            for path in source_files(product / 'src'):
                with self.subTest(path=path.relative_to(ROOT)):
                    source = path.read_text(encoding='utf-8')
                    for prefix in foreign_prefixes:
                        self.assertNotIn(f'<{prefix}/', source)
                    self.assertNotIn('meldra/demo/', source)


if __name__ == '__main__':
    unittest.main()
