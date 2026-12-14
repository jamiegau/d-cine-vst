# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Run on a disposable Windows CI runner, never on a workstation."""
import os
from pathlib import Path
import subprocess
import winreg

if os.getenv("GITHUB_ACTIONS") != "true" or os.getenv("RUNNER_ENVIRONMENT") != "github-hosted":
    raise SystemExit("Requires an isolated GitHub-hosted Windows runner")

msi = Path("D-Cine test.msi").resolve()
common = Path(os.environ["CommonProgramFiles"])
lut = Path(os.environ["ProgramData"]) / "Blackmagic Design/DaVinci Resolve/Support/LUT/D-Cine"
cube = lut / "DCine-PQ-SDR-100-to-Cinema-48.cube"
manual = Path(os.environ["ProgramFiles"]) / "D-Cine/Post Production Tools/docs"
plugins = [common / f"VST3/{name}.vst3/Contents/x86_64-win/{name}.vst3"
           for name in ("DCineLeqM", "DCineUpmix")]
plugins.append(common / "OFX/Plugins/DCineLightBudget.ofx.bundle/Contents/Win64/DCineLightBudget.ofx")
files = [*plugins, cube, manual / "intro.html", manual / "images/timeline-early.webp"]


def run(name, action, expected=0):
    log = Path(name + ".log").resolve()
    result = subprocess.run(["msiexec.exe", action, str(msi), "/qn", "/norestart", "/L*v", str(log)])
    print(name, "exit", result.returncode)
    if result.returncode != expected:
        lines = log.read_text(encoding="utf-16", errors="replace").splitlines()
        print("\n".join(line for line in lines if any(key in line for key in
              ["Return value 3", "DCINE_FOUND", "Error ", "Product:", "LaunchConditions"]))[-3500:])
        raise SystemExit("Unexpected Windows Installer status")


def registered():
    key = r"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall"
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, key) as root:
        for i in range(winreg.QueryInfoKey(root)[0]):
            with winreg.OpenKey(root, winreg.EnumKey(root, i)) as app:
                try:
                    if winreg.QueryValueEx(app, "DisplayName")[0] == "D-Cine Post Production Tools":
                        return True
                except FileNotFoundError:
                    pass
    return False


assert not registered() and not any(path.exists() for path in files)
lut.mkdir(parents=True, exist_ok=True)
cube.write_bytes(b"prior manual installation")
run("conflict", "/i", 1603)
assert cube.read_bytes() == b"prior manual installation" and not plugins[0].exists()
cube.unlink()
run("install", "/i")
assert registered()
for path in files:
    assert path.is_file() and path.stat().st_size > 0, path
    print("Installed", path)
assert cube.read_bytes() == (Path("lut") / cube.name).read_bytes()
plugins[0].unlink()
run("repair", "/fo")
assert plugins[0].is_file()
personal = lut / "my-other-lut.cube"
personal.write_bytes(b"personal")
run("uninstall", "/x")
assert not registered() and not any(path.exists() for path in files)
assert personal.read_bytes() == b"personal"
print("PASS Windows Installer")
