# D-Cine · Cine Post Prod Tools

[Open-source project](https://github.com/jamiegau/d-cine-vst) · [MIT licence](LICENSE) · [Download 0.8.4](https://github.com/jamiegau/d-cine-vst/releases/tag/v0.8.4) · [Website](https://tools.d-cine.net/s1/cine-post-prod-tools/intro/)

Two VST3 audio effects and an OpenFX video scope for cinema finishing in DaVinci Resolve. Prepare a stereo commercial for a 5.1 room, check its integrated cinema loudness and review bright shots against an estimated projection or LED budget.

**Privacy notice.** These plugins track anonymous usage and check for updates on load by default. [See what is sent and how to opt out](#update-checks-and-privacy) before installation.

| Manual | What you can do |
| --- | --- |
| [Intro and Install](docs/intro.md) | Choose the right tool and make a working copy. |
| [Loudness / Leq(m)](docs/loudness.md) | Measure a whole spot and inspect a rolling 30-second history. |
| [Stereo Upmix to 5.1](docs/upmix.md) | Route stereo to six channels, audition dialogue and save presets. |
| [HDR Light Budget](docs/hdr-light-budget.md) | Set up PQ, check the 48-nit LUT and render an HDR test DCP. |
| [Download and uninstall](docs/download.md) | Get Apple silicon, Windows x64 or Linux x64 packages and checksums. |

## Where Light Budget fits in HDR cinema

**D-Cine Light Budget is an independent guide for initial trims. It does not replace the [Barco HDR Lightbox LSB-430](https://assets.barco.com/asset/888ce5ad-52dc-4915-b460-fe5e89416371/Barco-HDR-Lightbox-LSB-430-en-Spec-sheet.pdf).** The plugin uses its own model to estimate how much light a frame needs. A small reflection and a full-screen white end card can have the same peak brightness but make very different demands on a projector.

Use the graphs in Resolve to find demanding shots and try a trim before booking a grading suite. For a light-steering finish, review the final grade in a suite equipped with a light-steering projector. The estimates cannot predict exactly how that projector will render a shot.

You can also prepare **trailers, adverts and other pre-show content** for a DCI HDR presentation on a projector or an emissive display such as a direct-view LED screen. Use the target venue’s limits and check the result on the intended display.

We want to make HDR finishing accessible to more producers. When cinemas can programme an entire show in HDR, including the pre-show, they have a stronger reason to upgrade. Our goal is wider adoption of a common theatrical HDR standard across equipment brands.

![Light Budget scope with three time-aligned graphs in the Mac OpenFX test host](docs/images/scope.webp)

## Install

Quit Resolve and all plugin hosts. Use the [download and removal guide](docs/download.md) for checksums, scan paths and legacy installations.

- **Windows x64** — double-click the [MSI](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-Windows-x64.msi). Remove it in Installed apps. The Windows ZIP adds the manual, raw bundles and optional CMD launchers.
- **Apple silicon** — extract the [Mac ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-macOS-arm64.zip), double-click **D-Cine Installer.app** and continue in Apple’s Installer on the startup disk. Keep **Uninstall.command** for removal.
- **Linux x64** — extract the [Linux ZIP](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/D-Cine-0.8.4-Linux-x64.zip) and run `bash Install.sh`. Remove with the matching `bash Uninstall.sh` before upgrading.

Windows and Mac show **Install** on first use. When an existing version is detected, check both numbers and choose **Replace**, or **Install again** for the same version. **Exit** leaves the current installation untouched. The Mac installer preserves manual and modified files and reports conflicts. Check for old user-level copies. The Windows packages and embedded Mac package are unsigned. The Apple silicon app is ad hoc signed and unnotarised. Verify the [release checksums](https://github.com/jamiegau/d-cine-vst/releases/download/v0.8.4/SHA256SUMS) before installing.

Every ZIP includes **docs/intro.html** for offline use.

The included [48-nit LUT](lut/DCine-PQ-SDR-100-to-Cinema-48.cube) is for a verified SDR cinema path mapped to 100-nit white **already in PQ**. Apply it once upstream of the meter and only where that conversion is needed. Verify before and after with known material. Keep analysis overlays off the deliverable.

## Editor controls on Mac and Windows

The open window shows the running build even during playback and while reading Help. Look for the version you installed beside **D-CINE.NET** in either VST3 or below **Light Budget** in the scope. If the number differs or is missing, restart the host and check for duplicate copies in its scan folders.

In either VST3 the top-left switch enables or bypasses the effect. Drag a dial or its numeric field up or right to increase the value. Hold Shift for fine adjustment and double-click to restore the default. Each native panel includes **Help** and a clickable **D-CINE.NET** badge for the online suite guide. Light Budget also offers **Light Budget Help** from the OpenFX Inspector.

The stereo inputs, six outputs and loudness meter’s sample peak use the WA player scale from −60 to 0 dBFS. The green band ends at −18 dBFS. Yellow starts at −18 dBFS and red starts at −6 dBFS. A pink outline marks peaks at or above 0 dBFS. The band boundaries stay fixed as the bar moves. Long Term turns orange above the loudness target. In 0.8.4, the fast bars show the part above target in orange. The General and Voice estimate bars show percentages.

## Stereo Upmix

Route a stereo source to **L and R only**. Use a stereo input and 5.1 output where available. For hosts that require matching layouts, insert on a standard **5.1** track or bus with stereo routed exclusively to the first two inputs. Select standard order L, R, C, LFE, Ls, Rs. Avoid 5.1 Film order. Existing C, LFE, Ls and Rs are added to the derived channels before trim. Start with those four inputs silent.

| Profile | Starting point |
| --- | --- |
| Adverts | Centred voice-over. Keeps most deep bass and high treble in the fronts, with restrained surrounds. |
| Narrative | Dialogue and beds with a little more room. |
| Music | Preserves more of the stereo front image. |
| Wide | Stronger ambience for landscape, atmosphere and wide effects. |
| Full-band centre | Extracts common content across the spectrum with no added surrounds. |

### Presets and metering on Mac and Windows

New instances start on **Adverts**. Open **Preset** to recall a factory or personal mix. Use the arrows to step through presets. Recall sets the profile and the four dials and returns monitoring to Full mix. Clicking a profile tab alone keeps the dial settings. An asterisk marks changes to a preset. Hosts recall saved project settings independently of the preset files.

Choose **Save as** to store the current mix. Use 1–28 English letters, numbers, spaces, hyphens or underscores. Enter an existing user name to replace it after confirmation. **Delete** removes the selected user preset after confirmation and leaves the current sound unchanged. The five factory presets are protected. Monitor and bypass settings are excluded. Personal presets are in `~/Library/Application Support/D-Cine/Stereo Upmix/Presets` on Mac and `%APPDATA%\D-Cine\Stereo Upmix\Presets` on Windows.

The input pair shows L/R sample peaks before processing. **General** estimates the share of input energy extracted to centre, before trim and solo. **Voice est.** estimates the speech-like share of that same input energy using spectral variation, band distribution and upper-frequency cues. Centred instruments can register and voices can be missed. These indicators do not affect extraction. The six output meters show peaks after processing. Use **Help** to read the control guide in either editor.

Start at the default −6 dB output trim. Audition **Solo centre** and **Solo front L/R** to check voice placement and missing music. Reduce centre extraction if vocals or centred instruments move too far. Return to **Full mix** before export. The optional 80 Hz low-pass LFE send starts off, includes 10 dB attenuation and leaves the fronts full range. Check peaks and downstream loudness after upmixing. The output is unlimited.

The processor analyses overlapping, sine-windowed Fourier transforms. It estimates common sound from mid/side energy, relative channel balance and nearby frequency bins. Time smoothing limits rapid gain changes. The centre signal is subtracted from both fronts and multiplied by √2 in C. Before trim and with silent additional inputs, adding C at −3.01 dB to each corresponding front recovers the delayed source. A full downmix including the decorrelated surrounds can differ. Centred instruments can follow speech into C, and off-centre speech can remain in L/R. The algorithm has no isolated dialogue stem. Reported latency is 2,048 samples at 48 kHz, about 42.7 ms. Bypass retains the delay.

## Update checks and privacy

**Version 0.8.4 enables anonymous usage tracking and update checks by default.** Each plugin instance attempts one background HTTPS request to tools.d-cine.net when loaded. On Mac and Windows, hover over the small teal arrow beside the version to see **Upgrade available** and the new version. Use the [download page](docs/download.md) to install it. The plugin never downloads or installs software automatically.

The request contains the plugin and version, operating system and numeric OS version, plus a rough timeline length band if available. In Resolve the local scripting helper reads frame count and rate. The exact duration stays on the computer. No media, project names, filenames, account details or persistent IDs are sent.

The server records receipt time and estimates country and region from the connection. The service sees your IP address during the connection. It masks it to a network prefix (IPv4 /24 or IPv6 /48) before looking up location through ipwho.is on a cache miss. The plugin event table holds no IP address. Reports count loads and expire according to the administrator’s retention setting, initially 24 months.

**Offline suites** can disable both features before starting Resolve. Set the environment variable **DCINE_OFFLINE=1** for the host or put an empty file named **.dcine-offline** in the user’s home folder. Remove it to resume checks. Processing works without a network connection.

## Leq(m)

Version **0.8.4** adds **Instant**. The number and purple bar show the most recent complete 50 ms of weighted audio. Use it to spot cuts and brief sounds. **Momentary** covers 400 ms. The white tick on each bar marks the target. Only compare the full **Long Term** reading with the programme limit.

**Long Term** measures the entire programme since reset. **Short Term** defaults to 10 seconds with eight windows from 400 ms to 2 minutes. Each rolling window uses only the measured audio until it fills. Switching windows preserves the measurement. The 30-second graph shows Short Term and 400 ms Momentary, refreshed every 50 ms. Max holds the highest Momentary reading. Values are displayed to one decimal place. The [meter guide](docs/loudness.md) shows how each reading responds to silence.

Insert after all gain and processing. Choose mono, stereo, 5.1 or 7.1 with side and rear surrounds. Route only the programme. Exclude accessibility and sync tracks before the meter. Eight inputs are treated as 7.1.

- **Follow** pauses when stopped and accumulates across playback starts, seeks and loops. **New pass** resets on playback start or a backward jump. For delivery, turn off looping and reset before playback. Play the entire spot once, including silence. Verify the duration. If the host omits transport state, all processed blocks count.
- **Manual** accumulates until **Hold** or **Reset**. Changing LFE calibration clears the reading. Reset takes effect on the next audio block.
- The target defaults to 82 dB and is editable. Set the value required by your distributor. The difference is integrated Leq(m) minus the target. Sample peak is measured across inputs and does not estimate intersample peaks.

Each channel is M-weighted separately. Ungated energy is summed with front 85 dB, surround 82 dB and LFE 95 dB reference calibration. A −20 dBFS peak sine at 2 kHz on one front channel reads about 85 dB. Use LFE unity or exclusion only if your workflow requires it. The detector follows the [SMPTE RP 2054 frequency table](https://pub.smpte.org/pub/rp2054/rp2054-2010.pdf) and uses the [BS.468 transfer polynomial](https://en.wikipedia.org/wiki/ITU-R_468_noise_weighting) with 6.6 dB at 6.3 kHz. This is an electrical production check. Formal trailer certification requires an appropriate measurement facility.

## Light Budget

On the Resolve Edit page, place an Adjustment Clip above the picture and apply **D-Cine Light Budget** to it. Select the adjustment clip, then open **Inspector → Effects → Open FX**. On Mac and Windows click **Open Light Budget Scope**. This switches **Display** to **Pass through**, so the scope can measure without drawing into the image. Play or scrub in Resolve. The floating window starts at up to 1540 × 980 including its frame. Move it to another display or resize it. Linux retains the original Inspector and overlay views.

**Live** follows the host playhead in both directions when the host supplies an [OpenFX timeline clock](https://openfx.readthedocs.io/en/latest/Reference/suites/ofxTimeLineSuiteReference.html). Seek to recall a measurement or see a gap. A complete render updates just its own frame. **All** shows the reported timeline range when compatible, otherwise the observed range. **30 sec** and **5 sec** keep the playhead near the centre where possible. With **Link** on, click or drag a graph, click a maximum or use the arrows to move the Resolve playhead. Turn **Link** off to inspect history independently. Click **Live** to resume following. Linking uses the bundled Resolve scripting interpreter with local scripting access and a single normal-speed adjustment clip. See the [Light Budget walkthrough](docs/hdr-light-budget.md#5-measure-the-whole-advert). The graphs show peak pixel luminance, frame mean and the largest percentage of the active limits. Red marks above the plots flag excursions. Suggested trim is a conservative uniform exposure reduction for that frame. The amber map shows highlight demand, or mean luminance when the highlight limit is disabled. Red and blue mark tiles containing at least one pixel above peak or between zero and the black floor. These are risk indicators.

**TC** indicates the host clock. **Render** follows OpenFX requests and time notifications when the clock is unavailable. Cached frames can then leave the cursor still. **Review** is a local inspection mode. Labels use nominal non-drop OpenFX frame numbers. Check the offset against your timeline.

Closing and reopening the window retains readings while the same effect instance exists. History is held in memory, with up to 250,000 measured frames and maps for the 1,200 most recently measured distinct frames. Changing input, limits, frame rate or resolution starts a new history on the next completed frame. After a local grade, replay that shot to update its measurements. For final QC, clear history, disable caching, play the entire range at full resolution and verify both endpoints and the count. See the [illustrated timeline walkthrough](docs/hdr-light-budget.md).

Version 0.3.1 fixes an OpenFX instance creation failure in Resolve. If an older installation shows an empty Inspector, quit Resolve, replace the OpenFX bundle and restart Resolve. The Inspector and overlay were verified on an adjustment clip during playback in Resolve Studio 21.2 on Apple silicon.

The input selector describes the signal arriving at the effect. Loading a projector profile changes limits only. A Rec.709 SDR screen recording interpreted as PQ can show spurious peaks of 10,000 nits. For HDR checks, use a known HDR signal or a correctly transformed monitoring copy.

Use the OpenFX filter on an opaque, display-referred image after the intended output transform. A colour-managed timeline may apply its display transform after the node tree. Supply the matching transform explicitly or use a display-referred monitoring timeline. Feeding log, scene-linear or intermediate values to a PQ setting gives misleading readings. Input is full-range float RGBA. Linear modes use the editable nits represented by 1.0. Gamma 2.6 is scaled to 48 nits. XYZ PQ uses Y directly.

**Bypass for delivery** or choose **Pass through**. The analysis views draw into rendered pixels. The tool preserves alpha. It measures one complete frame at the host's current render resolution, including letterbox bars. Use full resolution to check small highlights.

| Starting values | Peak | Mean limit | Active black | Diffuse white | Extra highlight allowance |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lightsteering estimate | 300 | 48 | 0.001 | 33 | 15 |
| DCI HDR / LED | 299.64 | 299.64 | 0.005 | 100.1 | Disabled |
| SDR cinema | 48 | 48 | 0.024 | 48 | Disabled |
| Generic HDR | 108 | 108 | 0.005 | 48 | Disabled |

All entries are in cd/m² (nits). Select a profile to load the values, then edit any limit. Custom retains the current values. The panel shows **CUSTOM** after edits.

The default uses [Barco’s HDR4EU pre-series design figures, page 3](https://www.upf.edu/documents/25941390/219488406/HDR4EU_D5.1_First%2Bpre-series%2Bproduction_vsubm_20190628.pdf/e14eb0f7-23ee-4dcd-1b62-6373b22278bc#page=3). The plugin models frame demand as mean linear luminance and highlight demand as the frame mean of max(Y − diffuse white, 0). The alert trips if either budget or the brightest pixel exceeds its limit. A 300-nit patch filling 10% of an otherwise black frame uses 30 nits mean and 26.7 nits of highlight allowance. This example exceeds the estimated highlight budget even though the frame mean is below 48.

The model cannot predict a specific projector’s optical efficiency, steering geometry, local clipping or colour limits. Confirm final shots with the actual projector or [Barco’s mastering tools](https://www.barco.com/en/solutions/cinema/hdr-by-barco). The LED profile uses the [DCI HDR reference levels](https://docs.dcimovies.com/hdr-addendum/f18141e7bf5acfd5ecb90da80261fec3e762bcf7/) and [DCI test-plan precision](https://ctp.dcimovies.com/latest/ctp.html). It assumes full-frame peak capability. It cannot verify display compliance or gamut.

**Limits** shows above-peak pixels in red, nonzero values below active black in blue and invalid inputs in magenta. Invalid inputs include nonfinite samples, negative channels and PQ above 1. **False colour** also shows above-diffuse highlights in amber, midtones in green and deep shadows in dark grey. **Safe trim** is a conservative global exposure reduction for upper limits only. It may overcorrect highlights and push shadows below the floor. No correction is applied automatically.

## Build and verify

Use CMake 3.22+, Git, Ninja and a C++17 compiler. Packaging also requires Python 3.9+ and Node 18+ with npm. For Windows packaging use msitools 0.106 with wixl, msibuild, msiinfo and msiextract (on Mac run `brew install msitools`). The first configure fetches pinned Steinberg and OpenFX sources under `build/deps`. See [dependency notices](THIRD_PARTY_NOTICES.txt). For Windows use an x64 developer shell. For native Linux use x86-64. Substitute `Windows` or `Linux` for `mac` in the build path and omit Apple-specific switches.

```sh
cmake -G Ninja -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build/mac
ctest --test-dir build/mac --output-on-failure
scripts/validate-mac.sh
npm ci --ignore-scripts
python3 scripts/package.py mac
```

Bundles appear under `build/mac/plugins`. The optional `scripts/cross.sh` uses Zig 0.14.1 from PATH or the absolute executable path in ZIG to cross-build Windows x64 and Linux x64 (glibc 2.28). Run `python3 scripts/package.py` after all three builds to produce the archives and SHA-256 hashes under `dist`.

The Mac native scope test opens the built OpenFX bundle in a test host, moves the timeline clock without rendering and checks the visible cursor in all three plots. The headless timeline probe also tests frame replacement, seeks and reopening. The tests cover six sample rates, speaker calibration, ungated integration, separation and reconstruction, bypass, LFE, PQ, frame budgeting, render bands and overlay behaviour. On macOS a small native host loads the two actual VST3 bundles, processes test signals, checks the channel configurations and captures their editors. For an optional comparison with an existing WA checkout containing the six generated reference fixtures, run `python3 tests/compare_wa.py ~/git/wa-dcp-player`.

### Mac command-line demonstration

After installing the bundles, run the following from the repository root. The demo uses FFmpeg and FFprobe. With no media argument it uses tones. An optional stereo file runs the Adverts profile and measures its six-channel result.

```sh
./scripts/demo.command "/path/to/stereo-video.mp4"
```

This runs two local test hosts. The audio host loads the installed VST3s and reads the meter’s output parameter events. The OpenFX host renders the same 280-nit patch in both projection and LED profiles. Results go in `build/demo`, including panel captures and, for a stereo file, `audio/Upmix-5.1.wav` and `audio/Centre.wav`. A subsequent run replaces the demo outputs. Keep source material outside that directory. The WAVs use 48 kHz, 24-bit PCM. The upmix compensates plugin latency and keeps the decoded input length. The centre audition is a direct channel extract without gain changes.

If Node and the WA player are available, the demonstration also measures the same floating-point upmix through the player's WebAssembly implementation. Set `WA_DCP_PLAYER` to override the default checkout at `~/git/wa-dcp-player`. With its six reference files present, the script additionally compares the installed VST3 with the recorded WebAssembly and FFT measurements. The command-line hosts run independently of Resolve.

### Verification and limitations

On Apple M2 Max, both VST3s passed 47 Steinberg validator tests each. The maximum steady-state deviation from the tabulated M curve was 0.19 dB. The largest difference from the WA reference meter on its six test files was 0.0052 dB. The DSP and image checks passed AddressSanitizer and UndefinedBehaviorSanitizer. The native host verified stereo-to-5.1 and 5.1-to-5.1 output and sample-identical meter pass-through.

In 0.3.0 the Mac host exercised preset protection, saving, recall, replacement, deletion, dial dragging, fine adjustment, double-click reset and both Help views. A simulated hour of alternating 2 kHz tone levels produced 72,000 consecutive rolling measurements. Run `DCINE_LONG_TEST=1 build/mac/long_meter` to repeat it. The standard test suite runs a shorter version. The new editors have been tested in the native Mac test host. Linux continues to use generic host controls without the custom views.

The Resolve walkthrough uses Studio 21.2 on Apple silicon. Audio editor examples include native Mac test-host captures. An earlier Resolve build of the plugins had an intermittent UI hang during testing. Check your six-channel export by reimporting it. Windows and Linux binaries are cross-compiled. Native testing on those platforms, calibrated theatre playback and independent certification remain outstanding.

## Maintaining the guides and installers

Edit the five Markdown chapters and their screenshots under `docs/`. Run `npm ci --ignore-scripts`, then `npm run manual` to compile offline articles. Packaging adds these articles and images automatically. To refresh the website checkout, run `npm run manual -- /path/to/dcnServices/svelte_webapp`. This exports only the generated manual data and images. The site supplies navigation, layout and the sitemap. Keep release URLs and package versions in step when cutting a release.

Building the Mac installer requires Swift, AppKit, iconutil, codesign and pkgbuild on macOS. Run `python3 tests/mac_installer.py dist/D-Cine-{0.8.2,0.8.4}-macOS-arm64.zip` with the previous release available for upgrade testing. Run `python3 tests/archives.py` after packaging. It exercises the Mac and Linux scripts in temporary directories and compares the embedded MSI payload against the Windows ZIP using msitools. The Windows installer workflow runs on an isolated GitHub Windows runner. Supply the repository release asset ID and its SHA-256 to test the MSI against Windows Installer. Keep the upgrade GUID stable and bump the version for each release.

## Licence and support

D-Cine code, original documentation and the supplied LUT are available under the [MIT licence](LICENSE). Preserve [third-party notices](THIRD_PARTY_NOTICES.txt) when redistributing. Resolve interface imagery and third-party marks remain with their owners. D-Cine is independent of Blackmagic Design, Steinberg, Barco and DCI.

[Report a problem](https://github.com/jamiegau/d-cine-vst/issues) with the host version, OS, plugin build, channel layout or colour settings, and reproducible steps. Keep client media and confidential project data out of public issues.
