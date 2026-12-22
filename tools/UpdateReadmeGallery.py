"""Generate the bilingual screenshot galleries from checked-in capture metadata."""

import argparse
from html import escape
import json
from pathlib import Path
import struct


ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'docs/assets/screenshots/gallery.json'
START = '<!-- gallery:start -->'
END = '<!-- gallery:end -->'


def load_gallery():
    gallery = json.loads(MANIFEST.read_text(encoding='utf-8'))
    seen = set()
    for item in gallery['captures']:
        name = item['file']
        if Path(name).name != name or not name.endswith('.png') or name in seen:
            raise ValueError(f'Invalid or repeated screenshot: {name}')
        seen.add(name)
        image = MANIFEST.parent / name
        data = image.read_bytes()
        if data[:8] != b'\x89PNG\r\n\x1a\n' or len(data) < 24:
            raise ValueError(f'Expected an actual PNG capture: {image}')
        width, height = struct.unpack('>II', data[16:24])
        if width < 400 or height < 250:
            raise ValueError(f'Screenshot too small for the gallery: {image}')
    if sum(bool(item.get('hero')) for item in gallery['captures']) != 1:
        raise ValueError('The gallery needs exactly one hero capture')
    return gallery


def table(items, language, prefix):
    if len(items) == 1:
        item = items[0]
        title = escape(item['title'][language])
        description = escape(item['description'][language])
        source = prefix + item['file']
        return (f'<a href="{source}"><img src="{source}" alt="{title}" width="100%"></a>\n\n'
                f'<strong>{title}</strong> · {description}')
    lines = ['<table>']
    for offset in range(0, len(items), 2):
        lines.append('  <tr>')
        for item in items[offset:offset + 2]:
            title = escape(item['title'][language])
            description = escape(item['description'][language])
            source = prefix + item['file']
            lines += ['    <td width="50%" valign="top">',
                      f'      <a href="{source}"><img src="{source}" alt="{title}" width="100%"></a>',
                      f'      <br><strong>{title}</strong><br><sub>{description}</sub>',
                      '    </td>']
        # Keep an odd final capture at the same readable column width.
        if len(items[offset:offset + 2]) == 1:
            lines.append('    <td width="50%"></td>')
        lines.append('  </tr>')
    return '\n'.join(lines + ['</table>'])


def readme_gallery(gallery, language):
    english = language == 'en'
    suffix = '.en.md' if english else '.md'
    hero = next(item for item in gallery['captures'] if item.get('hero'))
    prefix = 'docs/assets/screenshots/'
    title = 'See it running' if english else '运行预览'
    note = ('Actual Windows x64 / DX11 / Release captures. Click an image for full size. '
            'Screenshots show the bundled demos, not visual parity across backends.' if english else
            '以下均为 Windows x64 / DX11 / Release 的真实运行截图，点击可查看原图。'
            '截图展示演示程序，不代表四后端已完成逐像素一致性验收。')
    hero_title = escape(hero['title'][language])
    lines = [START, '<a name="preview"></a>', '', f'## {title}', '', note, '',
             f'<a href="{prefix}{hero["file"]}"><img src="{prefix}{hero["file"]}" alt="{hero_title}" width="100%"></a>',
             '', table([item for item in gallery['captures'] if item.get('featured')], language, prefix), '',
             (f'[View all 15 VioletUI pages, the SlateUI sample and the Win32 overlay demos →](docs/Screenshots{suffix})' if english else
              f'[浏览 VioletUI 全部 15 页、SlateUI 样例与 Win32 叠加层演示 →](docs/Screenshots{suffix})'), '', END]
    return '\n'.join(lines)


def gallery_document(gallery, language):
    english = language == 'en'
    lines = ['# Runtime gallery' if english else '# 运行截图集', '',
             '[中文](Screenshots.md) | **English**' if english else '**中文** | [English](Screenshots.en.md)', '',
             '[← MeldraUI](../README.en.md)' if english else '[← MeldraUI 首页](../README.md)', '',
             ('Real captures from the bundled demos. Images link to their original PNG files.' if english else
              '来自仓库演示程序的真实截图；点击图片可打开原始 PNG。'), '',
             f'Windows x64 · DX11 · Release · {gallery["capturedOn"]}', '',
             ('The component demos currently use Chinese labels; SlateUI and overlay captures use English. SlateUI is a small, independent architecture sample.'
              if english else '组件演示目前使用中文文案；SlateUI 与叠加层捕获使用英文。SlateUI 是少量独立组件的架构验证。'), '']
    for group in gallery['groups']:
        items = [item for item in gallery['captures'] if item['group'] == group['id']]
        lines += [f'## {group["title"][language]}', '', table(items, language, 'assets/screenshots/'), '']
    lines += ['## Updating captures' if english else '更新截图', '',
              ('Launch the current Release demo, select the matching page, and capture the actual window. '
               'Keep the image names in `docs/assets/screenshots/gallery.json`. Update its date and metadata, then run:'
               if english else '运行当前 Release 演示，切到对应页面后截取实际窗口。'
               '图片文件名与 `docs/assets/screenshots/gallery.json` 保持一致，更新日期和说明，再运行：'), '',
              '```powershell', 'python -B tools/UpdateReadmeGallery.py',
              'python -B tools/UpdateReadmeGallery.py --check', '```', '',
              ('The generator places the hero, featured grid and complete gallery in both languages. '
               'It validates local PNGs; it does not fabricate screenshots or launch a capture service.' if english else
               '生成器自动排列中英文首页的主图、精选网格及完整图库，并校验本地 PNG。'
               '它不生成模拟界面，也不自动启动截图服务。'), '',
              ('Page indices and launch commands: [demo catalog](Component-Demos.en.md). '
               'Capture scope is distinct from [verification](Validation.en.md).' if english else
               '页面编号和启动方式见[演示目录](Component-Demos.md)；截图范围与[验证范围](Validation.md)分别记录。'), '']
    return '\n'.join(lines)


def update(check):
    gallery = load_gallery()
    outputs = {}
    for language in ('zh', 'en'):
        suffix = '.en.md' if language == 'en' else '.md'
        path = ROOT / f'README{suffix}'
        source = path.read_text(encoding='utf-8')
        if source.count(START) != 1 or source.count(END) != 1:
            raise ValueError(f'Expected exactly one gallery region in {path.name}')
        start, end = source.index(START), source.index(END) + len(END)
        outputs[path] = source[:start] + readme_gallery(gallery, language) + source[end:]
        outputs[ROOT / f'docs/Screenshots{suffix}'] = gallery_document(gallery, language)
    stale = []
    for path, content in outputs.items():
        if not path.exists() or path.read_text(encoding='utf-8') != content:
            stale.append(path.relative_to(ROOT).as_posix())
            if not check:
                path.write_text(content, encoding='utf-8', newline='\n')
    if check and stale:
        raise SystemExit('Gallery is stale: ' + ', '.join(stale))
    print(f'{len(gallery["captures"])} PNG captures verified; '
          f'{"all 4 gallery documents current" if check else str(len(stale)) + " documents updated"}.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Verify without writing files')
    update(parser.parse_args().check)
