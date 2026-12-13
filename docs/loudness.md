# Loudness / Leq(m)

Use **D-Cine Leq(m)** to measure a whole cinema advert against the limit supplied by the distributor. The plugin passes the audio through unchanged. Its target changes the comparison on screen. It never turns the mix up or down.

## 1. Find the programme path

Open the **Fairlight** page with the musical note at the bottom of Resolve. Open **Mixer** at the top right. Play a line of voice-over. Identify the strip carrying the finished mix and follow it through to the bus you intend to export.

![Resolve page selector. Fairlight is the musical note immediately to the right of Color](images/pages.webp)

1. Choose a bus that carries the programme exactly once. For a 5.1 delivery check **Fairlight → Bus Format** and the bus assignment on each contributing channel. A stereo monitoring downmix is a different measurement.
2. In the mixer's view options expose **Effects**. Click **+** in the chosen strip's Effects section, open the VST3 entries and choose **D-Cine Leq(m)**. Open the editor from that insert. If it is missing, follow [the plugin scan checks](download.md).
3. Place it downstream of the upmixer, EQ, dynamics, gain and other processing that affects delivery. Inserts can precede the strip fader. Keep any gain after the meter at unity or route the post-fader signal to a separate measurement bus. If uncertain, measure the rendered file.
4. Confirm the channel count. Mono, stereo, standard 5.1 and 7.1 with side and rear surrounds are supported. Route only programme channels. A six-channel mix with hearing-impaired and descriptive tracks in channels 7–8 would be counted as 7.1.

## 2. Read the panel

![The actual Mac VST3 editor in the test host showing a six-channel 2 kHz calibration run](images/DCineLeqM.webp)

The two large numbers answer different questions. **Integrated** is the energy average over every measured sample, including quiet passages. Use it for the whole spot. **Last second** is a moving window refreshed every 50 ms of measured sound. It uses the available samples until the first second is complete.

| Control or readout | How to use it |
| --- | --- |
| Enable switch | Top left. Check that the panel does not say Bypassed. |
| Target | Drag up or right. Shift adjusts finely. Double-click restores 82 dB. The range is 70–94 dB. Confirm the brief before choosing a target. |
| Difference | Integrated minus target. A positive number is over target. Orange flags a reading above target. |
| Sample peak | Highest sample across the inputs since reset, in dBFS. Use a separate true-peak meter for intersample peaks. |
| Duration and status | Confirm elapsed measured time, channel count and whether audio is being counted. |
| History | The last 30 measured seconds. Read left to right. The dashed line is the target. The graph spans 40–100 dB. The numbers can extend outside it. |
| Help / Close | Read the built-in control guide without leaving the insert. |

The sample-peak bar changes from green to yellow at −18 dBFS and red at −6 dBFS. A pink outline flags 0 dBFS or above. These colours refer to digital headroom. A loudness pass does not guarantee enough peak headroom.

## 3. Pick calibration and run mode

Leave **LFE +10 dB** for the cinema calibration used here. The detector counts fronts at an 85 dB reference, surrounds at 82 dB and LFE at 95 dB. **LFE unity** counts the LFE at the front reference. **Exclude LFE** omits it from the loudness sum. Changing calibration clears the measurement. These options do not change the signal sent to the speakers.

![Leq(m) Help in the Mac test host, with measurement, reset and LFE behaviour](images/DCineLeqM-help.webp)

- **Transport** starts a fresh reading when play starts or jumps backwards. A loop can replace the previous result. If a host supplies no transport state, all processed blocks can count.
- **Manual run** counts processed buffers, potentially including silence with playback stopped. Choose it when you control the feed independently.
- **Hold** freezes the measurement and trace. Return to Manual run to continue a deliberate manual measurement. Returning to Transport can start a fresh pass.
- **Reset** clears elapsed time, integrated energy, sample peak and history on the next audio block. Reset before comparing another cut.

## 4. Measure a 30-second advert

1. Work on an isolated timeline with the exact delivery boundaries. At 24 fps a 30-second spot is 720 frames. Exclude leaders, slates, sync pops and other spots. Include intended pauses.
2. Switch the upmixer to **Full mix**, clear solos and mute any parallel stereo reference. Choose **Transport**, select the required LFE calibration and set Target.
3. Disable looping. Cue the first frame. Click **Reset**. Play continuously through the final frame without scrubbing or jumping. Stop and select **Hold** before another playback.
4. Check that Duration is 30 seconds to the precision of the readout. Record Integrated, target, difference, sample peak, channel count and the measured version. Repeat if duration differs.
5. For example, an 83.4 dB reading against an 82.0 dB maximum is 1.4 dB over. With a linear gain change, reducing programme level by 1.4 dB gets close to the boundary. Allow any margin required by the recipient. Remeasure after any mix change, especially if a limiter follows the trim.

## 5. Prove the meter path

For a reference check, feed a 2 kHz sine with **−20 dBFS sample peak** to the left front only on a unity-gain path. Keep monitoring down during the test. Reset and measure two seconds. The native test host pictured above reads about **85.02 dB**, a sample peak of **−20.0 dBFS** and **+3.02 dB** against 82. If two identical front channels are active expect roughly 3 dB more. Remove the test tone from the delivery session.

Integrated moves more slowly near the end of a long measurement because every new second contributes a smaller share. Look at **Last second** for rapid changes. If both values freeze, check Hold, bypass, the transport, the selected bus and whether Duration advances. A dry signal playing around the bus can sound normal while the meter sees silence.

For final QC, import the actual rendered file into an empty timeline and repeat the test without upmixing it again. Check channel mapping and audible sync. This is an electrical production measurement. Follow the required certification procedure for formal delivery.

[Review the upmix](upmix.md) · [Check HDR picture](hdr-light-budget.md) · [Open-source project](https://github.com/jamiegau/d-cine-vst)
