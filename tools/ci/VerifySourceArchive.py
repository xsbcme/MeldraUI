"""Verify an exported source ZIP against its manifest and the project license."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import zipfile


def verify(archive, license_file):
    with zipfile.ZipFile(archive) as package:
        names = package.namelist()
        assert len(names) == len(set(names)), 'Duplicate ZIP entry'
        assert names and all(not n.startswith('/') and '..' not in PurePosixPath(n).parts and '\\' not in n for n in names)
        roots = {n.split('/', 1)[0] for n in names}
        assert len(roots) == 1, 'Expected one package root'
        root = roots.pop() + '/'
        manifest_name = root + 'source-manifest.json'
        manifest = json.loads(package.read(manifest_name))
        files = manifest['files']
        expected = {root + relative for relative in files}
        actual = {n for n in names if not n.endswith('/') and n != manifest_name}
        assert actual == expected, 'ZIP file set differs from the source manifest'
        for relative, digest in files.items():
            assert hashlib.sha256(package.read(root + relative)).hexdigest() == digest, relative
        assert package.read(root + 'LICENSE') == license_file.read_bytes(), 'Project license mismatch'
        print(f'{archive.name}: {len(files)} file hashes and MIT license verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--license', type=Path, required=True)
    args = parser.parse_args()
    verify(args.archive, args.license)
