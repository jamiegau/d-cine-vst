# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Run each extracted installer in isolation. Requires bash and pwsh."""
import hashlib
import os
import re
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
for line in (root / "dist/SHA256SUMS").read_text().splitlines():
    digest, name = line.split()
    assert hashlib.sha256((root / "dist" / name).read_bytes()).hexdigest() == digest
    with TemporaryDirectory(prefix="D-Cine test ") as folder:
        target = Path(folder).resolve() / "target"
        package = Path(folder) / Path(name).stem
        with ZipFile(root / "dist" / name) as archive:
            archive.extractall(folder)
            assert all((item.external_attr >> 16) & 0o111 for item in archive.infolist()
                       if item.filename.endswith((".sh", ".command")) and "deploy" not in item.filename)

        pages = list((package / "docs").glob("*.html"))
        assert len(pages) == 5
        for page in pages:
            for href in re.findall(r'(?:src|href)="([^"]+)"', page.read_text()):
                if not href.startswith(("https://", "#")):
                    assert (page.parent / href).is_file(), href

        def run(action, success=True):
            if "Windows" in name:
                cmd = ["pwsh", "-NoProfile", "-File", "deploy.ps1", action, "-StagingRoot", str(target)]
            else:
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
