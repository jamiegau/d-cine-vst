# Intro and Install

A stereo advert arrives with a voice-over, music and a hard cut to a bright end card. Before you send it to a cinema, check where the voice plays, how loud the complete advert is and how much light that end card needs. These three open-source tools run inside DaVinci Resolve.

## Choose a starting point

| What you received | First step | What to check |
| --- | --- | --- |
| A stereo commercial | [Stereo Upmix to 5.1](upmix.md) | Put common dialogue in the centre, listen to the surrounds and check all six outputs. |
| A finished mix | [Loudness / Leq(m)](loudness.md) | Measure the exact programme once from head to tail, including intended silence. |
| A cinema master or a DCP for an HDR show | [HDR Light Budget](hdr-light-budget.md) | Verify white, then follow the playhead in either direction and revisit stored frame readings. |

The audio tools are **VST3** effects in Fairlight. Light Budget is an **OpenFX** video effect on Edit or Color. The tools do not create a DCP, set HDR package metadata, certify a mix or control a projector.

## Install the suite

1. Get the [Windows MSI, Mac installer ZIP or Linux ZIP](download.md) for your computer. The page lists architectures, checksums and native testing limits.
2. Close Resolve and other plugin hosts. If you downloaded a ZIP, extract the whole folder and keep it for removal.
3. On Apple silicon double-click **D-Cine Installer.app** and continue in Apple’s Installer. On Windows double-click the **.msi**. Both offer **Install** for a fresh setup, **Replace** for a different version and **Install again** for the same version. Choose **Exit** to leave the existing installation alone. On Linux run `bash Install.sh`. Installation is system-wide.
4. Reopen Resolve. In **Preferences → System → Audio Plugins**, check the VST search path and enable both D-Cine effects. Save and restart if asked.
5. On **Edit**, open **Effects → Open FX** and search for **D-Cine Light Budget**. In **Project Settings → Color Management → Lookup Tables**, click **Update Lists**. The supplied 48-nit LUT is available for a specific SDR conversion only.

![The D-Cine group in the Edit page Effects library under Open FX](images/openfx.webp)

## Check the version in Resolve

Open the plugin window on Mac or Windows. In both VST3s, **v0.8.1** appears to the left of **D-CINE.NET**. In the floating scope it sits below **Light Budget**. The number identifies the code running in that window, even if you have since installed an update. If it is missing or different, follow [Verify the installation](download.md).

## Help inside Resolve

On Mac and Windows open **Help** in the top right of either audio plugin or the Light Budget scope. The guide explains the controls without leaving the plugin. Select **Close** to return. On the adjustment clip you can also open **Inspector → Effects → Open FX → Light Budget Help**.

Click the **D-CINE.NET** badge beside Help to open this introduction in your browser. Use the chapter menu for detailed steps. If the suite is offline, open **docs/intro.html** in the extracted ZIP.

## Make a working copy

Duplicate the timeline and name it for the destination, for example “30s Cinema 5.1 PQ check”. Keep the original stereo mix available but muted when you audition the upmix. Confirm the frame rate, picture size, exact start and end, audio channel order, loudness limit and display specification with the recipient.

![Resolve page bar with Edit selected. Color is the wheel and Fairlight is the musical note](images/pages.webp)

For a typical commercial, build and listen to the 5.1 mix first. Measure that mix next. Do the light check on a display-referred picture before export. Finally reopen the rendered file, verify the six channels and sound sync, and confirm the picture is free of analysis graphics. A good timeline reading cannot detect a stereo export preset or an extra output transform.

## About the project

[Source, issues and builds on GitHub](https://github.com/jamiegau/d-cine-vst) are available under the [MIT licence](https://github.com/jamiegau/d-cine-vst/blob/main/LICENSE). Keep the third-party notices with redistributions. This is an independent D-Cine project. Product names and host interface images belong to their respective owners.

The walkthroughs use Resolve Studio 21.2 on Apple silicon. Menu labels and available controls vary by build and platform. For a missing control or a different install location, see [Download and troubleshooting](download.md).
