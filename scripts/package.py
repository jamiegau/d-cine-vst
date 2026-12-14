# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Build versioned archives, embedding an exact inventory in each installer."""
from windows_msi import make_msi
from mac_installer import make_app
import hashlib
import re
import subprocess
import sys
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
dest = root / "dist"
dest.mkdir(exist_ok=True)
version = re.search(r"project\(DCine VERSION ([\d.]+)", (root / "CMakeLists.txt").read_text())[1]
targets = {"mac": "macOS-arm64", "Windows": "Windows-x64", "Linux": "Linux-x64"}
lut = "lut/DCine-PQ-SDR-100-to-Cinema-48.cube"
installers = root / "scripts/install"


def package(platform):
    source = root / "build" / platform / "plugins"
    win = platform == "Windows"
    suffix = {"Windows": "cmd", "Linux": "sh", "mac": "command"}[platform]
    output = dest / f"D-Cine-{version}-{targets[platform]}.zip"
    prefix = output.stem + "/"
    files = []
    windows = []
    with ZipFile(output, "w") as archive:
        def write(name, data, executable=False):
            if win and (name in ("README.txt", "LICENSE", "THIRD_PARTY_NOTICES.txt") or
                        name.startswith("docs/") and not name.endswith(".md")):
                windows.append(("ProgramFiles64Folder", "D-Cine/Post Production Tools/" + name,
                                data.encode("utf-8") if isinstance(data, str) else data))
            item = ZipInfo(prefix + name, (2026, 1, 1, 0, 0, 0))
            item.create_system = 3
            item.external_attr = (0o100755 if executable else 0o100644) << 16
            archive.writestr(item, data, compress_type=ZIP_DEFLATED, compresslevel=9)

        def payload(src, name, folder, relative, executable=False):
            data = src.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            write(name, data, executable)
            if win:
                base, directory = {
                    "vst": ("CommonFiles64Folder", "VST3"),
                    "ofx": ("CommonFiles64Folder", "OFX/Plugins"),
                    "lut": ("CommonAppDataFolder", "Blackmagic Design/DaVinci Resolve/Support/LUT/D-Cine"),
                }[folder]
                windows.append((base, directory + "/" + relative, data))
            else:
                perm = "755" if executable else "644"
                files.append(f"""    process "${folder}" '{relative}' '{name}' '{digest}' {perm}""")

        for name in ("DCineLeqM.vst3", "DCineUpmix.vst3", "DCineLightBudget.ofx.bundle"):
            folder = "ofx" if name.endswith("bundle") else "vst"
            binaries = 0
            for item in sorted((source / name).rglob("*")):
                if not item.is_file() or item.suffix in {".lib", ".pdb", ".exp"} or item.name == ".DS_Store":
                    continue
                relative = item.relative_to(source).as_posix()
                assert re.fullmatch(r"[\w./-]+", relative)
                binary = item.parent.parent.name == "Contents" and item.name.startswith("DCine")
                binaries += binary
                payload(item, "plugins/" + relative, folder, relative, binary)
            if binaries != 1:
                raise SystemExit(f"Expected one binary in {source / name}")
        payload(root / lut, lut, "lut", Path(lut).name)
        for doc in ("LICENSE", "THIRD_PARTY_NOTICES.txt"):
            write(doc, (root / doc).read_bytes())
        for item in sorted((root / "docs").rglob("*")):
            if item.suffix in {".md", ".webp"}:
                write(item.relative_to(root).as_posix(), item.read_bytes())
        for item in sorted((root / "build/manual").glob("*.html")):
            write("docs/" + item.name, item.read_bytes())
        readme = (installers / "README.txt").read_text()
        write("README.txt", readme.replace("@NAME@", output.stem).replace("@EXT@", suffix))
        if win:
            msi = output.with_suffix(".msi")
            product = make_msi(msi, version, windows)
            write(msi.name, msi.read_bytes())
            for job, args in (("Install", f'/i "%~dp0{msi.name}"'), ("Uninstall", f"/x {product}")):
                write(job + ".cmd", '@echo off\r\n"%SystemRoot%\\System32\\msiexec.exe" ' +
                      args + '\r\nexit /b %errorlevel%\r\n', True)
        else:
            code = (installers / "deploy.sh").read_text().replace("@FILES@", "\n".join(files))
            code = code.replace("@HOST@", "Darwin-arm64" if platform == "mac" else "Linux-x86_64")
            write("deploy.sh", code)
            if platform == "mac":
                make_app(root, version, source, code, write)
            for job in ("Install", "Uninstall"):
                wrapper = f'''#!/bin/bash
# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
exec /bin/bash "$(dirname "$0")/deploy.sh" {job.lower()}
'''
                if platform == "mac" and job == "Install":
                    wrapper = wrapper.replace('exec /bin/bash', 'if [[ -z ${DESTDIR:-} ]]; then exec /usr/bin/open "$(dirname "$0")/D-Cine Installer.app"; fi\nexec /bin/bash')
                write(f"{job}.{suffix}", wrapper, True)
    with ZipFile(output) as archive:
        if archive.testzip():
            raise SystemExit(f"Corrupt archive {output}")
    print(output)
    return [output, msi] if win else [output]


subprocess.run(["node", root / "scripts/manual.mjs"], check=True)
outputs = [file for platform in sys.argv[1:] or targets for file in package(platform)]
with (dest / "SHA256SUMS").open("w") as sums:
    for archive in sorted(outputs):
        print(hashlib.sha256(archive.read_bytes()).hexdigest(), archive.name, sep="  ", file=sums)
