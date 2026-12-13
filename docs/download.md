# Download

Version 0.6.0 includes both VST3s, the Light Budget OpenFX bundle, the 48-nit LUT, install and removal scripts, licences and illustrated offline HTML and Markdown guides. Download one complete ZIP. The GitHub source archives contain code for developers.

### What changed in 0.6.0

On Mac and Windows the Light Budget scope remembers measurements by timecode while the effect instance lives. It follows the host timeline when available and falls back to render requests and time notifications. [See reverse playback and gaps](hdr-light-budget.md). The native Mac window was tested with a simulated OpenFX timeline. Resolve-specific clock behaviour still needs confirmation.

Upgrading from 0.5.0? Close Resolve and run the old package’s uninstaller before installing 0.6.0. If you need the old scripts, download your platform from the [0.5.0 release](https://github.com/jamiegau/d-cine-vst/releases/tag/v0.5.0).

## Choose your computer

| Release | Architecture | Interface |
| --- | --- | --- |
| [Download Mac ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.0/D-Cine-0.6.0-macOS-arm64.zip) | macOS 12 or later, Apple silicon | Native editors and scope. Run Resolve natively. |
| [Download Windows ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.0/D-Cine-0.6.0-Windows-x64.zip) | 64-bit x86 PC | Native editors and scope built for Windows. |
| [Download Linux ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.0/D-Cine-0.6.0-Linux-x64.zip) | x86-64, glibc 2.28 or later | Generic VST3 controls and OpenFX overlays. No floating scope or custom editors. |

[SHA-256 checksums](https://github.com/jamiegau/d-cine-vst/releases/download/v0.6.0/SHA256SUMS) · [Release notes](https://github.com/jamiegau/d-cine-vst/releases/tag/v0.6.0) · [MIT source](https://github.com/jamiegau/d-cine-vst)

Mac builds use ad hoc signatures and are unnotarised. Windows binaries are unsigned. Windows and Linux were cross-compiled. Installer logic was exercised in temporary directories on Mac. Native Resolve operation on Windows and Linux still requires verification. Linux meter visibility depends on whether the host displays read-only VST3 parameters. Test with a copy before production use.

## Prepare to install

1. Save your project, exit Resolve and close other audio or video hosts.
2. Compare your ZIP with the checksums above. In the download directory use `shasum -a 256 D-Cine-0.6.0-macOS-arm64.zip` on Mac, `Get-FileHash .\D-Cine-0.6.0-Windows-x64.zip` in Windows PowerShell or `sha256sum D-Cine-0.6.0-Linux-x64.zip` on Linux. If the strings differ, stop.
3. Extract the entire folder to a local drive. Keep **plugins**, **lut** and the deployment script together. Close any preview of the archive.
4. Upgrading? Uninstall the older version with its own scripts first. Move manual installations, including per-user duplicates, to a backup outside scanned folders. Personal presets can stay.

## Mac on Apple silicon

Open Terminal. Type `cd`, a space, drag the extracted folder into Terminal and press Return. Run `bash Install.command`. When prompted, enter your administrator password. Terminal does not display password characters. Check for the completion message before relaunching Resolve normally.

If macOS blocks an unverified item, verify the source and checksum. Use your organisation’s approved installation process or build the source locally. Keep Gatekeeper enabled. Check both `~/Library/Audio/Plug-Ins/VST3` and `~/Library/OFX/Plugins` for old user copies if you see stale controls.

## Windows PC

Right-click the ZIP, choose **Extract All**, then open the extracted folder. Right-click **Install.cmd → Run as administrator**. Windows 11 may put this under **Show more options**. Read the PowerShell output before closing. If script execution is restricted, use the manual paths below with an administrator. Leave machine policy in place.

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

Back up timelines that depend on the tools and LUT. Resolve may flag missing effects or render differently after removal. Close the hosts and use the same package folder and privileges.

- Mac — `bash Uninstall.command`
- Windows — right-click **Uninstall.cmd → Run as administrator**
- Linux — `bash Uninstall.sh`

Reopen Resolve, refresh the LUT list and check the plugin scan. Only files installed by the script and still matching its checksums are removed. Changed files, identical pre-existing copies and user presets remain. For a manual installation, remove only the bundles and LUT you copied. Preserve other plugins, LUTs and parent directories. If a conflict stops installation, back up that entire bundle outside the scan directory and rerun.
