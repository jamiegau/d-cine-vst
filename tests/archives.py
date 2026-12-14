# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Run each extracted installer in isolation. Requires bash and msitools."""
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
version = json.loads((root / "package.json").read_text())["version"]
for line in (root / "dist/SHA256SUMS").read_text().splitlines():
    digest, name = line.split()
    assert name.startswith(f"D-Cine-{version}-")
    assert hashlib.sha256((root / "dist" / name).read_bytes()).hexdigest() == digest
    if name.endswith(".msi"):
        continue
    with TemporaryDirectory(prefix="D-Cine test ") as folder:
        target = Path(folder).resolve() / "target"
        package = Path(folder) / Path(name).stem
        with ZipFile(root / "dist" / name) as archive:
            archive.extractall(folder)
            assert all((item.external_attr >> 16) & 0o111 for item in archive.infolist()
                       if item.filename.endswith((".sh", ".command")) and "deploy" not in item.filename)

        # Guard against packaging stale plugin binaries under a new release name.
        bundles = [b for b in (package / "plugins").iterdir() if b.name.startswith("DCine")]
        assert len(bundles) == 3
        for bundle in bundles:
            binary, = [p for p in (bundle / "Contents").glob("*/*") if p.name.startswith("DCine")]
            label = version if "Linux" in name and bundle.suffix == ".vst3" else "v" + version
            assert label.encode() in binary.read_bytes(), (binary, label)

        pages = list((package / "docs").glob("*.html"))
        assert len(pages) == 5
        for page in pages:
            for href in re.findall(r'(?:src|href)="([^"]+)"', page.read_text()):
                if not href.startswith(("https://", "#")):
                    assert (page.parent / href).is_file(), href

        if "Windows" in name:
            msi = package / Path(name).with_suffix(".msi").name
            assert msi.read_bytes() == (root / "dist" / msi.name).read_bytes()
            assert not list(package.rglob("*.ps1"))
            for job in ("Install", "Uninstall"):
                cmd = (package / (job + ".cmd")).read_text().lower()
                assert "msiexec.exe" in cmd and "powershell" not in cmd
            product = subprocess.check_output(["msiinfo", "export", msi, "Property"], text=True)
            code = re.search(r"ProductCode\s+(\{[0-9A-F-]+\})", product)[1]
            assert code in (package / "Uninstall.cmd").read_text()
            assert msi.name in (package / "Install.cmd").read_text()
            assert "ALLUSERS\t1" in product
            assert "x64;1033" in subprocess.check_output(["msiinfo", "suminfo", msi], text=True)
            target.mkdir()
            subprocess.run(["msiextract", "-C", target, msi], stdout=subprocess.DEVNULL, check=True)
            for path in (package / "plugins").rglob("*"):
                if path.is_file():
                    folder = "OFX/Plugins" if path.suffix == ".ofx" else "VST3"
                    assert path.read_bytes() == (target / folder / path.relative_to(package / "plugins")).read_bytes()
            cube = next((package / "lut").glob("*.cube"))
            assert (target / "Blackmagic Design/DaVinci Resolve/Support/LUT/D-Cine" / cube.name).read_bytes() == cube.read_bytes()
            for item in pages + list((package / "docs/images").glob("*.webp")):
                installed = target / "D-Cine/Post Production Tools" / item.relative_to(package)
                assert installed.read_bytes() == item.read_bytes()
            print("PASS", name, "and standalone MSI payload")
            continue

        def run(action, success=True):
            cmd = ["bash", action + (".command" if "macOS" in name else ".sh")]
            result = subprocess.run(cmd, cwd=package, env=dict(os.environ, DESTDIR=str(target)),
                                    capture_output=True, text=True)
            assert (result.returncode == 0) == success, (result.stdout, result.stderr)

        def files():
            return [p for p in target.rglob("*") if p.is_file()]

        run("Install")
        expected = [p for top in ["plugins", "lut"] for p in (package / top).rglob("*") if p.is_file()]
        assert sorted(p.read_bytes() for p in files() if p.parent.name not in ("install", "Install")) == sorted(
            p.read_bytes() for p in expected)
        run("Install")
        cube = next(target.rglob("*.cube"))
        original = cube.read_bytes()
        run("Uninstall")
        assert not files()
        cube.parent.mkdir(parents=True, exist_ok=True)
        cube.write_bytes(b"personal LUT")
        run("Install", False)
        assert files() == [cube]
        cube.write_bytes(original)
        run("Install")
        plugin = next(p for p in files() if p.name.startswith("DCineUpmix") and "Contents" in p.parts)
        plugin.write_bytes(b"local modification")
        run("Uninstall")
        assert plugin.read_bytes() == b"local modification" and cube.read_bytes() == original
        print("PASS", name)
