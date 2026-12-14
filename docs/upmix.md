# Stereo Upmix to 5.1

Start with a two-channel advert and create a six-channel mix whose voice-over stays near the screen centre. The effect estimates what the two channels have in common. A mono guitar can move with the voice, and an off-centre voice can stay in the fronts. If separate dialogue, music and effects stems exist, mix from those for direct control.

On Mac and Windows the header shows the loaded version beside **D-CINE.NET**. Look for **v0.8.1** in this release. Click **Help** at the top right for a guide to the controls. The version stays visible. **Close** returns to the meters. **D-CINE.NET** opens the [Cine Post Prod Tools introduction](intro.md) in your browser.

## 1. Make a six-channel route in Fairlight

**Can I insert it on the imported stereo A1?** A stereo-only mixer strip can restrict the output to two channels. In Resolve give the insert a standard 5.1 track or bus, feed it only left and right, and carry all six channels through the delivery bus. Changing the final bus alone cannot recover channels lost earlier.

![Resolve Edit track headers. A1 is the muted 2.0 reference and A2 is the 5.1 working track.](images/track-format.webp)

1. Duplicate the timeline. Keep an untouched stereo reference muted and out of the delivery route. Check that the original file really has independent left and right channels.
2. On Edit or Fairlight, right-click the audio track header. Choose **Change Track Type To → 5.1** if available, or **Add Track → 5.1** and put the working copy there. Use standard 5.1. Avoid **5.1 Film**, which has a different order.
3. In **Clip Attributes → Audio**, check the source mapping. If the stereo clip does not feed only L and R, work on a separate media copy and configure one 5.1 track. Assign embedded channel 1 to Left and 2 to Right. Set the remaining four sources to Mute. Clip attribute changes can affect every instance of the same media. Verify the timeline instance after editing.
4. Open **Fairlight → Bus Format** and create or select a 5.1 delivery bus. In **Bus Assign** or the Mixer output assignment, route the track to that bus once. Avoid a second unprocessed route. Leave the panner neutral. Alternatively insert on a dedicated 5.1 bus if your routing already feeds only its L and R inputs.
5. Play before adding the effect. Prove that just L and R move on the six-channel path. If C, LFE or the surrounds already move, fix the mapping or panning. Existing extra channels are added to the derived signal before output trim.

| Channel | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- |
| Standard 5.1 | L | R | C | LFE | Ls | Rs |
| Before upmix | Left | Right | Silent | Silent | Silent | Silent |

## 2. Insert the effect

Click the musical note for **Fairlight**, then **Mixer**. Show the **Effects** row in the mixer options. Click **+** on the chosen 5.1 strip, find **D-Cine Stereo Upmix** under the VST3 effects and open the insert editor. Put [D-Cine Leq(m)](loudness.md) later in the signal path.

If Fairlight shows signal but the plugin meters stay blank or freeze partway through playback, check where you inserted the effects. We saw this with clip effects on macOS. Bypass the clip copies and put Upmix in slot 1 and Leq(m) in slot 2 on the 5.1 mixer track. Reset Leq(m), play the marked range once and check that Duration matches the programme length. Fairlight can keep playing silence beyond the last clip.

![Resolve page bar with Fairlight between Color and Deliver](images/pages.webp)

![The actual Upmix editor in the Mac test host. Stereo inputs are on the left and the six outputs are on the right](images/DCineUpmix.webp)

Start with the **Adverts** factory preset. The four starting settings are Centre 100%, Surround 100%, LFE 0% and Output trim −6 dB. The initial headroom is deliberate. The outputs are unlimited.

## 3. Audition a voice-over

Loop a section with a spoken line over music, then a gap between words. Keep the monitor level fixed while making these comparisons.

1. In **Full mix**, confirm both input bars move. Read **General** as the estimated share of input energy extracted to C. **Voice estimate** is an estimate of speech-like energy in the extraction relative to the input. They are indicators, not isolation controls or confidence scores.
2. Choose **Solo centre**. Listen for natural consonants and a stable voice. A little musical content is normal. If the main melody or snare dominates, reduce **Centre** in small steps and compare the Music profile.
3. Choose **Solo front L/R**. Check that the bed retains width, the bass line is intact and the voice is not hollow or doubled. Back off Centre if the music collapses. A left-only announcer may need a separate edit or dialogue stem.
4. Choose **Solo surrounds**. Listen for distracting syllables, pumping and overly sharp effects. Reduce **Surround** for a busy retail spot. Restore **Full mix** after listening. Solo affects what the host receives.
5. Leave **LFE 80 Hz** at zero for ordinary voice-led adverts. If needed, add a little while monitoring calibrated playback. The low-pass feed includes 10 dB attenuation. The fronts stay full range, so extra bass can build up.
6. Set **Output trim** with all six output bars visible. Green changes to yellow at −18 dBFS and red at −6 dBFS. A pink outline means a sample reached 0 dBFS. Lower the trim and repeat the loudest section if needed.

Drag a dial or its number up or right to increase. Hold Shift for fine adjustment. Double-click to reset. Centre and Surround run from 0 to 150%, LFE from 0 to 100% and trim from −24 to 0 dB. Use the top-left switch to compare bypass at matched listening level. Bypass retains processing delay. **Help** opens the control reference.

## 4. Compare and save presets

![The factory library in the Mac Upmix test host](images/DCineUpmix-presets.webp)

| Profile | Try it on | Listen for |
| --- | --- | --- |
| Adverts | Retail voice-over, price and end tag | Firm speech placement with restrained ambience |
| Narrative | Dramatic dialogue and location sound | A little more room around the dialogue |
| Music | Jingles and stereo music | More of the original front image |
| Wide | Landscapes and effects | Stronger ambience without drawing attention behind you |
| Full-band centre | A dual-mono announcement | Common signal across the band, with no added surrounds |

A **Profile** tab changes the algorithm while preserving your dial settings. **Preset** and the arrow buttons recall the stored profile and all four dials, and restore Full mix. An asterisk flags edits. The five factory presets are protected. A new instance starts on Adverts. An existing project recalls its own saved state.

![Save as in the native test host. Give each new mix a descriptive name](images/DCineUpmix-save.webp)

Choose **Save as**, enter a name such as **Retail VO soft room**, then confirm. Use 1–28 English letters, digits, hyphens, underscores and internal spaces. Reusing a personal name prompts for replacement. **Delete** removes the selected personal preset after confirmation and leaves the current sound unchanged. Bypass and monitoring are excluded. Back up the preset folder when moving computers.

- Mac — `~/Library/Application Support/D-Cine/Stereo Upmix/Presets`
- Windows — `%APPDATA%\D-Cine\Stereo Upmix\Presets`

## 5. Print and verify the advert

Turn off looping and all solos. Select Full mix. Check the complete spot on a calibrated 5.1 system and listen to a stereo fold-down. The processor reports 2,048 samples at 48 kHz, about 42.7 ms. Check lips and impacts in the render before making any manual sync change.

Measure [integrated Leq(m)](loudness.md) on the final bus. On Deliver choose the six-channel bus as the audio source and the PCM settings specified by the recipient. A common review master is 48 kHz, 24-bit PCM. Reimport it into a clean timeline. Solo the six channels in order, confirm the voice sits in C and verify the duration. A silent LFE with the send off is expected.

If the plugin shows six outputs but the file is stereo, trace the strip, bus, Deliver source and container settings. If the voice doubles, check for a parallel stereo route and any non-silent C input. If the centre is weak, check stereo polarity and compare a mono fold-down before increasing Centre.

![Upmix control reference opened with Help in the Mac test host](images/DCineUpmix-help.webp)

[Install and troubleshoot](download.md) · [Open-source project](https://github.com/jamiegau/d-cine-vst)
