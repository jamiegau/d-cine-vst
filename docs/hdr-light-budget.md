# HDR Light Budget

A small reflection and a full-screen white price card can have the same peak. The price card needs much more light. D-Cine Light Budget shows the brightest pixel, the average across the frame and which limit is closest over time. Use it to find the shots to review on the target display.

![Light Budget in the Mac OpenFX test host after a complete 120-frame pass. The top trace is peak, the middle is frame average and the bottom is budget used](images/scope.webp)

This walkthrough follows a conventional 48-nit SDR cinema advert into a PQ monitoring timeline. It also covers already-mastered PQ material and a direct-view LED check. The projection model is an independent estimate. Confirm the final grade on the intended display using the facility’s approved tools.

## 1. Decide what the pixels mean

Find out how the source was mastered before changing any settings. Gamut describes colours. The transfer function and the reference level determine how code values become light. Choosing P3 alone does not establish a 48-nit ceiling.

| Source at the effect | Action |
| --- | --- |
| SDR cinema XYZ DCP decoded by Resolve and mapped to 100-nit white in Rec.2100 PQ | Follow the worked example. Verify a known reference before applying the supplied LUT once. |
| Correctly mapped absolute PQ, including an SDR advert already placed at 48 nits in an HDR master | Leave the 48-nit LUT off. Select the encoding of the pixels reaching OpenFX. |
| A true HDR DCP | Verify the decoder and input metadata. XYZ PQ, Rec.2020 PQ and P3-D65 PQ need different interpretation. Never assume an untagged package is HDR. |
| Log, camera raw or a grading intermediate | Create a display-referred monitoring copy with the intended transform upstream of the meter. A display transform after the plugin cannot fix its readings. |

One nit is one cd/m². A traditional cinema white reference near 48 nits is not a hard maximum for every encoded pixel. Check a known white patch or the decoded source Y. A random frame that peaks at 100 nits does not by itself justify rescaling.

## 2. Install and find the LUT

The [installer](download.md) supplies **DCine-PQ-SDR-100-to-Cinema-48.cube**. Check that Resolve can see it before building the timeline.

1. Open **File → Project Settings** or click the lower-right gear. Choose **Color Management** in the left column.
2. Scroll to **Lookup Tables**. Click **Open LUT Folder**. Look for **D-Cine** and the cube file. If your facility uses another folder, copy the file from the ZIP’s **lut** directory into **D-Cine** under the folder Resolve opened.
3. Return to Resolve and click **Update Lists**. Expand **D-Cine** in the Color page LUT browser. Restart Resolve if the list is stale.
4. Leave the project input, output, monitor and viewer LUT selectors unchanged. Applying this conversion globally could alter unrelated HDR clips or just the display.

![Project Settings, Color Management, Lookup Tables. Update Lists and Open LUT Folder are near the bottom](images/luts.webp)

## 3. Create a monitoring timeline

Use a new timeline or duplicate an existing one. In the Media Pool choose **Create New Timeline**. Untick **Use Project Settings** when you need independent settings. For an existing timeline right-click its timeline item in the Media Pool and open **Timelines → Timeline Settings**. Right-clicking a video clip on the track opens a different menu.

On **Format**, match the source resolution and frame rate. The example is 2K Flat, **1998 × 1080**, square pixels, **24 fps**. Choose the frame rate before adding media. Check scaling and cropping. Black bars are part of the measured frame. Removing them changes the average even if the peak stays the same.

![The project settings warning that the loaded timeline overrides the project. Edit Timeline Settings instead](images/override.webp)

If Resolve displays this warning, changing project defaults alone will not change the open timeline. Open the timeline’s **Color** tab. If you deliberately use project-wide settings instead, work in **Project Settings → Color Management** and confirm the timeline inherits them.

![Project Color Management in the test project. The warning above the Color science selector means the Rec.709 project values shown here are overridden](images/project-color.webp)

In this real example **Project Settings** says DaVinci YRGB and Rec.709 (Scene), yet the active timeline uses PQ. Read the warning above Color science before copying any settings. The next table gives the working timeline values.

## 4. Set up Resolve Color Management

Select **DaVinci YRGB Color Managed**. Clear **Automatic color management**, then select **Custom** in Color processing mode to expose the transform controls. Use combined colour space and gamma selectors for this example. These are the settings read back from the Resolve 21.2 test timeline.

| Control | Worked setting | Reason |
| --- | --- | --- |
| Color science | DaVinci YRGB Color Managed | Makes the input conversion explicit. |
| Automatic color management | Off | Allows the custom setup. |
| Timeline color space | Rec.2100 ST2084 | Presents PQ with Rec.2020 primaries to the analysis path. |
| Timeline working luminance | HDR 1000 | Matches the test setup. This is working headroom, not a projector specification. |
| Input DRT | None | Avoids additional tone mapping on input. |
| Output DRT | None | Avoids another rendering transform. |
| Output color space | Rec.2100 ST2084 | Keeps the monitoring output in the same encoding. |
| Use 203 nits reference for Rec.2100 HDR | Off, if shown | The supplied LUT assumes the 100-nit mapping. |
| Additional tone or gamut mapping | None for this check | Keep the test path simple and check the actual render. |

Click **Create** or **OK**, then reopen the same timeline’s settings to confirm. A 48-nit working-luminance setting alone did not correct the SDR reference in this test. See the [Resolve manual on SDR reference white](https://documents.blackmagicdesign.com/UserManuals/DaVinciResolveReferenceManual.pdf#page=238) for the 203-nit option.

### Optional check inside Resolve Studio

If the project and timeline disagree, open **Workspace → Console** and select **Py3** if available. With the timeline open, enter these lines one at a time. They read settings without changing the project.

```python
t = resolve.GetProjectManager().GetCurrentProject().GetCurrentTimeline()
print(t.GetSetting("colorScienceMode"))
print(t.GetSetting("colorSpaceTimeline"), t.GetSetting("colorSpaceOutput"))
print(t.GetSetting("timelineWorkingLuminance"), t.GetSetting("use203NitsReference"))
print(t.GetSetting("inputDRT"), t.GetSetting("outputDRT"))
```

The example returned `davinciYRGBColorManagedv2`, then `Rec.2100 ST2084` twice, `1000 0` and `None None`. The zero means that the 203-nit reference is off. These values confirm the active timeline settings. They cannot confirm what the source represents. The next steps check that against a real frame.

## 5. Assign the input and build the two layers

Import the unencrypted DCP as a composition from Media Storage and put its picture on **V1**. Confirm the correct CPL, edit rate, framing and duration. If picture is offline or locked, solve the decode or key issue first. Use a known master with documented provenance for checks.

In the Media Pool right-click the **source** and inspect **Input Color Space**. For the conventional SDR DCP in this example, Resolve reported **DCI X'Y'Z'** with **DCI** gamma and **Auto** data levels. With split controls check both input space and gamma. Assign them only when the source calls for them. Do not label XYZ as Rec.709 or PQ just to move the reading. Check for other clip, group, timeline or output transforms.

On **Edit**, open **Effects → Toolbox → Effects** and drag **Adjustment Clip** onto **V2**. Align its head and tail exactly with the picture to be checked. Keep all material you want included below that layer. A title on V3 will be outside this check.

![The adjustment clip on V2 begins at the first frame and spans the review range](images/adjustment.webp)

**Adding more footage later** — Drag the right edge of the existing V2 adjustment clip to the end of the new picture. Resolve only sends frames to the effect where that clip overlaps the picture. Reusing the same clip keeps the measurements in one scope. If you use Play In to Out, update or clear the old marks as well. Open the scope, select **Live** and **All**, then play through the extension. The graph grows as Resolve renders the new frames. Check **missing** after the pass.

Search **Open FX** for **D-Cine Light Budget**. Drag the effect onto the **V2 Adjustment Clip**. Selecting the name in the library does not apply it.

![The D-Cine Light Budget effect under the Open FX heading on Edit](images/openfx.webp)

Select the adjustment clip. Open **Inspector → Effects → Open FX**. Expand the effect and check the enable switch. Set **Input (full range) → PQ / Rec.2020**. Choose **Barco Lightsteering (estimate)** under Load starting values. For an on-picture check select **Budget panel**. The screenshot shows **Pass through** for the clean floating-scope workflow.

![Resolve Open FX Inspector showing Open Light Budget Scope, Light Budget Help and the six editable values](images/inspector.webp)

**Light Budget Help** in the Inspector opens the quick guide directly. It preserves your selected Display mode. Look just below **Open Light Budget Scope**.

## 6. Measure before correcting

Park on a frame containing a known neutral highlight. Record timecode, Peak nits and Mean nits. In this trimmed 24 fps test the comparison frame is **01:00:18:09**. Independent decoding of frame 441 gave approximately **48.03 nits** peak Y and **0.55 nits** mean. Resolve’s PQ monitoring path initially showed **100.2** and **1.2**.

![Before correction, the Resolve Budget panel shows 100.2 nits peak and 1.2 nits mean](images/before.webp)

This establishes the scale error for this path. The panel can say **Within limits** because the projector profile allows a 300-nit peak. That message says nothing about whether the source was mapped as intended.

## 7. Apply the 48-nit LUT to V1

1. Keep the playhead on that same frame. Open **Color**. Show **Clips** and the node editor. Select the **V1 picture clip** in the clip strip. Confirm you are in **Clip** mode, with the actual source selected. On a layered timeline the adjustment clip may initially be selected.
2. On an otherwise ungraded check copy, left-click node **01** so its border is highlighted. For an existing grade add a dedicated serial node at the point where the signal is already PQ and still represents SDR white at 100 nits. Label it **SDR white 100 to 48**.
3. Open **LUTs**, expand **D-Cine**, then **right-click** **DCine-PQ-SDR-100-to-Cinema-48**. Choose **Apply LUT to Current Node**. Alternatively right-click the selected node and choose **LUT → D-Cine → DCine-PQ-SDR-100-to-Cinema-48**. Use one method once.
4. Confirm the LUT indicator on that node. Return to Edit, select V2 and read the same frame. If using the floating scope, click **Clear** and request a fresh render. Toggle just the V1 correction node off and on to prove the change.
5. Repeat only for other SDR clips with the same verified mapping. Leave absolute PQ clips alone.

![After correction on V1, the same Resolve test shows 48.1 nits peak and 0.6 nits mean](images/after.webp)

**Why V1 matters.** In this setup the V2 OpenFX measurement happens before the V2 adjustment clip’s Color nodes. A LUT placed there can change the viewer while the meter still reports 100 nits. The measured order should be **source → Resolve input transform → V1 PQ correction → V2 Light Budget → output**.

The 4,096-entry 1D LUT decodes each PQ RGB component to linear light, multiplies it by **0.48**, then encodes PQ again. It does not multiply the encoded signal by 0.48 or clamp peaks to 48. A 50-nit patch becomes 24 nits. A correctly mapped 48-nit patch would fall to 23.04 nits if corrected twice. A 203-nit white would land near 97.4 nits. Fix that setting upstream.

## 8. Use the floating scope

On Mac and Windows click **Open Light Budget Scope** in the Inspector. The window opens separately and changes Display to **Pass through**. Move it to another display or resize it. Keep it open while Resolve renders. Linux uses the panel and overlays instead.

![Detail from an earlier Resolve DCP check. The footer shows 721 frames analysed, zero missing and zero over limit.](images/resolve-721.webp)

### Follow the timeline

Leave **Live** highlighted. Time runs from left to right. Forward playback moves the white line right. Reverse playback moves it left. A jump relocates the line directly to that time on all three plots. The graph keeps its measurements on both sides of the cursor. Each timecode has one reading. The count is the number of distinct frames measured.

- **All** fits the host’s reported timeline range when available and consistent with the measured frames. Otherwise it fits the observed range, expanding as you visit new times.
- **30 sec** and **5 sec** show detail around the cursor. The visible interval moves with you and stops scrolling at the ends where possible.
- **TC** means the plugin is reading the [OpenFX timeline clock](https://openfx.readthedocs.io/en/latest/Reference/suites/ofxTimeLineSuiteReference.html). A cached frame can recall its stored reading without a new render. **Render** means the host clock is unavailable. The cursor then follows completed renders or host time notifications. It holds the last completed reading while the next frame is being measured. The OpenFX clock may have an offset from the Edit timeline. A cached seek with neither event cannot move it.
- **Link** controls the other direction. With **Link** highlighted, click any trace or drag across it to move Resolve to the selected frame. Click a **Max** box to inspect the brightest or most demanding frame. The arrows step between measured frames. During a fast drag the scope sends fewer requests and keeps the latest position.
- Turn **Link** off for independent **Review**. Moving the graph cursor then leaves Resolve parked. **Live** resumes following the timeline. Switching **Link** back on takes effect on the next graph selection.

### Open the quick guide

The version appears below the **Light Budget** title at the top left of the floating window on Mac and Windows. Look for **v0.8.1** in this release. The number remains visible with Help open.

Click **Help** in the top right of the scope, even before the first frame arrives. The dialog covers graph navigation, the three maps, threshold settings and display modes. **Close** or **Esc** returns to the graphs. Measurements continue while you read. The **D-CINE.NET** badge opens the suite’s [introductory page](intro.md) in your browser.

![Light Budget Help with graph controls on the left and the Inspector settings and risk maps on the right](images/scope-help.webp)

### When the playhead stays put

Check that **Link** is highlighted. Earlier versions only support independent review. The linked build uses Resolve’s bundled `fuscript` interpreter and local scripting access. It runs on explicit graph navigation and needs no additional Python install. In Resolve Studio, check the external scripting setting under **Preferences → System → General** and select **Local** if available. Keep the timeline containing the active adjustment clip open. Finish any export before seeking. If the interpreter is unavailable the button may be absent. A failed request leaves the graph in **Review**.

This workflow was checked in Resolve Studio 21 on Mac with a single, normal-speed Light Budget adjustment clip above the programme. The scope uses the clip’s source offset to translate OpenFX frames to the active timeline. Avoid multiple overlapping Light Budget instances or retimed adjustment clips. Use Resolve’s own playhead for those cases.

### Check peaks that change when you scrub

Compare the same timecode twice. After playing the shot, turn **Link** off and click the graph to **Review** the stored peak and frame average. Return to **Live**, then park Resolve on that frame. A much higher peak with an almost unchanged average can come from resizing fine, bright details. Check the resize filter before changing the grade or applying another LUT.

1. Select the **V1 picture clip** on the Edit page. In **Inspector → Video → Retime and Scaling**, note the current **Resize Filter**.
2. Try **Bilinear** on that clip. Leave the LUT and the projector limits unchanged. Scrub the shot again and compare the same frames.
3. Bilinear can soften detail. For a source check, use a timeline matching the source resolution if possible. For delivery QC, measure the actual output at its delivered size with the intended scaling. If you change filters, **Clear** the scope and replay the full range to remove old readings.

In a Resolve test scaling a 1998 × 1080 DCP to 1920 × 1080, the same parked frame measured 155.83 nits with **Sharper** and 48.08 with **Bilinear**. Its frame average changed from 6.11 to 6.07 nits. These values describe one shot. The scope measures the pixels it receives, including real peaks above reference white.

### Try a backwards jump

These three captures show the actual Mac scope in an OpenFX test host. In a five-second test at 24 fps, 96 frames were analysed and 24 were deliberately skipped. The host changed its playhead three times without requesting any new pixels.

1. Start at **01:00:03:18**. The scope recalls the stored peak of 147.26 nits. Frames earlier and later remain visible.

![Cursor in the second measured section at 01:00:03:18. The footer reports 96 measured frames](images/timeline-late.webp)

2. Jump backwards to **01:00:02:12**. The line lands in the empty second. Dashes and **Frame not analysed** mean no measurement is available. A blank is different from measured black. The graph never fills a gap with made-up values.

![Cursor in an unmeasured gap at 01:00:02:12. All three readouts are blank](images/timeline-gap.webp)

3. Move back to **01:00:00:21**. The first section returns a stored 162.91-nit peak. The later section still contains its original measurements.

![The earlier frame recalled at 01:00:00:21. Both sections are intact](images/timeline-early.webp)

### Recalculate just one shot

Change a shot on V1, leave the same V2 scope open and replay the affected range. A new full frame replaces just that timecode, including the maps. Maxima and the number of frames over limit are recalculated from the current readings. Moving the scope cursor in independent Review leaves measurements unchanged. A linked seek can request a new frame from Resolve. On a cache hit the old reading can remain until Resolve actually renders that frame again. If needed, disable render caching for the review pass.

Resolve may render ahead or out of order. Each of those renders updates its own timecode. With **TC** active the cursor stays with the playhead. The scope cannot distinguish a deliberate playback render from a host background render.

### Read and retain the results

- **Peak luminance** is the brightest pixel. **Frame average** is linear luminance averaged across the frame. **Budget used** is the largest of the active peak, average and highlight percentages. Red marks identify excursions.
- **Light budget map** shows where highlight demand occurs, or average light when that allowance is disabled. **Clipping risk** and **Shadow crush risk** flag tiles with a pixel above the peak or between zero and the active black floor. Inspect the full-resolution image before adjusting a grade.
- **Clear** discards all readings and ignores results from frames already in progress. Use it for a fresh pass after a timeline edit, global grade or LUT change. If a shot moves, the old values stay at the old timecodes until refreshed.
- Closing the scope stops capture. Reopen **the same effect instance** to resume with its stored history. History lives in memory. Removing the effect, host recreation of the instance or reopening a project can discard it. It is not embedded in the project file.
- Changing the input interpretation, limits, frame rate or resolution starts a new history on the next complete render. Up to 250,000 frame readings are retained. Maps cover up to 1,200 recently measured distinct frames. If the map has expired, **Replay to refresh maps** appears alongside the retained numbers.

The 721-frame Resolve example at the start of this section reached a maximum peak of **49.40 nits** and a maximum frame average of **19.54 nits**. Those maxima can occur on different frames. At the indicated point, 19.54 divided by the 48-nit mean allowance is **40.7%**. A small excursion above the nominal SDR white can be real. Look at source Y, scaling and colour conversion before deciding to trim it.

## 9. Compare projection and LED

Load a profile first and then edit the numerical limits for your venue. **Custom** retains current values. All luminance entries are in nits. A zero highlight allowance disables that test.

| Starting values | Peak | Mean | Black | Diffuse white | Highlight allowance |
| --- | ---: | ---: | ---: | ---: | ---: |
| Barco Lightsteering estimate | 300 | 48 | 0.001 | 33 | 15 |
| DCI HDR / LED | 299.64 | 299.64 | 0.005 | 100.1 | Off |
| SDR cinema | 48 | 48 | 0.024 | 48 | Off |
| HDR 108 | 108 | 108 | 0.005 | 48 | Off |

For projection the estimate uses [published Barco pre-series design figures, page 3](https://www.upf.edu/documents/25941390/219488406/HDR4EU_D5.1_First%2Bpre-series%2Bproduction_vsubm_20190628.pdf/e14eb0f7-23ee-4dcd-1b62-6373b22278bc#page=3). For each pixel it counts the excess above diffuse white and averages that excess over the whole frame. A 300-nit logo covering 10% of a black screen uses 30 nits mean but 26.7 nits of highlight allowance. That is **178%** of the 15-nit estimate. Try reducing the logo intensity or its area, then recheck. The model cannot predict steering geometry, optical efficiency or local colour limits. Confirm on the [target Barco system](https://www.barco.com/en/solutions/cinema/hdr-by-barco).

For a 300-nit-class direct-view check choose **DCI HDR / LED 299.6**. Keep the input setting tied to the actual signal. Review bright graphics, large white areas and near-black gradients. This profile assumes full-frame peak capability. Enter a lower mean if the screen operator specifies one. The [DCI HDR addendum](https://documents.dcimovies.com/HDR-Addendum/release/1.2.2/) and [test plan](https://ctp.dcimovies.com/latest/ctp.html) describe reference performance. The plugin cannot certify the display, signal gamut or DCP metadata.

## 10. Diagnose and deliver

**Input** describes the pixels at the effect. PQ / XYZ decodes Y directly. PQ / P3-D65 and PQ / Rec.2020 use different RGB coefficients. For Linear modes set **Linear 1.0** to the actual nits represented by unity. Gamma 2.6 / P3-D65 treats unity as 48 nits. Use an opaque composite. **Use Alpha** is a Resolve host control.

| Symptom | Check first |
| --- | --- |
| Cursor stays put while playing | Click **Live** to exit Review. If the label says Render, disable caching and play the affected section. Check that the adjustment clip covers it. |
| An old value remains after grading | Replay that shot at full resolution with a fresh render. Clear and remeasure the full timeline for final QC. |
| No numbers on screen | Pass through is clean by design. Open the scope or select Budget panel. Check V2 coverage and effect enable. |
| Empty Inspector | Select the applied clip, open Effects → Open FX and expand the effect. Remove obsolete installations and restart Resolve. |
| Still near 100 after the LUT | Verify V1 selection, Clip mode, the enabled node, the 203-nit option and the active timeline override. Clear cached renders. |
| Near 23 instead of 48 | Look for a second conversion or already-correct absolute PQ. |
| Peaks approaching 10,000 | Check for SDR, log or intermediate values being interpreted as full-range PQ. |
| Different after export | Check output transform, data levels, scaling and LUT placement. Reimport into a clean review path and measure again. |

**Limits** marks over-peak pixels red, nonzero sub-floor pixels blue and invalid input magenta. Invalid inputs include negative or nonfinite values and PQ above unity. **False colour** adds amber above diffuse white, green midtones and dark grey shadows. **Safe trim** suggests a global exposure reduction for upper limits. It does not change the image. A local grade may preserve shadows better.

For the final pass disable render caching and proxies, set full resolution, clear history and play the entire range. Resolve can render ahead, skip cached frames and request frames out of order. Check both ends and the distinct frame count. The missing count covers the reported range when available, otherwise only the interval between the first and last measured frames. Zero missing alone cannot prove that the entire delivery was checked. In the 721-frame example, one pass missed eight frames. Revisiting those frames filled the gaps. The time ruler uses OpenFX frame numbers at nominal non-drop rate. Check the offset against Resolve.

**Before export, bypass Light Budget or select Pass through.** Overlays are rendered into the picture. Decide separately whether the V1 correction belongs in the intended master or only in the monitoring copy. Recheck the exported master and review the finished package on the intended playback system.

[Install the tools](download.md) · [Open-source project and LUT source](https://github.com/jamiegau/d-cine-vst)
