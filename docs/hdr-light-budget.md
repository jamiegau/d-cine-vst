# HDR Light Budget

Check an advert for HDR by Barco or a 300-nit LED screen. Confirm the HDR format and frame rate with the cinema first.

## 1. Create the project

Click **New Project**, then the gear at bottom right → **Master Settings**. Set **1998 × 1080** for 2K Flat or **2048 × 858** for 2K Scope. This example uses **24 fps**.

Open **Color Management** and use these settings.

| Setting | Choose |
| --- | --- |
| Color science | DaVinci YRGB Color Managed |
| Automatic color management | Off |
| Color processing mode | Custom |
| Timeline color space | Rec.2100 ST2084 |
| Timeline working luminance | HDR 1000 |
| Input DRT and Output DRT | None for both |
| Output color space | Rec.2100 ST2084 |
| Use 203 nits reference for Rec.2100 HDR | Off if shown |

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

![Open Help for the display modes and controls.](images/scope-help.webp)

</details>

## 6. Render and check the HDR DCP

1. Set Light Budget to **Pass through**. Keep the V1 LUT only if the correction belongs in the finished advert.
2. In Resolve Studio, open **Deliver → Custom Export → Single clip**. Under **Video**, select **DCP → Kakadu JPEG 2000 → 2K DCI Flat** or **2K DCI Scope** to match.
3. Untick **Use interop packaging** for SMPTE. Tick **HDR**. Under **Composition Settings**, name the advert and set **Content kind** to **Advertisement**.
4. Enable **Export Audio**. Set **Output Track 1** to [Bus 1 (5.1)](loudness.md). Choose the full advert and an empty folder. Click **Add to Render Queue → Render All**.

**Before delivery**, have the HDR picture and metadata checked. Test the DCP on the target cinema system. Check brightness, colour, all six channels and sync. Selecting a meter preset cannot guarantee playback.

<details>
<summary>What should the mastering facility verify?</summary>

- **[HDR by Barco](https://www.barco.com/en/solutions/cinema/hdr-by-barco)** — have the facility confirm the light budget, grade and required package on its approved system.
- **[DCI HDR LED](https://documents.dcimovies.com/HDR-Addendum/release/1.2.2/)** — check screen and server support, PQ-encoded XYZ picture and HDR signalling in both the composition playlist (CPL) and picture MXF files.

If the HDR control is unavailable or the test package fails validation, have the facility master the HDR DCP. See the [Resolve manual, Delivering DCP and IMF](https://documents.blackmagicdesign.com/UserManuals/DaVinciResolveReferenceManual.pdf#page=4139) for native export options.

</details>

[Set up Stereo Upmix](upmix.md) · [Measure the finished mix](loudness.md) · [Download the tools](download.md)
