# Loudness / Leq(m)

Put D-Cine Leq(m) on Bus 1 to measure the finished 5.1 advert. On the Deliver page, choose that same bus for the DCP audio.

## 1. Set Bus 1 to 5.1

Choose **Fairlight → Bus Format**. Set **Bus 1 → Format** to standard **5.1** and click **OK**. Avoid **5.1 Film**.

## 2. Open Fairlight

Click the **musical note** at the bottom, then **Mixer** at top right. Play a few seconds. Check the **Bus 1** meters move.

![Click the musical note between Color and Deliver to open Fairlight.](images/pages.webp)

## 3. Add the meter to Bus 1

1. Open **Effects** at the top left. Under **Audio FX → VST Effects**, search for **D-Cine**.
2. Drag **D-Cine Leq(m)** into the **Effects** box on **Bus 1**. If the row is hidden, enable **Effects** in the Mixer’s **…** menu.
3. Keep Leq(m) last, with the bus fader at **0.0 dB** and no processing after it. Open the meter and check for **6 channels**.

If dragging is unavailable, use **Effects +** on Bus 1 and choose the same VST.

## 4. Play the whole advert once

1. Set **Target** to the cinema distributor’s limit. The default is **82.0 dB**. Select **Follow** and turn looping off.
2. Cue the first frame, click **Reset** and play through the last frame without jumping. Stop and click **Hold**.
3. Check **Duration** matches the advert. Compare **Long Term** with the limit. **Short Term** shows the recent passage.

![This 30-second advert measures 78.1 dB Long Term, 3.9 dB below an example limit of 82.0 dB.](images/DCineLeqM.webp)

**Over the limit?** Lower the track level or Upmix **Output trim**, then reset and play again. The meter only measures. Check any separate peak limit in the delivery brief too.

<details>
<summary>More help with readings and final checks</summary>

- If using [Stereo Upmix](upmix.md), select **Full mix** on the advert track.
- If the duration is wrong, check the playback range, turn off loops and repeat from Reset. Include intended pauses and exclude leaders.
- Leave **LFE +10 dB** unless the brief specifies a different calibration. Changing it resets the measurement.
- **Sample peak** is in dBFS. If the brief asks for true peak in dBTP, use a true-peak meter as well.
- To verify the delivered result, reimport the rendered audio, play it through the meter at unity gain and leave the upmixer off.

![Click Help for the measurement modes and controls.](images/DCineLeqM-help.webp)

</details>

[Set up Stereo Upmix](upmix.md) · [Check HDR picture](hdr-light-budget.md) · [Missing plugin?](download.md)
