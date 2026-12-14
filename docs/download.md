# Download

Version 0.6.1 includes both VST3s, the Light Budget OpenFX bundle, the 48-nit LUT, licences and an illustrated offline manual. On Windows choose the standalone MSI. Mac and Linux use ZIPs.

## Choose your computer

| Release | Architecture | Interface |
| --- | --- | --- |
| [Download Mac ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.1/D-Cine-0.6.1-macOS-arm64.zip) | macOS 12 or later, Apple silicon | Native editors and scope. Run Resolve natively. |
| [Windows installer](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.1/D-Cine-0.6.1-Windows-x64.msi) | Windows x64 | Recommended. Double-click the MSI. No PowerShell required. |
| [Windows ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.1/D-Cine-0.6.1-Windows-x64.zip) | 64-bit x86 PC | Optional copy of the same MSI with CMD launchers, manual and loose plugin files. |
| [Download Linux ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.1/D-Cine-0.6.1-Linux-x64.zip) | x86-64, glibc 2.28 or later | Generic VST3 controls and OpenFX overlays. No floating scope or custom editors. |

[SHA-256 checksums](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.1/SHA256SUMS) · [Release notes](https://github.com/jamiegau/d-cine-vst/releases/tag/v0.6.1) · [MIT source](https://github.com/jamiegau/d-cine-vst)

The Mac build uses ad hoc signatures and is unnotarised. Windows packages are unsigned. Windows and Linux were cross-compiled and require native Resolve testing. Linux meter visibility depends on whether the host displays read-only VST3 parameters. Test on a copy before production use.

## Prepare to install

1. Save your project, exit Resolve and close other audio or video hosts.
2. Compare the download with the checksums above. In the download directory use `certutil -hashfile D-Cine-0.6.1-Windows-x64.msi SHA256` in Windows Command Prompt, `shasum -a 256 D-Cine-0.6.1-macOS-arm64.zip` on Mac or `sha256sum D-Cine-0.6.1-Linux-x64.zip` on Linux. If the strings differ, stop.
3. If using a ZIP, extract the entire folder to a local drive. The standalone MSI needs no extraction.
4. If an earlier script installed the tools, remove them with that release’s uninstaller first. Back up manually copied bundles and LUTs and move them outside the scanned folders. Keep personal presets.

## Windows PC

1. Download **D-Cine-0.6.1-Windows-x64.msi** above. Double-click it in File Explorer and approve the Windows Installer prompt. You can also double-click **Install.cmd** in the extracted Windows ZIP. Both use the same MSI.
2. Check **Settings → Apps → Installed apps** for **D-Cine Post Production Tools**. The offline guide is in `C:\Program Files\D-Cine\Post Production Tools\docs\intro.html`.
3. Reopen Resolve, verify the effects and refresh the LUT list as described below.

**If the old installer said deploy.ps1 was not digitally signed**, use the new MSI. When Windows blocked that script before it started, there is nothing from that attempt to remove. The MSI does not run scripts or change PowerShell settings. A managed PC may also restrict unsigned applications. Ask your IT administrator for an approved installation if Windows blocks the MSI.

**If the installer finds an earlier copy**, exit Resolve. Back up the matching D-Cine bundles and LUT from the manual locations below, then move them out of those folders and retry. Use this method if the older script-based uninstaller is also blocked. Keep unrelated files in place.

## Mac on Apple silicon

Open Terminal. Type `cd`, a space, drag the extracted folder into Terminal and press Return. Run `bash Install.command`. When prompted, enter your administrator password. Terminal does not display password characters. Check for the completion message before relaunching Resolve normally.

If macOS blocks an unverified item, verify the source and checksum. Use your organisation’s approved installation process or build the source locally. Keep Gatekeeper enabled. Check both `~/Library/Audio/Plug-Ins/VST3` and `~/Library/OFX/Plugins` for old user copies if you see stale controls.

## Linux workstation

In a terminal, change into the extracted folder and run `bash Install.sh`. The script uses sudo for system folders. Check that your VST3 host scans **/usr/lib/vst3**. If it only scans user locations, use manual installation in **~/.vst3** instead. Confirm that your Resolve build supports the desired plugin format before relying on it.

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
2. On Fairlight, open **Mixer** and use **Effects +** on a compatible strip. Find **D-Cine Leq(m)** and **D-Cine Stereo Upmix**. Try the [calibration check](loudness.md) and [routing test](upmix.md).
3. On Edit, put an Adjustment Clip above picture, apply **D-Cine Light Budget** and check **Inspector → Effects → Open FX**. An empty panel can indicate an earlier build still loaded in memory. Confirm the path and restart.
4. In **Project Settings → Color Management → Lookup Tables**, click **Update Lists**. Verify **D-Cine** in the Color page LUT browser. Leave the project LUT selectors alone. Read [the 48-nit check](hdr-light-budget.md) before using it.

## Remove or upgrade

Back up timelines that depend on the tools and LUT. Resolve may flag missing effects or render differently after removal. Close all hosts first. On Mac and Linux use the same package folder and privileges.

- Mac — `bash Uninstall.command`
- Windows — open **Settings → Apps → Installed apps → D-Cine Post Production Tools → Uninstall** or double-click **Uninstall.cmd** in the extracted ZIP. Back up any local changes to installed files first. Windows Installer manages those files. Personal presets are separate.
- Linux — `bash Uninstall.sh`

Reopen Resolve, refresh the LUT list and check the plugin scan. On Mac and Linux the scripts only remove files they installed that still match the supplied checksums. Changed files, identical pre-existing copies and user presets remain. For a manual installation, remove only the bundles and LUT you copied. Preserve other plugins, LUTs and parent directories. If a conflict stops installation, back up that entire bundle outside the scan directory and rerun.
