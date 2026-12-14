# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Build a tiny, non-distributable fixture for testing MSI dialogs in CI."""
import json
from pathlib import Path
import sys
sys.path.insert(0, 'scripts')
from windows_msi import make_msi

files = []
for name in ['DCineLeqM', 'DCineUpmix']:
    files.append(('CommonFiles64Folder', f'VST3/{name}.vst3/Contents/x86_64-win/{name}.vst3', b'CI fixture'))
files.extend([
    ('CommonFiles64Folder', 'OFX/Plugins/DCineLightBudget.ofx.bundle/Contents/Win64/DCineLightBudget.ofx', b'CI fixture'),
    ('CommonAppDataFolder', 'Blackmagic Design/DaVinci Resolve/Support/LUT/D-Cine/DCine-PQ-SDR-100-to-Cinema-48.cube',
     Path('lut/DCine-PQ-SDR-100-to-Cinema-48.cube').read_bytes()),
    ('ProgramFiles64Folder', 'D-Cine/Post Production Tools/docs/intro.html', b'CI manual'),
    ('ProgramFiles64Folder', 'D-Cine/Post Production Tools/docs/images/timeline-early.webp', b'CI image'),
])
make_msi(Path('D-Cine test.msi'), json.loads(Path('package.json').read_text())['version'], files)
