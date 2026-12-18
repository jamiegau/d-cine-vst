@NAME@  |  Cine Post Prod Tools
Open source under MIT. https://github.com/jamiegau/d-cine-vst
Online manual: https://tools.d-cine.net/s1/cine-post-prod-tools/intro/
Offline manual: open docs/intro.html in a browser. Markdown is also included.

Version checks and usage reporting
Each plugin load sends the plugin version, OS and version and approximate
timeline length band to tools.d-cine.net. The service timestamps loads and
estimates country and region from a masked network address. No project name,
media, installation ID or IP address is stored in the plugin event table.
The default retention is 24 months. For offline use, create an empty file
named .dcine-offline in your home folder or set DCINE_OFFLINE=1 before
opening Resolve. This disables the local duration query and update checks.
Hover over the teal arrow on Mac or Windows to see a newer release number.

Light Budget provides independent estimates for initial HDR trims. It does
not replace the Barco HDR Lightbox LSB-430. For light-steering projection,
check the final grade in a suite with a light-steering projector. See the
HDR guide for trailers, adverts and other pre-show material for DCI HDR
projection and direct-view LED screens.

Close Resolve and audio hosts. Extract the complete ZIP first. Verify its
SHA-256 against the matching SHA256SUMS. Keep this folder for removal.
These builds are unsigned on Windows and ad hoc signed on Apple silicon.
Only run files from a trusted release and follow your organisation's policy.

On Apple silicon double-click D-Cine Installer.app. Continue in Apple’s
Installer on your startup disk. If you see a warning about user copies,
move only your old D-Cine copies outside the user plugin scan folders.
Windows x64 users can double-click the MSI or Install.cmd. No PowerShell
scripts or changes to execution policy are required.

First install       Choose Install.
Different version   Check the versions and choose Replace to switch.
Same version        Choose Install again to reinstall or repair.
Exit                Leave the installation untouched.

Close Resolve first and approve the system administrator prompt only
for a verified download. The Mac app is unnotarised. Its embedded package
and the Windows installer are unsigned. Back up any manually copied or
modified files before replacing them. See docs/download.html for details.

On Linux remove an earlier version using its matching Uninstall.sh, then
run bash Install.sh from this folder. The installer uses sudo.

Restart Resolve. Check Preferences > System > Audio Plugins and enable
D-Cine Leq(m) and Stereo Upmix. On Edit, find D-Cine Light Budget under
Open FX. Open Project Settings > Color Management > Lookup Tables and
refresh the LUT list. See docs/hdr-light-budget.md BEFORE using the LUT.
It is for verified 100-nit SDR white already encoded in PQ. Do not apply
it to an absolute HDR master. Keep the OFX display on Pass through at export.

Leq(m) defaults to Follow and 10 s Short Term. Reset before each full
programme pass. Follow accumulates across loops. Choose New pass to
restart on each loop. Watch Instant (50 ms) for cuts and Momentary
(400 ms) for brief changes. On Mac and Windows the white ticks mark
your target. Check Long Term for the full programme. See docs/loudness.html
to measure Bus 1.

On Mac and Windows, check the loaded version beside D-CINE.NET in each
VST3 window and below the Light Budget title in the scope. Older builds
before 0.8.1 have no header version. If the number is missing or wrong,
quit the host and check for duplicate plugin copies in the scan folders.

Use Help on any native panel. Click D-CINE.NET for the online guide.
In Light Budget, LINK moves Resolve when you click or drag a graph.
Turn LINK off for independent review. LIVE follows the playhead.
TC uses the host timeline clock. Render follows host requests if the clock
is unavailable. A seek recalls a stored reading. Only rendered frames are
updated. Reopening the scope on the same instance keeps history in memory.
See docs/hdr-light-budget.html for the illustrated HDR workflow.

To remove, quit Resolve. On Windows use Settings > Apps > Installed apps >
D-Cine Post Production Tools > Uninstall, or double-click Uninstall.cmd.
On Mac double-click Uninstall.command. On Linux run bash Uninstall.sh.
Back up modified package files before removal. Personal presets are separate.
Back up projects using the plugins and LUT before removal. Reopen Resolve
and refresh the LUT list. Linux uses generic host controls without the
native plugin panels or floating scope. See docs/download.md for limits.
