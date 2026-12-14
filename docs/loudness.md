# Loudness / Leq(m)

Use **D-Cine Leq(m)** to measure a whole cinema advert against the limit supplied by the distributor. The plugin passes the audio through unchanged. Its target changes the comparison on screen. It never turns the mix up or down.

On Mac and Windows the header shows the loaded version beside **D-CINE.NET**. Look for **v0.8.1** in this release. Click **Help** at the top right for a guide to the controls. The version stays visible. **Close** returns to the meters. **D-CINE.NET** opens the [Cine Post Prod Tools introduction](intro.md) in your browser.

## 1. Find the programme path

Open the **Fairlight** page with the musical note at the bottom of Resolve. Open **Mixer** at the top right. Play a line of voice-over. Identify the strip carrying the finished mix and follow it through to the bus you intend to export.

![Resolve page selector. Fairlight is the musical note immediately to the right of Color](images/pages.webp)

1. Choose a bus that carries the programme exactly once. For a 5.1 delivery check **Fairlight → Bus Format** and the bus assignment on each contributing channel. A stereo monitoring downmix is a different measurement.
2. In the mixer's view options expose **Effects**. Click **+** in the chosen strip's Effects section, open the VST3 entries and choose **D-Cine Leq(m)**. Open the editor from that insert. If it is missing, follow [the plugin scan checks](download.md).
3. Place it downstream of the upmixer, EQ, dynamics, gain and other processing that affects delivery. Inserts can precede the strip fader. Keep any gain after the meter at unity or route the post-fader signal to a separate measurement bus. If uncertain, measure the rendered file.
4. Confirm the channel count. Mono, stereo, standard 5.1 and 7.1 with side and rear surrounds are supported. Route only programme channels. A six-channel mix with hearing-impaired and descriptive tracks in channels 7–8 would be counted as 7.1.

## 2. Read the panel

![Mac VST3 test host after 30 seconds of dynamic 5.1 audio. Short Term is 78.3 dB and Long Term is 78.1 dB.](images/DCineLeqM.webp)

**Short Term** shows the most recent **10 seconds** by default. Choose 400 ms, 1, 2, 3, 10 or 30 seconds, or 1 or 2 minutes under **Short Time**. The blue trace updates every 50 ms. You can switch windows even on Hold to review the same passage at different speeds. After Reset each window uses only the audio measured so far. Short Term initially follows Long Term and then rolls once the window fills.

**Long Term** is the integrated Leq(m) of all measured samples since reset, including quiet passages. Use it for the delivery reading. Changing Short Time leaves it intact. The display rounds to one decimal place. The calculation and target comparison retain full precision.

**Momentary** tracks the last 400 ms in teal. **Max** holds the highest Momentary value since reset. If you select 400 ms for Short Time the two traces coincide.

| Control or readout | How to use it |
| --- | --- |
| Enable switch | Top left. Check that the panel does not say Bypassed. |
| Target | Drag up or right. Shift adjusts finely. Double-click restores 82 dB. The range is 70–94 dB. Confirm the brief before choosing a target. |
| Difference | Long Term minus target. A positive number is over target. Orange flags a reading above target. |
| Sample peak | Highest sample across the inputs since reset, in dBFS. Use a separate true-peak meter for intersample peaks. |
| Duration and status | Confirm elapsed measured time, channel count and whether audio is being counted. |
| History | The last 30 measured seconds. Read left to right. The dashed line is the target. The graph spans 40–100 dB. The numbers can extend outside it. |
| Help / Close | Read the built-in control guide without leaving the insert. |

The sample-peak bar changes from green to yellow at −18 dBFS and red at −6 dBFS. A pink outline flags 0 dBFS or above. These colours refer to digital headroom. A loudness pass does not guarantee enough peak headroom.

## 3. Pick calibration and run mode

Leave **LFE +10 dB** for the cinema calibration used here. The detector counts fronts at an 85 dB reference, surrounds at 82 dB and LFE at 95 dB. **LFE unity** counts the LFE at the front reference. **Exclude LFE** omits it from the loudness sum. Changing calibration clears the measurement. These options do not change the signal sent to the speakers.

![Leq(m) Help in the Mac test host, with measurement, reset and LFE behaviour](images/DCineLeqM-help.webp)

- **Follow** is the default. It pauses with playback and continues the same measurement on resume, loops and seeks. Replayed audio counts again. If the host supplies no transport state, all processed blocks can count.
- **New pass** starts a fresh reading on playback start or a backward jump. Choose it to compare successive loops separately.
- **Manual** counts processed buffers, potentially including silence while stopped. Use it for a feed independent of the timeline.
- **Hold** freezes the measurement and traces. Select Follow or Manual to continue. New pass will start again.
- **Reset** clears elapsed time, all loudness readings, sample peak and history on the next audio block. A change to LFE calibration, sample rate or channel count also clears the reading.

When opening a 0.6.1 session, the old Transport mode maps to Follow. Manual and Hold settings are retained. Select **New pass** and **1 s** if you prefer the earlier restart behaviour and window length.

## 4. Measure a 30-second advert

1. Work on an isolated timeline with the exact delivery boundaries. At 24 fps a 30-second spot is 720 frames. Exclude leaders, slates, sync pops and other spots. Include intended pauses.
2. Switch the upmixer to **Full mix**, clear solos and mute any parallel stereo reference. Choose **Follow**, select the required LFE calibration and set Target.
3. Disable looping. Cue the first frame. Click **Reset**. Play continuously through the final frame without scrubbing or jumping. Stop and select **Hold** before another playback.
4. Check that Duration is 30 seconds to the precision of the readout. Record Long Term, target, difference, sample peak, channel count and the measured version. Repeat if duration differs.
5. For example, an 83.4 dB reading against an 82.0 dB maximum is 1.4 dB over. With a linear gain change, reducing programme level by 1.4 dB gets close to the boundary. Allow any margin required by the recipient. Remeasure after any mix change, especially if a limiter follows the trim.

## 5. Prove the meter path

For a reference check, feed a 2 kHz sine with **−20 dBFS sample peak** to the left front only on a unity-gain path. Keep monitoring down. Choose **10 s**, reset and start the tone. After two seconds, expect **85.0 dB** for both Long Term and Short Term. Both should still read about **85.0 dB** at ten seconds. The sample peak should be **−20.0 dBFS**. Two identical front channels add roughly 3 dB. Remove the tone from the delivery session.

Long Term moves more slowly as each new second contributes a smaller share. Look at **Momentary** for rapid changes. If all values freeze, check Hold, bypass, transport, bus routing and whether Duration advances.

## 6. Compare with Waves WLM Plus 5.1

1. Put both meters on the same final 5.1 bus, with no processing between them. Disable WLM gain changes and limiting. Use **LM1**, **All**, **Leq(m)**, **10 sec** and **Follow Transport** in WLM. See the [Waves WLM manual](https://assets.wavescdn.com/pdf/plugins/wlm-loudness-meter.pdf) for method and transport settings.
2. Choose **Follow** and **10 s** in D-Cine. Check the LFE calibration before the pass. Excluding the LFE in only one meter can change the reading. For an initial check use a signal with a silent LFE. Match the target for the same on-screen comparison. The 85 dB trailer target and 82 dB advert target do not change measured loudness.
3. Disable looping. Reset both meters while stopped. Play the same cut once from first to last frame. Watch both timers. If WLM counts stopped audio on your system, pause it manually or reset both during continuous playback and compare before stopping. Compare elapsed times before comparing **Long Term**. A 5.4-second reading and a 3-minute reading cover different audio even on the same bus.
4. Compare WLM’s small decimal values with D-Cine. Compare **Short Term** during playback after at least ten seconds, at the same point in the same passage. WLM true peak (dBTP) can differ from D-Cine sample peak (dBFS).

For final QC, import the actual rendered file into an empty timeline and repeat the test without upmixing it again. Check channel mapping and audible sync. This is an electrical production measurement. Follow the required certification procedure for formal delivery.

[Review the upmix](upmix.md) · [Check HDR picture](hdr-light-budget.md) · [Open-source project](https://github.com/jamiegau/d-cine-vst)
