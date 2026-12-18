# Download

Version 0.8.4 includes both VST3s, the Light Budget OpenFX bundle, the 48-nit LUT, licences and an illustrated offline manual. Use the Windows MSI or open D-Cine Installer.app inside the Apple silicon ZIP. Linux includes shell scripts.

**Anonymous usage tracking and update checks are enabled by default.** Read [how reporting works and how to disable it](intro.md) before installation.

## Choose your computer

| Release | Architecture | Interface |
| --- | --- | --- |
| [Mac installer app (ZIP)](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-macOS-arm64.zip) | macOS 12 or later, Apple silicon | Extract the ZIP. Double-click D-Cine Installer.app. Run Resolve natively. |
| [Windows installer](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-Windows-x64.msi) | Windows x64 | Recommended. Double-click the MSI. No PowerShell required. |
| [Windows ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-Windows-x64.zip) | 64-bit x86 PC | Optional copy of the same MSI with CMD launchers, manual and loose plugin files. |
| [Download Linux ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-Linux-x64.zip) | x86-64, glibc 2.28 or later | Generic VST3 controls and OpenFX overlays. No floating scope or custom editors. |

[SHA-256 checksums](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/SHA256SUMS) · [Release notes](https://github.com/jamiegau/d-cine-vst/releases/tag/v0.8.4) · [MIT source](https://github.com/jamiegau/d-cine-vst)

The Mac app and plugins are ad hoc signed. The app is unnotarised and its embedded installer package is unsigned. The Windows installer is unsigned. An administrator prompt alone does not establish the publisher’s identity. Windows and Linux builds are cross-compiled. Linux meter visibility depends on whether the host displays read-only VST3 parameters. Test on a copy before production use.

## Prepare to install

1. Save your project, exit Resolve and close other audio or video hosts.
2. Compare the download with the checksums above. In the download directory use `certutil -hashfile D-Cine-0.8.4-Windows-x64.msi SHA256` in Windows Command Prompt, `shasum -a 256 D-Cine-0.8.4-macOS-arm64.zip` on Mac or `sha256sum D-Cine-0.8.4-Linux-x64.zip` on Linux. If the strings differ, stop.
3. If using a ZIP, extract the entire folder to a local drive. The standalone MSI needs no extraction.
4. Keep a backup of personal presets and any modified files. Only one copy of each plugin should be in the host’s scan paths. Leave unrelated plugins and LUTs in place.

## What the installer asks

| What it finds | Available choices | What happens |
| --- | --- | --- |
| No system installation | **Install** or **Exit** | Install the suite for all users. |
| A different version | **Replace** or **Exit** | Check both version numbers. Replace switches to the downloaded version, even if it is older. |
| The same version | **Install again** or **Exit** | Reinstall the same release to restore missing files. |
| A manually copied or modified file | Check the reported path | Back up the file, move the affected bundle outside the scan folders, then try again. |

**Exit** closes the prompt before any files change. Neither installer uninstalls other vendors’ products. Your saved Upmix presets live separately. If you use Linux, follow the script instructions below.

## Windows PC

1. Double-click **D-Cine-0.8.4-Windows-x64.msi** in Explorer. The optional Windows ZIP contains the identical installer. Its **Install.cmd** opens the same dialog.
2. Read the installed and incoming versions. Choose the action above, then approve Windows Installer if prompted. For a replacement, back up any changes to the installed files first.
3. Find **D-Cine Post Production Tools** under **Settings → Apps → Installed apps**. Open the offline manual at `C:\Program Files\D-Cine\Post Production Tools\docs\intro.html`.
4. Reopen Resolve and complete the checks below.

![First installation on Windows. Select Install to continue or Exit to cancel.](images/windows-fresh-exit.webp)

![Example from an earlier release. Check both version numbers before choosing Replace.](images/windows-replace-exit.webp)

![The same release is installed. Install again restores the managed files.](images/windows-same-exit.webp)

The MSI recognises versions registered by Windows Installer. A previous manual or legacy PowerShell installation may need to be moved first. If Windows blocked the old script before it started, that attempt installed nothing. The new installer requires no PowerShell scripts or execution policy changes. If your organisation blocks unsigned software, use its approved installation process.

## Mac on Apple silicon

1. Unzip **D-Cine-0.8.4-macOS-arm64.zip** in Finder. Open the resulting folder and double-click **D-Cine Installer.app**. Finder may hide the .app extension. No Terminal command is required for installation.
2. Read the version prompt and choose **Install**, **Replace**, **Install again** or **Exit**. If Resolve is running, save your work and quit it before trying again.
3. Continue in Apple’s **Installer**, choose the startup disk and approve the administrator request. Wait for the success message. If you cancel before installation, reopen the app when ready.
4. Keep the extracted folder for its offline guide and **Uninstall.command**. Reopen Resolve normally and check the plugin versions.

![Example from an earlier release. Choose Replace to upgrade for all users or Exit to keep the installed version.](images/mac-replace.webp)

The app reads the three system bundle versions. A second warning identifies per-user copies under `~/Library/Audio/Plug-Ins/VST3` or `~/Library/OFX/Plugins`. Those copies can take precedence. Back up and move only the old D-Cine user bundles outside the scan folders. Installing the system version does not remove user copies.

The installer checks previous D-Cine file receipts before replacing managed files. If a manual copy or a local change blocks installation, check the Installer log, back up the affected bundle or LUT and move it out of the way. Do not remove the entire VST3, OFX or LUT folder. If macOS blocks the app, verify the release and checksum and follow your organisation’s approved installation process. Keep Gatekeeper enabled.

## Linux workstation

Remove any previous script installation with its matching uninstaller first. In a terminal, change into the extracted folder and run `bash Install.sh`. The script uses sudo for system folders. Check that your VST3 host scans **/usr/lib/vst3**. If it only scans user locations, use manual installation in **~/.vst3** instead. Confirm that your Resolve build supports the desired plugin format before relying on it.

## Manual locations

Copy each **whole bundle**, including its Contents directory. The two audio bundles are **DCineLeqM.vst3** and **DCineUpmix.vst3**. The video bundle is **DCineLightBudget.ofx.bundle**. Copy **DCine-PQ-SDR-100-to-Cinema-48.cube** into the D-Cine subfolder of your active LUT directory.

| System | VST3 directory | OpenFX directory |
| --- | --- | --- |
| Mac | `/Library/Audio/Plug-Ins/VST3` | `/Library/OFX/Plugins` |
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\OFX\Plugins` |
| Linux | `/usr/lib/vst3` | `/usr/OFX/Plugins` |

Default Resolve LUT roots follow the [Resolve reference manual](https://documents.blackmagicdesign.com/UserManuals/DaVinciResolveReferenceManual.pdf#page=153). Use **Open LUT Folder** to confirm your actual path.

- Mac — `/Library/Application Support/Blackmagic Design/DaVinci Resolve/LUT`
- Windows — `C:\ProgramData\Blackmagic Design\DaVinci Resolve\Support\LUT`
- Linux — `/opt/resolve/LUT`

![Resolve Lookup Tables settings with Update Lists and Open LUT Folder below the selectors](images/luts.webp)

## Verify the installation

1. Restart the host. Open **Preferences → System → Audio Plugins** and confirm both D-Cine entries are enabled. Add the VST3 directory to the scan list if absent. Save and restart.
2. On Fairlight, open **Mixer** and use **Effects +** on a compatible strip. Find **D-Cine Leq(m)** and **D-Cine Stereo Upmix**. Put [Upmix on the advert track](upmix.md) and [Leq(m) on Bus 1](loudness.md).
3. On Edit, put an Adjustment Clip above picture, apply **D-Cine Light Budget** and check **Inspector → Effects → Open FX**. An empty panel can indicate an earlier build still loaded in memory. Confirm the path and restart.
4. In **Project Settings → Color Management → Lookup Tables**, click **Update Lists**. Verify **D-Cine** in the Color page LUT browser. Leave the project LUT selectors alone. Read [the 48-nit check](hdr-light-budget.md) before using it.

### Check which version is running

Open each effect on Mac or Windows. Look for the version you installed immediately to the left of **D-CINE.NET** in both VST3 windows and below the **Light Budget** title in the floating scope. You can read the number during playback or with Help open. Each window reports the plugin loaded by the host.

If an older number appears or the version is missing, quit Resolve fully. Check the system and user paths above for duplicate D-Cine bundles. Back up and move older copies outside the scan folders, reopen Resolve and check all three windows again. Versions before 0.8.1 have no header number. On Linux use the host’s plugin information where available.

## Remove or upgrade

Back up timelines that depend on the tools and LUT. Resolve may flag missing effects or render differently after removal. Close all hosts first. On Mac and Linux use the same package folder and privileges.

- Mac — double-click **Uninstall.command** in the matching extracted folder. Alternatively, in Terminal change to that folder and run `bash Uninstall.command`. Approve the administrator prompt.
- Windows — open **Settings → Apps → Installed apps → D-Cine Post Production Tools → Uninstall** or double-click **Uninstall.cmd** in the extracted ZIP. Back up any local changes to installed files first. Windows Installer manages those files. Personal presets are separate.
- Linux — `bash Uninstall.sh`

Reopen Resolve, refresh the LUT list and check the plugin scan. On Mac and Linux the scripts only remove files they installed that still match the supplied checksums. Changed files, identical pre-existing copies and user presets remain. For a manual installation, remove only the bundles and LUT you copied. Preserve other plugins, LUTs and parent directories. If a conflict stops installation, back up that entire bundle outside the scan directory and rerun.
