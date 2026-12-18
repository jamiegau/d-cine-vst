# HDR Light Budget

Use the floating Light Budget scope to check an advert, trailer or pre-show reel for HDR projection or direct-view LED. This walkthrough starts with an SDR advert, checks its white level and finds an end card that asks for too much light.

**D-Cine gives an independent estimate. It does not replace the Barco HDR Lightbox LSB-430.** Use it to make initial trims before grading with a light-steering projector. Confirm the display limits, frame rate and delivery format with the cinema. Making HDR pre-show material easier to produce helps cinemas adopt a common theatrical HDR standard across brands.

The Resolve panels below are from Studio on Mac. The scope examples use version 0.8.4 on controlled PQ test frames. Click any picture to enlarge it. The floating scope is available on Mac and Windows.

## 1. Start a PQ project

Choose **New Project**. Click the gear at the bottom right and open **Master Settings**. Choose **1998 × 1080 DCI Flat** or **2048 × 858 DCI Scope**. This advert is Flat at **24 fps**. Agree on any frame rate conversion before editing.

![Set the picture size and frame rate before adding the first clip.](images/flat-project.webp)

Open **Color Management**. Select **DaVinci YRGB Color Managed** and turn off **Automatic color management**. Choose **Custom**.

| Control | Setting for this example |
| --- | --- |
| Input color space | Rec.709 Gamma 2.4 for this SDR advert |
| Timeline color space | Rec.2100 ST2084 |
| Timeline working luminance | HDR 1000 |
| Output color space | Rec.2100 ST2084 |
| Input DRT and Output DRT | None for both |
| Use 203 nits reference for Rec.2100 HDR | Off, if shown |

![Check both Rec.2100 ST2084 entries and both DRT settings before clicking Save.](images/pq-project.webp)

Click **Save**. HDR 1000 sets the working range. You will set the cinema limits separately in the plugin.

## 2. Put the picture on V1

On **Edit**, import the advert into the **Media Pool**. For a DCP, import the composition. Right-click the source, choose **Input Color Space** and match the mastering information.

| Source | What to check |
| --- | --- |
| SDR MP4 | Use Rec.709 Gamma 2.4 only if that matches the source. |
| Conventional 48-nit cinema DCP | Check DCI X'Y'Z' with DCI gamma. Verify the decoded white in step 4. |
| Existing HDR master | Match its transfer function and primaries. For Rec.2020 PQ use Rec.2100 ST2084. |

Choose **File → New Timeline**, leave **Use Project Settings** enabled and drag the picture onto **V1**. If an existing timeline behaves differently, right-click it in the Media Pool and check **Timelines → Timeline Settings** for overrides.

## 3. Put the meter above the grade

1. On **Edit**, open **Effects → Toolbox → Effects**. Drag **Adjustment Clip** to **V2**, above the picture. If you have titles or other video layers, put it above those too. Extend it from the first frame to the last.
2. Search **Open FX** for **D-Cine Light Budget**. Drag the effect onto the adjustment clip.

![Find D-Cine Light Budget under Open FX in the Effects library.](images/openfx.webp)

3. Select the adjustment clip. Open **Inspector → Effects → Open FX**. Set **Input (full range)** to **PQ / Rec.2020** for this timeline, even if the original file was SDR. Keep **Display → Pass through**.
4. Under **Load starting values**, select **Barco Lightsteering (estimate)** for the projection exercise or **DCI HDR / LED 299.6** for a 300-nit LED finish. Enter the actual limits supplied by the venue.
5. Click **Open Light Budget Scope**. The graphs open in their own window. Play a few frames to populate them.

![The scope and Help buttons sit above the profile, input and display menus. Pass through keeps the image clean.](images/inspector.webp)

## 4. Check white before using the LUT

Play a known reference white patch through the same conversion as your source. Read **Peak Luminance** on the top graph. A creative highlight or the brightest pixel in an arbitrary shot cannot establish how white was mapped.

- **White is already near 48 nits** or you have a correctly mapped HDR master. Skip the LUT.
- **White is near 100 nits and should be 48**. Apply the supplied correction once, as shown below.
- **Neither reading fits**. Check the input tag, timeline overrides, output transform and plugin input before grading.

![Before correction, a 100-nit white patch fills 10% of the picture. Peak reads 100.00 nits and Frame Average reads 10.00.](images/pq-100.webp)

1. Go to **Color → Clips**. Select the **V1 picture** and choose **Clip** mode in the node editor. Use node **01** on a fresh grade or add a dedicated serial node where the signal is already PQ.
2. Right-click the node. Choose **LUT → D-Cine → DCine-PQ-SDR-100-to-Cinema-48**.
3. Return to **Edit**. Click **Clear** on the scope, choose **LIVE** and replay the same frame. The LUT scales linear light to 48% and returns it to PQ. It affects the entire graded clip.

![After the bundled LUT, the same patch measures 48.00 nits peak and 4.80 nits average. Read the numbers because the graphs scale automatically.](images/pq-48.webp)

<details>
<summary>The D-Cine LUT folder is missing</summary>

Open **Project Settings → Color Management → Lookup Tables**. Click **Update Lists**. If needed, choose **Open LUT Folder** and check for **D-Cine/DCine-PQ-SDR-100-to-Cinema-48.cube** from the [installer](download.md).

![Update Lists refreshes Resolve’s LUT menus.](images/luts.webp)

</details>

## 5. Find shots that need a trim

Choose **All**, **Clear**, then **LIVE**. Play the whole advert at full resolution. Check the frame counts at the bottom. Extend the adjustment clip if you add more picture.

![A five-second test at 24 fps. The cursor lines up all three graphs and the footer confirms 120 frames analysed with none missing.](images/scope.webp)

| Reading | How to use it |
| --- | --- |
| Peak Luminance | Check the brightest pixel against the selected peak limit. |
| Frame Average | Check how much light the entire frame needs. A large white logo can dominate this reading. |
| Budget Used | The largest active percentage wins. The footer separates peak, average and highlights. Above 100% warrants review. |

**Example — a bright end card.** The white area now covers 60% of the frame. Its peak is only 100 nits, below the 300-nit projector setting. The average reaches 60 nits against a 48-nit limit. Highlights use 268% of the estimate, so the bottom graph goes red.

![The red section covers 25 frames. The light budget map shows the white area responsible. There are no pixels above the peak limit.](images/end-card.webp)

Click **Max** under Budget Used to review the worst frame. Try reducing the card background or the size of the bright area. **Trim** estimates a uniform exposure reduction in stops. You apply the grade yourself. Clear and replay after changes, then review on the intended display.

<details>
<summary>Scrubbing, missing frames and the scope controls</summary>

The scope remembers measurements by frame while open. Reverse playback follows earlier readings. Jumping moves the cursor. Recalculation replaces the reading at that frame. Select **30 sec** or **5 sec** to zoom. Click **LIVE** to resume following playback.

![A gap means these frames have no measurements. Here 24 frames are missing. Play through the gap to fill it.](images/timeline-gap.webp)

With **LINK** enabled on supported Resolve setups, clicking a measured frame also seeks Resolve. Turn it off to browse independently. The test host pictured here has no Resolve link. If frames stay blank, turn off render caching and proxies, clear the scope and play again. Check the full range before relying on the result.

![Use Help to review the controls, map colours and profile limits without leaving the scope.](images/scope-help.webp)

</details>

## 6. Render and check a test DCP

1. Confirm **Pass through** and the intended grade. Open **Deliver → Custom Export → Single clip** in Resolve Studio. Turn on **Export Video**.
2. Select **DCP → Kakadu JPEG 2000** and match the Flat or Scope resolution. Disable **Use interop packaging** for SMPTE and enable **HDR**. In **Composition Settings** enter the name, issuer and appropriate content kind, such as **ADV - Advertisement**.

![Video settings for this 2K Flat example. Check the HDR box and the PQ output settings.](images/dcp-hdr.webp)

3. On **Audio**, enable **Export Audio**. Choose **Linear PCM**, **48000 Hz**, **24 bit**, **Configuration → 5.1** and **Output Track 1 → Bus 1 (5.1)**. [Measure that bus](loudness.md) before export.

![Confirm both the 5.1 configuration and the source bus.](images/dcp-audio.webp)

4. Select the full range and an empty destination. Choose **Add to Render Queue → Render All**. Check for an AssetMap, CPL, packing list and MXF files. Reopen the result and verify white level, sync and all six channels.

**Before delivery**, have the facility validate the HDR picture, CPL and MXF signalling, sound labels and playback on the intended system. A meter preset cannot set DCP metadata. Our Resolve Studio 21.2 test wrote six channels with a Wild Track Format label, so verify the labels even when the export controls say 5.1.

For [HDR by Barco](https://www.barco.com/en/solutions/cinema/hdr-by-barco), confirm the final grade and packaging in the approved suite. For [DCI HDR](https://documents.dcimovies.com/HDR-Addendum/release/1.2.2/), confirm the server and display support the intended PQ XYZ package. If the HDR control is missing or validation fails, have the facility master the package.

[Set up Stereo Upmix](upmix.md) · [Measure the finished mix](loudness.md) · [Download the tools](download.md)
