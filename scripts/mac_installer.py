# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Assemble a standalone AppKit launcher with a self-contained Apple Installer package."""
import plistlib
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


def make_app(root, version, source, deploy, write):
    with TemporaryDirectory(prefix="D-Cine installer ") as tmp:
        app = Path(tmp) / "D-Cine Installer.app"
        resources = app / "Contents/Resources"
        binary = app / "Contents/MacOS/D-Cine Installer"
        resources.mkdir(parents=True)
        binary.parent.mkdir()
        info = dict(CFBundlePackageType="APPL", CFBundleIdentifier="net.d-cine.PostToolsInstaller",
                    CFBundleName="D-Cine Installer", CFBundleIconFile="D-Cine.icns", CFBundleExecutable=binary.name,
                    CFBundleShortVersionString=version, CFBundleVersion=version,
                    LSMinimumSystemVersion="12.0", NSHighResolutionCapable=True)
        (app / "Contents/Info.plist").write_bytes(plistlib.dumps(info))
        subprocess.run(["swiftc", "-O", "-target", "arm64-apple-macosx12.0",
                        root / "scripts/install/MacInstaller.swift", "-o", binary], check=True)
        icons = Path(tmp) / "D-Cine.iconset"
        icons.mkdir()
        subprocess.run(["swift", root / "scripts/install/Icon.swift", icons], check=True)
        subprocess.run(["iconutil", "-c", "icns", icons, "-o", resources / "D-Cine.icns"], check=True)
        scripts = Path(tmp) / "scripts"
        scripts.mkdir()
        for bundle in ("DCineLeqM.vst3", "DCineUpmix.vst3", "DCineLightBudget.ofx.bundle"):
            shutil.copytree(source / bundle, scripts / "plugins" / bundle, copy_function=shutil.copy)
        shutil.copytree(root / "lut", scripts / "lut", copy_function=shutil.copy)
        (scripts / "deploy.sh").write_text(deploy)
        post = scripts / "postinstall"
        post.write_text('''#!/bin/bash
set -eu
[[ "$3" == / ]] || { echo "Choose the startup disk." >&2; exit 1; }
unset DESTDIR
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
exec /bin/bash "$(dirname "$0")/deploy.sh" install
''')
        post.chmod(0o755)
        subprocess.run(["pkgbuild", "--nopayload", "--scripts", scripts, "--identifier",
                        "net.d-cine.PostTools", "--version", version, resources / "D-Cine.pkg"], check=True)
        subprocess.run(["codesign", "--force", "--sign", "-", app], check=True)
        subprocess.run(["codesign", "--verify", "--strict", app], check=True)
        for item in sorted(app.rglob("*")):
            if item.is_file():
                write(item.relative_to(tmp).as_posix(), item.read_bytes(), item == binary)
