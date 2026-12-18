# Loudness / Leq(m)

Put D-Cine Leq(m) on Bus 1 to measure the finished 5.1 advert. On the Deliver page, choose that same bus for the DCP audio.

## 1. Set Bus 1 to 5.1

Choose **Fairlight → Bus Format**. In the **Bus 1** row, click **Stereo → 5.x → 5.1** and click **OK**. If it already says **5.1**, leave it. Avoid **5.1 Film**.

![In Bus Format, open 5.x and choose 5.1.](images/bus-format.webp)

## 2. Open Fairlight

Click the **musical note** at the bottom, then **Mixer** at top right. Play a few seconds. Check the **Bus 1** meters move.

![Click the musical note between Color and Deliver to open Fairlight.](images/pages.webp)

## 3. Add the meter to Bus 1

1. Open **Effects** at the top left. Under **Audio FX → VST Effects**, search for **D-Cine**.
2. Drag **D-Cine Leq(m)** into the **Effects** box on **Bus 1**. If the row is hidden, enable **Effects** in the Mixer’s **…** menu.
3. Keep Leq(m) last, with the bus fader at **0.0 dB** and no processing after it. Open the meter and check for **6 channels**.

![The Effects search finds both plugins. Drag Leq(m) to Bus 1.](images/fairlight-effects.webp)

![Upmix on A1 and Leq(m) on Bus 1. The yellow In switches indicate active effects.](images/fairlight-inserts.webp)

If dragging is unavailable, click **Effects +** on Bus 1 and choose the same VST.

## 4. Play the whole advert once

1. Set **Target** to the cinema distributor’s limit. The default is **82.0 dB**. Select **New pass** and turn looping off.
2. Mark the first frame with **I** and the last with **O**. Choose **Playback → Play Around/To → Play In to Out**. Let it finish without pausing.
3. Check **Duration** matches the advert. Compare **Long Term** with the limit. **Short Term** shows the recent passage.

The meter captures below use the native Mac plugin in a test host.

![A 30-second example with a Long Term reading of 78.1 dB, 3.9 dB below an 82.0 dB limit.](images/DCineLeqM.webp)

**Watching a cut to silence?** In 0.8.4, watch **Instant**. Its purple bar and number update every 50 ms. **Momentary** in teal covers 400 ms. **Short Term** in blue covers 10 seconds by default. Changing **Short Time** only affects the blue reading and trace.

The white ticks mark your target. A brief orange section on a bar is fine if the full **Long Term** reading meets the programme limit and you meet any separate peak or short-term requirements.

**Over the limit?** Lower the track level or Upmix **Output trim**, then reset and play again. The meter only measures. Check any separate peak limit in the delivery brief too.

<details>
<summary>More help with readings and final checks</summary>

Keep playback running through silence. When a window clears, its number shows **--.-**. Stopping playback in **Follow** holds the readings. The bars start at 40 dB, so very quiet sounds can still show a number with an empty bar.

![100 ms after a 65.0 dB tone ends, Instant is clear, Momentary reads 63.8 dB and Short Term still reads 65.0 dB.](images/instant-silence.webp)

![Just over 10 seconds into the same silence, Short Term has cleared. Long Term still includes the tone and all the played silence.](images/short-silence.webp)

- If using [Stereo Upmix](upmix.md), select **Full mix** on the advert track.
- **New pass** starts over when playback starts. If using the default **Follow** mode, click **Reset** before playing the marked range. Include intended pauses and exclude leaders.
- Leave **LFE +10 dB** unless the brief specifies a different calibration. Changing it resets the measurement.
- **Sample peak** is in dBFS. If the brief asks for true peak in dBTP, use a true-peak meter as well.
- To verify the delivered result, reimport the rendered audio, play it through the meter at unity gain and leave the upmixer off.

![In New pass mode this two-second reference tone reads 85.0 dB. The orange Long Term result is 3.0 dB above the example target.](images/new-pass.webp)

![Click Help for the measurement modes and controls.](images/DCineLeqM-help.webp)

</details>

[Set up Stereo Upmix](upmix.md) · [Check HDR picture](hdr-light-budget.md) · [Missing plugin?](download.md)
