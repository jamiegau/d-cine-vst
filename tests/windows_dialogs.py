# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Exercise the real MSI dialogs on an isolated Windows runner."""
import ctypes as ct
from ctypes import wintypes as w
import hashlib
import os
from pathlib import Path
import subprocess
import time
import urllib.request

if os.getenv("GITHUB_ACTIONS") != "true" or os.getenv("RUNNER_ENVIRONMENT") != "github-hosted":
    raise SystemExit("Requires an isolated GitHub-hosted Windows runner")

ui = ct.windll.user32
callback = ct.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
current = Path("D-Cine test.msi").resolve()
old = Path("previous.msi").resolve()
version = Path('package.json').read_text().split('"version": "')[1].split('"')[0]
plugin = Path(os.environ["CommonProgramFiles"]) / "OFX/Plugins/DCineLightBudget.ofx.bundle/Contents/Win64/DCineLightBudget.ofx"


def children(parent=None):
    titles = {}
    @callback
    def read(handle, arg):
        hwnd = w.HWND(handle)
        buff = ct.create_unicode_buffer(512)
        if ui.IsWindowVisible(hwnd) and ui.GetWindowTextW(hwnd, buff, len(buff)):
            titles[buff.value.replace('&', '')] = hwnd
        return True
    ui.EnumChildWindows(parent, read, 0)
    return titles


def capture(hwnd, tag):
    # Capture only this test's MSI dialog, including on a non-interactive CI desktop.
    source = r"""
    Add-Type -AssemblyName System.Drawing
    Add-Type -TypeDefinition @'
    using System;
    using System.Runtime.InteropServices;
    public class WindowCapture {
        [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
        [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
        [StructLayout(LayoutKind.Sequential)] public struct Rect {public int left,top,right,bottom;}
    }
'@
    $h = [IntPtr]HANDLE_VALUE
    $r = New-Object WindowCapture+Rect
    if (![WindowCapture]::GetWindowRect($h,[ref]$r)) { exit 1 }
    $bitmap = New-Object System.Drawing.Bitmap(($r.right-$r.left),($r.bottom-$r.top))
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $dc = $graphics.GetHdc()
    $ok = [WindowCapture]::PrintWindow($h,$dc,2)
    $graphics.ReleaseHdc($dc)
    if (!$ok) { exit 1 }
    $bitmap.Save((Join-Path (Get-Location) 'FILE_NAME'),[System.Drawing.Imaging.ImageFormat]::Png)
    """
    subprocess.run(['powershell.exe', '-NoProfile', '-NonInteractive', '-Command',
                    source.replace('HANDLE_VALUE', str(hwnd.value)).replace('FILE_NAME', tag + '.png')],
                   timeout=12, check=True)


def choose(label, click, expected, tag):
    log = Path(tag + '.log')
    proc = subprocess.Popen(["msiexec.exe", "/i", str(current), "/norestart", "/L*v", str(log.resolve())])
    seen = []
    try:
        for i in range(160):
            title = children().get('D-Cine Post Production Tools')
            if title:
                items = children(title)
                seen = list(items)
                if label in items and 'Exit' in items:
                    print(tag, seen, flush=True)
                    if label == 'Replace':
                        assert any('0.8.0' in text for text in seen), seen
                    if label == 'Install again':
                        assert any(version in text for text in seen)
                    if click == 'Exit':
                        capture(title, tag)
                    ui.PostMessageW(items[click], 0x00F5, 0, 0)  # BM_CLICK
                    assert proc.wait(timeout=45) == expected, proc.returncode
                    return
            if proc.poll() is not None:
                break
            time.sleep(.2)
        raise AssertionError((tag, seen, proc.poll()))
    except Exception:
        text = log.read_text('utf-16', errors='replace')
        print('\n'.join(x for x in text.splitlines() if any(key in x for key in (
            'Error ', 'Return value 3', 'DCINE_', 'WIX_', 'Dialog', 'Action start', 'Note: 1: 2')))[-4700:])
        raise
    finally:
        if proc.poll() is None:
            proc.terminate()


def quiet(package, action):
    subprocess.run(['msiexec.exe', action, str(package), '/qn', '/norestart'], check=True, timeout=55)


assert not plugin.exists()
choose('Install', 'Exit', 1602, 'fresh-exit')
assert not plugin.exists()
choose('Install', 'Install', 0, 'fresh')
new_bytes = plugin.read_bytes()
choose('Install again', 'Exit', 1602, 'same-exit')
plugin.unlink()
choose('Install again', 'Install again', 0, 'same-repair')
assert plugin.read_bytes() == new_bytes
quiet(current, '/x')
url = 'https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.0/D-Cine-0.8.0-Windows-x64.msi'
urllib.request.urlretrieve(url, old)
assert hashlib.sha256(old.read_bytes()).hexdigest() == 'bd7cb725a021c0295fc4abbaebf48fc5e74cf4f36b033ea52944b61faff70268'
quiet(old, '/i')
previous = plugin.read_bytes()
assert previous != new_bytes
choose('Replace', 'Exit', 1602, 'replace-exit')
assert plugin.read_bytes() == previous
choose('Replace', 'Replace', 0, 'replace')
assert plugin.read_bytes() == new_bytes
quiet(current, '/x')
assert not plugin.exists()
print('PASS all interactive Windows Installer choices')
