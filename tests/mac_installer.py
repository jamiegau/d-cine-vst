# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Test a Mac release and a previous release without touching the computer's plugins."""
import os
import plistlib
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

def run(*args, **kw):
    return subprocess.run(args, check=True, **kw)


with TemporaryDirectory(prefix="Cine Mac ") as tmp:
    work = Path(tmp).resolve()
    old, current = [Path(arg).resolve() for arg in sys.argv[1:]]
    for package in [old, current]:
        run('ditto', '-xk', package, work)
    folder = work / current.stem
    app = folder / 'D-Cine Installer.app'
    version = plistlib.loads((app / 'Contents/Info.plist').read_bytes())['CFBundleShortVersionString']
    assert current.stem == f'D-Cine-{version}-macOS-arm64'
    run('codesign', '--verify', '--strict', app)
    run('pkgutil', '--expand', app / 'Contents/Resources/D-Cine.pkg', work / 'pkg')
    embedded = work / 'pkg/Scripts'
    assert (embedded / 'deploy.sh').read_bytes() == (folder / 'deploy.sh').read_bytes()
    run('bash', '-n', embedded / 'postinstall')
    run('swiftc', '-D', 'TEST_INSTALLER', 'scripts/install/MacInstaller.swift', '-o', work / 'check')
    target = work / 'target'
    env = dict(os.environ, DESTDIR=str(target))

    def decision(expected):
        result = subprocess.check_output([work / 'check', version, target / 'Library'], text=True).strip()
        print(result, flush=True)
        assert result.endswith('] ' + expected)

    def install():
        run('bash', embedded / 'deploy.sh', 'install', env=env, stdout=subprocess.DEVNULL)

    decision('Install')
    run('bash', work / old.stem / 'Install.command', env=env, stdout=subprocess.DEVNULL)
    decision('Replace')
    ofx = target / 'Library/OFX/Plugins/DCineLightBudget.ofx.bundle'
    binary = ofx / 'Contents/MacOS/DCineLightBudget.ofx'
    original = binary.read_bytes()
    other = next(target.rglob('DCineLeqM'))
    original_audio = other.read_bytes()
    binary.write_bytes(b'personal copy')
    blocked = subprocess.run(['bash', embedded / 'deploy.sh', 'install'], env=env)
    assert blocked.returncode and other.read_bytes() == original_audio
    binary.write_bytes(original)
    install()
    decision('Install again')
    assert binary.read_bytes() != original
    binary.unlink()
    install()
    assert binary.is_file()
    for bundle in (folder / 'plugins').iterdir():
        if bundle.name.startswith("DCine"):
            installed = next(target.rglob(bundle.name))
            run('codesign', '--verify', '--strict', installed)
    run('bash', folder / 'Uninstall.command', env=env, stdout=subprocess.DEVNULL)
    assert not any(f.is_file() for f in target.rglob('*'))
    decision('Install')
    print('PASS prior version, conflict, replacement, reinstall, repair, removal')
