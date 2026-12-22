"""Package the standalone Release demos and overlay tools, without an SDK or development files."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[2]
EXECUTABLES = (
    "VioletUI.Demo.Dx9.exe", "VioletUI.Demo.Dx11.exe", "VioletUI.Demo.Dx12.exe",
    "VioletUI.Demo.Vulkan.exe", "VioletUI.Canvas.Dx11.exe", "SlateUI.Demo.Dx11.exe",
    "VioletUI.Overlay.DirectDemo.exe", "VioletUI.Overlay.DirectDemo.D3D12.exe",
    "VioletUI.Overlay.Injector.exe", "VioletUI.Overlay.Target.exe",
)
LIBRARIES = ("VioletUI.Overlay.Injected.dll",)
BINARIES = EXECUTABLES + LIBRARIES
# An explicit dependency boundary: /MT demos must not require an installed VC runtime,
# a shader compiler DLL, or third-party DLLs copied from the developer's computer.
SYSTEM_IMPORTS = {
    "kernel32.dll", "user32.dll", "gdi32.dll", "imm32.dll", "shell32.dll",
    "advapi32.dll", "ole32.dll", "oleaut32.dll", "comdlg32.dll", "comctl32.dll",
    "version.dll", "winmm.dll", "bcrypt.dll", "ntdll.dll", "ws2_32.dll",
    "d3d9.dll", "d3d11.dll", "d3d12.dll", "dxgi.dll", "dwmapi.dll",
    "dcomp.dll",
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def pe_imports(path):
    """Read normal and delay-load DLL imports from an AMD64 PE32+ executable."""
    data = path.read_bytes()
    try:
        if data[:2] != b"MZ":
            raise ValueError("Missing DOS header")
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        machine, count = struct.unpack_from("<HH", data, pe + 4)
        optional_size = struct.unpack_from("<H", data, pe + 20)[0]
        optional = pe + 24
        if (data[pe:pe + 4] != b"PE\0\0" or machine != 0x8664
                or optional_size < 240 or struct.unpack_from("<H", data, optional)[0] != 0x20B):
            raise ValueError("Expected an x64 PE32+ image")
        sections = [struct.unpack_from("<IIII", data, optional + optional_size + i * 40 + 8)
                    for i in range(count)]

        def offset(rva):
            for virtual_size, virtual_address, raw_size, raw_offset in sections:
                if virtual_address <= rva < virtual_address + max(virtual_size, raw_size):
                    relative = rva - virtual_address
                    if relative < raw_size and raw_offset + relative < len(data):
                        return raw_offset + relative
            raise ValueError("PE RVA outside file-backed sections")

        def dll_name(rva):
            start = offset(rva)
            end = data.index(b"\0", start, min(start + 260, len(data)))
            return data[start:end].decode("ascii").lower()

        imports = set()
        directory_count = struct.unpack_from("<I", data, optional + 108)[0]
        for index, stride, name_offset in ((1, 20, 12), (13, 32, 4)):
            if index >= directory_count:
                continue
            rva, size = struct.unpack_from("<II", data, optional + 112 + index * 8)
            if not rva and not size:
                continue
            base = offset(rva)
            terminated = False
            for relative in range(0, size - stride + 1, stride):
                descriptor = data[base + relative:base + relative + stride]
                if len(descriptor) != stride:
                    raise ValueError("Truncated PE import descriptor")
                if not any(descriptor):
                    terminated = True
                    break
                if index == 13 and struct.unpack_from("<I", descriptor)[0] != 1:
                    raise ValueError("Unsupported delay import addressing")
                imports.add(dll_name(struct.unpack_from("<I", descriptor, name_offset)[0]))
            if not terminated:
                raise ValueError("Unterminated PE import directory")
        if not imports:
            raise ValueError("PE image has no DLL imports")
        return sorted(imports)
    except (struct.error, UnicodeError, IndexError) as error:
        raise ValueError(f"Malformed PE image: {path.name}") from error


def verify_archive(archive):
    """Verify the ZIP's complete file inventory and every byte before publication."""
    with zipfile.ZipFile(archive) as bundle:
        names = bundle.namelist()
        if not names or len(set(names)) != len(names):
            raise ValueError("Empty archive or duplicate entries")
        root = names[0].split("/", 1)[0]
        if any(not name.startswith(root + "/") or ".." in name.split("/")
               or "\\" in name for name in names):
            raise ValueError("Invalid archive path")
        sums = bundle.read(root + "/SHA256SUMS.txt").decode("utf-8").splitlines()
        expected = {}
        for line in sums:
            match = re.fullmatch(r"([a-f0-9]{64})  (.+)", line)
            if not match or match[2] in expected or match[2] == "SHA256SUMS.txt":
                raise ValueError("Invalid checksum inventory")
            expected[match[2]] = match[1]
        if set(names) != {root + "/" + name for name in (*expected, "SHA256SUMS.txt")}:
            raise ValueError("Incomplete checksum inventory")
        for name, checksum in expected.items():
            if digest(bundle.read(root + "/" + name)) != checksum:
                raise ValueError(f"Checksum mismatch: {name}")


def package(binary_directory, output, metadata, source=ROOT):
    if output.exists():
        raise ValueError("Demo archive already exists; existing packages are never overwritten")
    identity = json.loads(metadata.read_text(encoding="utf-8-sig"))
    version = identity["version"]
    if (not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version)
            or not re.fullmatch(r"[a-f0-9]{40}", identity["commit"])
            or identity.get("product") != "MeldraUI"):
        raise ValueError("Invalid release identity")
    imports = {}
    for name in BINARIES:
        imports[name] = pe_imports(binary_directory / name)
        unsupported = set(imports[name]) - SYSTEM_IMPORTS
        if unsupported:
            raise ValueError(f"Unexpected DLL imports in {name}: {sorted(unsupported)}")
    lock = json.loads((source / "dependencies.lock.json").read_text(encoding="utf-8"))
    font = binary_directory / "assets/NotoSansSC-Regular.otf"
    if digest(font.read_bytes()) != lock["font"]["sha256"]:
        raise ValueError("Bundled font does not match dependencies.lock.json")
    resources = {
        "assets/NotoSansSC-Regular.otf": font,
        "assets/OFL.txt": source / "products/VioletUI/assets/OFL.txt",
        "LICENSE": source / "LICENSE",
        "licenses/imgui/LICENSE.txt": source / "third_party/imgui/LICENSE.txt",
        "licenses/volk/LICENSE.md": source / "third_party/volk/LICENSE.md",
        "licenses/vulkan-headers/LICENSE.md": source / "third_party/vulkan-headers/LICENSE.md",
        "licenses/vulkan-headers/LICENSES/Apache-2.0.txt":
            source / "third_party/vulkan-headers/LICENSES/Apache-2.0.txt",
        "licenses/vulkan-headers/LICENSES/MIT.txt":
            source / "third_party/vulkan-headers/LICENSES/MIT.txt",
        "dependencies.lock.json": source / "dependencies.lock.json",
    }
    for name in ("README.md", "README.en.md", "THIRD_PARTY_NOTICES.md", "THIRD_PARTY_NOTICES.en.md"):
        resources[name] = source / "tools/demo-package" / name
    output.parent.mkdir(parents=True, exist_ok=True)
    # The final file is opened exclusively only after the staged ZIP verifies.
    with tempfile.TemporaryDirectory(prefix="meldraui-demo-", dir=output.parent) as temporary:
        staging = Path(temporary)
        root = staging / f"MeldraUI-{version}-demos-windows-x64"
        root.mkdir()
        for name, original in {**{name: binary_directory / name for name in BINARIES}, **resources}.items():
            target = root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(original, target)
        # Templates link to real repository files; rewrite only those links for the bundle.
        for name in ("README.md", "README.en.md", "THIRD_PARTY_NOTICES.md", "THIRD_PARTY_NOTICES.en.md"):
            path = root / name
            text = path.read_text(encoding="utf-8")
            for before, after in (("../../LICENSE", "LICENSE"),
                                  ("../../third_party/", "licenses/"),
                                  ("../../products/VioletUI/assets/", "assets/")):
                text = text.replace("](" + before, "](" + after)
            path.write_text(text, encoding="utf-8", newline="\n")
        for name, arguments in (("Start.cmd", ""), ("Start-WARP.cmd", "--warp ")):
            launcher = ("@echo off\r\nsetlocal\r\npushd \"%~dp0\" || exit /b 1\r\n"
                        f'"%~dp0VioletUI.Demo.Dx11.exe" {arguments}%*\r\n'
                        'set "demo_exit=%errorlevel%"\r\npopd\r\n'
                        'if not "%demo_exit%"=="0" (\r\n'
                        '    echo Demo failed. See README.en.md for renderer requirements.\r\n'
                        '    pause\r\n)\r\nexit /b %demo_exit%\r\n')
            (root / name).write_bytes(launcher.encode("ascii"))
        overlay_direct = ("@echo off\r\nsetlocal\r\npushd \"%~dp0\" || exit /b 1\r\n"
                          'start "" "%~dp0VioletUI.Overlay.Target.exe"\r\n'
                          'ping -n 2 127.0.0.1 >nul\r\n'
                          '"%~dp0VioletUI.Overlay.DirectDemo.exe" %*\r\n'
                          'set "demo_exit=%errorlevel%"\r\npopd\r\nexit /b %demo_exit%\r\n')
        (root / "Start-Overlay-Direct.cmd").write_bytes(overlay_direct.encode("ascii"))
        overlay_d3d12 = (overlay_direct.replace("VioletUI.Overlay.DirectDemo.exe", "VioletUI.Overlay.DirectDemo.D3D12.exe"))
        (root / "Start-Overlay-D3D12.cmd").write_bytes(overlay_d3d12.encode("ascii"))
        overlay_injected = ("@echo off\r\nsetlocal\r\npushd \"%~dp0\" || exit /b 1\r\n"
                            'powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Start-Overlay-Injected.ps1" %*\r\n'
                            'set "demo_exit=%errorlevel%"\r\npopd\r\n'
                            'if not "%demo_exit%"=="0" (\r\n'
                            '    echo Overlay injection failed.\r\n    pause\r\n)\r\nexit /b %demo_exit%\r\n')
        (root / "Start-Overlay-Injected.cmd").write_bytes(overlay_injected.encode("ascii"))
        overlay_script = ("$ErrorActionPreference = 'Stop'\r\n"
                          "$root = Split-Path -Parent $MyInvocation.MyCommand.Path\r\n"
                          "$target = Start-Process -FilePath (Join-Path $root 'VioletUI.Overlay.Target.exe') -PassThru\r\n"
                          "Start-Sleep -Milliseconds 1000\r\n"
                          "& (Join-Path $root 'VioletUI.Overlay.Injector.exe') $target.Id\r\n"
                          "if ($LASTEXITCODE -ne 0) { try { $target.CloseMainWindow() | Out-Null } catch {}; exit $LASTEXITCODE }\r\n"
                          "Write-Output \"Injected overlay is running in target pid $($target.Id). Click 'Close overlay' to exit.\"\r\n")
        (root / "Start-Overlay-Injected.ps1").write_bytes(overlay_script.encode("ascii"))
        identity["demo_bundle"] = {
            "configuration": "Release", "runtime": "/MT", "executables": list(EXECUTABLES),
            "libraries": list(LIBRARIES),
            "overlay_launchers": ["Start-Overlay-Direct.cmd", "Start-Overlay-D3D12.cmd", "Start-Overlay-Injected.cmd"],
            "dll_imports": imports, "default": "Start.cmd", "software_rendering": "Start-WARP.cmd",
            "vulkan_requires_system_driver": True,
        }
        (root / "release-info.json").write_text(json.dumps(identity, ensure_ascii=False, indent=2) + "\n",
                                                 encoding="utf-8", newline="\n")
        files = sorted(path for path in root.rglob("*") if path.is_file())
        (root / "SHA256SUMS.txt").write_text(
            "".join(f"{digest(path.read_bytes())}  {path.relative_to(root).as_posix()}\n" for path in files),
            encoding="utf-8", newline="\n")
        staged_zip = staging / "bundle.zip"
        with zipfile.ZipFile(staged_zip, "w", zipfile.ZIP_DEFLATED) as bundle:
            for path in sorted(root.rglob("*")):
                if path.is_file():
                    bundle.write(path, path.relative_to(staging).as_posix())
        verify_archive(staged_zip)
        created = False
        try:
            with output.open("xb") as target, staged_zip.open("rb") as original:
                created = True
                shutil.copyfileobj(original, target)
        except BaseException:
            if created:
                output.unlink(missing_ok=True)
            raise
    # Captured Windows stdout can use an ANSI code page even for Unicode paths.
    print(f"Validated standalone demo archive: {str(output)!a}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary-directory", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--metadata", type=Path, required=True)
    args = parser.parse_args()
    package(args.binary_directory, args.output, args.metadata)
