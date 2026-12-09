"""Check local links in first-party Markdown without scanning builds or vendored docs."""
import os
from pathlib import Path
import re
from urllib.parse import unquote

root = Path(__file__).resolve().parents[2]
count = links = 0
# These are publication mistakes, not API terms such as private implementation.
internal_prose = re.compile(
    r'本轮|本次文档提交|维护者已.{0,30}授权|项目自身许可证待确定|'
    r'私有开发仓库|本地后续源码|未随本次|'
    r'private development repository|documentation publication commit|'
    r'license remains undecided|later local sources|'
    r'[A-Za-z]:[/\\](?:Users|Projects)[/\\]|'
    r'MonoBridge|D7Lab|network-auth', re.I)
for directory, subdirs, names in os.walk(root):
    subdirs[:] = [name for name in subdirs if name not in {
        '.git', 'third_party', 'build', 'out', 'dist', 'local', 'local-artifacts', '__pycache__', '.vs'
    }]
    for name in names:
        if not name.endswith(('.md', '.md.in')) or name == 'AGENTS.md':
            continue
        path = Path(directory) / name
        text = path.read_text(encoding='utf-8')
        if any(ord(char) < 32 and char not in '\t\r\n' for char in text):
            raise ValueError(f'{path.relative_to(root)}: unexpected control character')
        if internal_prose.search(text):
            raise ValueError(f'{path.relative_to(root)}: internal process or unrelated project content')
        if name.endswith('.md.in'):
            continue
        if name != 'SKILL.md':
            counterpart = path.with_name(name.replace('.en.md', '.md') if name.endswith('.en.md')
                                         else path.stem + '.en.md')
            if not counterpart.is_file() or not (f']({counterpart.name})' in text
                                                 or f'href="{counterpart.name}"' in text):
                raise ValueError(f'{path.relative_to(root)}: missing bilingual counterpart/navigation')
        prose = re.sub(r'```.*?```', '', text, flags=re.S)
        targets = re.findall(r'\]\(([^)]+)\)', prose) + re.findall(r'(?:href|src)="([^"]+)"', prose)
        for target in targets:
            target = unquote(target.split('#', 1)[0].strip('<>'))
            if not target or re.match(r'[A-Za-z][A-Za-z0-9+.-]*:', target):
                continue
            resolved = (path.parent / target).resolve()
            if not resolved.is_relative_to(root) or not resolved.is_file():
                raise ValueError(f'{path.relative_to(root)}: invalid local link {target}')
            links += 1
        count += 1
print(f'first_party_markdown={count} local_links={links} failures=0')
