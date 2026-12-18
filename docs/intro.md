# Intro and Install

A stereo advert arrives with a voice-over, music and a hard cut to a bright end card. Before you send it to a cinema, check where the voice plays, how loud the complete advert is and how much light that end card needs. These three open-source tools run inside DaVinci Resolve.

## Choose a starting point

| What you received | First step | What to check |
| --- | --- | --- |
| A stereo commercial | [Stereo Upmix to 5.1](upmix.md) | Put common dialogue in the centre, listen to the surrounds and check all six outputs. |
| A finished mix | [Loudness / Leq(m)](loudness.md) | Measure the exact programme once from head to tail, including intended silence. |
| A cinema master or a DCP for an HDR show | [HDR Light Budget](hdr-light-budget.md) | Verify white, then follow the playhead in either direction and revisit stored frame readings. |

The audio tools are **VST3** effects in Fairlight. Light Budget is an **OpenFX** video effect on Edit or Color. The tools do not create a DCP, set HDR package metadata, certify a mix or control a projector.

## Preparing an HDR pre-show

**Light Budget provides independent guidance. It does not replace the Barco HDR Lightbox LSB-430.** Use the graphs to spot shots that may exceed the available light and try initial trims in Resolve. For light-steering projection, check the final grade in a suite with a light-steering projector.

The [HDR walkthrough](hdr-light-budget.md) also covers trailers, adverts and other pre-show material for DCI HDR projectors and direct-view LED screens. We want more producers to be able to finish in HDR. A wider choice of content gives cinemas a reason to adopt a common theatrical HDR standard across brands.

## Update checks and privacy

**Version 0.8.4 enables anonymous usage tracking and update checks by default.** Each plugin instance attempts one background HTTPS request to tools.d-cine.net when loaded. On Mac and Windows, hover over the small teal arrow beside the version to see **Upgrade available** and the new version. Use the [download page](download.md) to install it. The plugin never downloads or installs software automatically.

The request contains the plugin and version, operating system and numeric OS version, plus a rough timeline length band if available. In Resolve the local scripting helper reads frame count and rate. The exact duration stays on the computer. No media, project names, filenames, account details or persistent IDs are sent.

The server records receipt time and estimates country and region from the connection. The service sees your IP address during the connection. It masks it to a network prefix (IPv4 /24 or IPv6 /48) before looking up location through ipwho.is on a cache miss. The plugin event table holds no IP address. Reports count loads and expire according to the administrator’s retention setting, initially 24 months.

**Offline suites** can disable both features before starting Resolve. Set the environment variable **DCINE_OFFLINE=1** for the host or put an empty file named **.dcine-offline** in the user’s home folder. Remove it to resume checks. Processing works without a network connection.

## Install the suite

1. Get the [Windows MSI, Mac installer ZIP or Linux ZIP](download.md) for your computer. The page lists architectures, checksums and native testing limits.
2. Close Resolve and other plugin hosts. If you downloaded a ZIP, extract the whole folder and keep it for removal.
3. On Apple silicon double-click **D-Cine Installer.app** and continue in Apple’s Installer. On Windows double-click the **.msi**. Both offer **Install** for a fresh setup, **Replace** for a different version and **Install again** for the same version. Choose **Exit** to leave the existing installation alone. On Linux run `bash Install.sh`. Installation is system-wide.
4. Reopen Resolve. In **Preferences → System → Audio Plugins**, check the VST search path and enable both D-Cine effects. Save and restart if asked.
5. On **Edit**, open **Effects → Open FX** and search for **D-Cine Light Budget**. In **Project Settings → Color Management → Lookup Tables**, click **Update Lists**. The supplied 48-nit LUT is available for a specific SDR conversion only.

![The D-Cine group in the Edit page Effects library under Open FX](images/openfx.webp)

## Check the version in Resolve

Open the plugin window on Mac or Windows. In both VST3s, the version number appears to the left of **D-CINE.NET**. In the floating scope it sits below **Light Budget**. Some walkthrough images show an earlier release. Check the number in your running plugin against the version you installed. If it is missing or different, follow [Verify the installation](download.md).

## Help inside Resolve

On Mac and Windows open **Help** in the top right of either audio plugin or the Light Budget scope. The guide explains the controls without leaving the plugin. Select **Close** to return. On the adjustment clip you can also open **Inspector → Effects → Open FX → Light Budget Help**.

Click the **D-CINE.NET** badge beside Help to open this introduction in your browser. Use the chapter menu for detailed steps. If the suite is offline, open **docs/intro.html** in the extracted ZIP.

## Make a working copy

For a single stereo MP4, use one 5.1 track for Upmix and Bus 1 for Leq(m). If you keep a separate stereo reference, mute it. Confirm the frame rate, picture size, exact start and end, audio channel order, loudness limit and display specification with the recipient.

![Resolve page bar with Edit selected. Color is the wheel and Fairlight is the musical note](images/pages.webp)

For a typical commercial, build and listen to the 5.1 mix first. Measure that mix next. Do the light check on a display-referred picture before export. Finally reopen the rendered file, verify the six channels and sound sync, and confirm the picture is free of analysis graphics. A good timeline reading cannot detect a stereo export preset or an extra output transform.

## About the project

[Source, issues and builds on GitHub](https://github.com/jamiegau/d-cine-vst) are available under the [MIT licence](https://github.com/jamiegau/d-cine-vst/blob/main/LICENSE). Keep the third-party notices with redistributions. This is an independent D-Cine project. Product names and host interface images belong to their respective owners.

The walkthroughs use Resolve Studio 21.2 on Apple silicon. Menu labels and available controls vary by build and platform. For a missing control or a different install location, see [Download and troubleshooting](download.md).
