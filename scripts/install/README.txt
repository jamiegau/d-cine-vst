@NAME@  |  Cine Post Prod Tools
Open source under MIT. https://github.com/jamiegau/d-cine-vst
Online manual: https://tools.d-cine.net/s1/cine-post-prod-tools/intro/
Offline manual: open docs/intro.html in a browser. Markdown is also included.

Close Resolve and audio hosts. Extract the complete ZIP first. Verify its
SHA-256 against the matching SHA256SUMS. Keep this folder for removal.
These builds are unsigned on Windows and ad hoc signed on Apple silicon.
Only run files from a trusted release and follow your organisation's policy.

macOS on Apple silicon: in Terminal change to this extracted folder and
run bash Install.command. Supply the administrator password when prompted.
Windows x64: double-click the MSI or Install.cmd and approve installation.
No PowerShell or policy changes are needed. If an old deploy.ps1 was blocked
before it ran, there is nothing to remove from that attempt. If you already
have older copies, see the migration steps in docs/download.html.
Linux x64: from this directory run bash Install.sh. sudo is required.

This package uses Install.@EXT@ and Uninstall.@EXT@. Remove an earlier
version with its own uninstaller first. Back up manual copies and move
them outside the plugin scan paths to prevent conflicts. Files with
different contents stop installation. The installers use system locations.
See docs/download.md for paths, troubleshooting and manual installation.

Restart Resolve. Check Preferences > System > Audio Plugins and enable
D-Cine Leq(m) and Stereo Upmix. On Edit, find D-Cine Light Budget under
Open FX. Open Project Settings > Color Management > Lookup Tables and
refresh the LUT list. See docs/hdr-light-budget.md BEFORE using the LUT.
It is for verified 100-nit SDR white already encoded in PQ. Do not apply
it to an absolute HDR master. Keep the OFX display on Pass through at export.

Leq(m) defaults to Follow and 10 s Short Term. Reset before each full
programme pass. Follow accumulates across loops. Choose New pass to
restart on each loop. See docs/loudness.html for comparison with WLM.

Light Budget on Mac and Windows: leave LIVE enabled to follow the playhead.
TC uses the host timeline clock. Render follows host requests if the clock
is unavailable. A seek recalls a stored reading. Only rendered frames are
updated. Reopening the scope on the same instance keeps history in memory.
See docs/hdr-light-budget.html for the illustrated reverse playback example.

To remove, quit Resolve. On Windows use Settings > Apps > Installed apps >
D-Cine Post Production Tools > Uninstall, or double-click Uninstall.cmd.
On Mac and Linux run the matching Uninstall script from the ZIP folder.
Back up modified package files before removal. Personal presets are separate.
Back up projects using the plugins and LUT before removal. Reopen Resolve
and refresh the LUT list. Linux uses generic host controls without the
native plugin panels or floating scope. See docs/download.md for limits.
