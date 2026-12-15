# HDR Light Budget

Prepare trailers, adverts and other pre-show material for DCI HDR projection or an emissive screen such as a 300-nit direct-view LED display.

**D-Cine Light Budget uses its own estimate of the light a frame needs. It does not replace the Barco HDR Lightbox LSB-430.** Use it to find bright shots and try initial trims in Resolve. For a light-steering finish, review the grade in a suite with a light-steering projector.

Our aim is to make HDR finishing easier for producers. More HDR content gives cinemas a reason to adopt a common theatrical standard across brands. Confirm the display limits, HDR format and frame rate with the cinema before starting.

## 1. Create the project

Click **New Project**, then the gear at bottom right → **Master Settings**. Set **1998 × 1080** for 2K Flat or **2048 × 858** for 2K Scope. This example uses **24 fps**.

![Master Settings for a 2K Flat advert at 24 fps.](images/flat-project.webp)

Open **Color Management** and use these settings.

| Setting | Choose |
| --- | --- |
| Color science | DaVinci YRGB Color Managed |
| Automatic color management | Off |
| Color processing mode | Custom |
| Input color space | Rec.709 Gamma 2.4 for the example MP4. Check each source in step 2. |
| Timeline color space | Rec.2100 ST2084 |
| Timeline working luminance | HDR 1000 |
| Input DRT and Output DRT | None for both |
| Output color space | Rec.2100 ST2084 |
| Use 203 nits reference for Rec.2100 HDR | Off if shown |

![Resolve 21.2 with a Rec.709 source, a PQ timeline and PQ output.](images/pq-project.webp)

Click **Save**. HDR 1000 sets the working range. You choose the cinema’s light limits in step 5.

**25 fps source?** Agree on a conversion before editing. [DCI HDR](https://documents.dcimovies.com/HDR-Addendum/release/1.2.2/) excludes 25 fps. Recheck duration and sync.

<details>
<summary>My timeline ignores the project settings</summary>

Right-click the timeline in the Media Pool and open **Timelines → Timeline Settings**. For this new project, use **Use Project Settings**. If a timeline needs custom settings, match its Color settings to the table above.

![This warning means the timeline has its own settings.](images/override.webp)

![Example of an override. The Rec.709 values shown here are inactive. Use the PQ settings in step 1.](images/project-color.webp)

</details>

## 2. Import the advert

On **Edit**, import the file or DCP composition into the **Media Pool**. Right-click it and check **Input Color Space** against the master.

| Source | Typical input |
| --- | --- |
| SDR Rec.709 MP4 | Rec.709 Gamma 2.4 if mastered that way |
| Conventional 48-nit SDR DCP | DCI X'Y'Z' with DCI gamma |
| HDR master | Its actual primaries and transfer function, for example Rec.2100 ST2084 for Rec.2020 PQ |

Choose **File → New Timeline**, keep **Use Project Settings** on and drag the advert onto **V1**.

## 3. Decide whether you need the 48-nit LUT

Rec.709 and SDR DCP white can land at **100 nits** in this PQ timeline. Check a known white patch. If unsure, add the meter in step 5 first.

- **White reads about 100 nits** and should be 48? Apply the LUT once.
- **White already reads about 48 nits**, or the source is native HDR? Skip the LUT.

The LUT scales the whole image. Highlights can still exceed 48 nits.

## 4. Apply the LUT if needed

1. Go to **Color → Clips**, select the **V1 picture clip** and choose **Clip** mode in the node editor.
2. Click node **01** on a fresh grade. Right-click it → **LUT → D-Cine → DCine-PQ-SDR-100-to-Cinema-48**.
3. Return to **Edit**. Recheck the same frame. White should now be near **48 nits**.

![Before the LUT, the reference frame peaked at 100.2 nits.](images/before.webp)

![After the LUT, the same frame peaked at 48.1 nits.](images/after.webp)

<details>
<summary>D-Cine is missing from the LUT menu</summary>

Open **Project Settings → Color Management → Lookup Tables** and click **Update Lists**. If needed, click **Open LUT Folder** and check for **D-Cine/DCine-PQ-SDR-100-to-Cinema-48.cube**. The [installer](download.md) includes the file.

![Update Lists and Open LUT Folder are below the LUT selectors.](images/luts.webp)

</details>

## 5. Measure the whole advert

1. On **Edit → Effects → Toolbox → Effects**, drag **Adjustment Clip** to **V2**. Extend it over the entire advert, above all picture and titles.
2. Search **Open FX** for **D-Cine Light Budget**. Drag it onto the adjustment clip.
3. Select it. In **Inspector → Effects → Open FX**, set **Input (full range) → PQ / Rec.2020**.
4. Under **Load starting values**, choose **Barco Lightsteering (estimate)** or **DCI HDR / LED 299.6**. Enter venue limits if supplied.
5. Click **Open Light Budget Scope**, then **Clear**. Select **Live** and **All**, and play the entire advert.

![The adjustment clip covers the full programme on V2. Extend it if you add more picture.](images/adjustment.webp)

![Choose the display profile and input here, then open the scope.](images/inspector.webp)

**Budget used over 100%?** Click **Max** to find the worst frame. Check bright highlights and large white areas, adjust the grade and replay. Check for missing frames.

![The three graphs share one timeline. Check the frame counts at the bottom.](images/scope.webp)

<details>
<summary>Review a frame or fill a gap in the graph</summary>

Turn **LINK** off to browse measured frames independently. With supported local scripting, turn it on to move Resolve too. Click **Live** to follow playback again. Cached frames may skip measurement. For a final pass, disable render caching and proxies, clear the scope and play through at full resolution.

![A measured frame shows values on all three graphs.](images/timeline-late.webp)

![A blank section still needs to be played.](images/timeline-gap.webp)

![Click an earlier point to recall its reading.](images/timeline-early.webp)

![This earlier DCP check measured 721 frames with none missing or over limit.](images/resolve-721.webp)

![Help explains when to use the estimates, where to check the final grade and how to use each control.](images/scope-help.webp)

</details>

## 6. Render and check the HDR DCP

1. Set Light Budget to **Pass through**. Keep the V1 LUT only if the correction belongs in the finished advert.
2. In Resolve Studio, open **Deliver → Custom Export → Single clip**. Under **Video**, select **DCP → Kakadu JPEG 2000 → 2K DCI Flat** or **2K DCI Scope** to match.
3. Untick **Use interop packaging** for SMPTE. Tick **HDR**. Under **Composition Settings**, enter the composition name and issuer. Set **Content kind → ADV - Advertisement**.
4. On **Audio**, enable **Export Audio**. Select **Linear PCM**, **48000 Hz**, **24 bit**, **Configuration → 5.1** and **Output Track 1 → [Bus 1 (5.1)](loudness.md)**.
5. Choose the whole advert and an empty folder. Click **Add to Render Queue → Render All**. Check for a DCP folder with an AssetMap, CPL, packing list and MXF files.

![Video settings for a 2K Flat test. Export Video and HDR are on. Interop is off.](images/dcp-hdr.webp)

![Audio settings. Check both Configuration and Output Track 1.](images/dcp-audio.webp)

**Before delivery**, have the HDR picture and metadata checked. Test the DCP on the target cinema system. Check brightness, colour, all six channels and sync. Selecting a meter preset cannot guarantee playback.

<details>
<summary>Export checks and troubleshooting</summary>

**Only a MOV appeared?** In our test, switching from audio-only export left the first job without picture. Toggle **Export Video** off and back on, recheck the DCP settings and add a fresh job.

**Check the sound labels.** Resolve Studio 21.2 exported six channels but wrote **Wild Track Format** in our CPL despite the 5.1 selection. Verify channel order and the distributor’s metadata requirements before delivery. Our four-second test measured **68.9 dB Leq(m)** both on Bus 1 and in the decoded DCP.

**Check the picture.** In a Rec.709 MP4 test, white decoded from the HDR DCP measured 98.4 nits without the LUT and 47.0 nits with it. These readings are specific to that test. The 48.1-nit example above used a different source.

- **[HDR by Barco](https://www.barco.com/en/solutions/cinema/hdr-by-barco)** — have the facility confirm the light budget, grade and required package on its approved system.
- **[DCI HDR LED](https://documents.dcimovies.com/HDR-Addendum/release/1.2.2/)** — check screen and server support, PQ-encoded XYZ picture and HDR signalling in both the composition playlist (CPL) and picture MXF files.

If the HDR control is unavailable or the test package fails validation, have the facility master the HDR DCP. See the [Resolve manual, Delivering DCP and IMF](https://documents.blackmagicdesign.com/UserManuals/DaVinciResolveReferenceManual.pdf#page=4139) for native export options.

</details>

[Set up Stereo Upmix](upmix.md) · [Measure the finished mix](loudness.md) · [Download the tools](download.md)
