# Stereo Upmix to 5.1

Start with a single MP4 advert containing stereo audio. Put D-Cine Stereo Upmix on its audio track and the loudness meter on Bus 1.

## 1. Set up the project

1. Create a project. Click the gear at bottom right → **Master Settings**.
2. Set **Timeline resolution** to **1998 × 1080** for 2K Flat or **2048 × 858** for 2K Scope. Set the agreed frame rate before importing the advert. Click **Save**.
3. Choose **Fairlight → Bus Format** from the top menu. Set **Bus 1 → Format** to **5.1** and click **OK**. If Bus Format is greyed out, do this after creating the timeline.

For an HDR delivery, also set up [colour management](hdr-light-budget.md) before importing.

## 2. Put the advert on a 5.1 track

1. On **Edit**, drag the MP4 into the **Media Pool**. Choose **File → New Timeline**, use project settings and click **Create**.
2. Drag the advert onto **V1**. Its stereo sound normally lands on **A1**.
3. Right-click the **A1 track header** on the left. Choose **Change Track Type To → 5.1** and select standard **5.1** if a submenu opens. Avoid **5.1 Film**.

**No Clip Attributes change is normally needed.** The file stays stereo. The track now has room for six outputs.

## 3. Add Stereo Upmix

1. Click **Fairlight** at the bottom of Resolve. Open **Effects** at top left and **Mixer** at top right.
2. Play a few seconds. Only front left and right should move on the track meter before Upmix.
3. Under **Audio FX → VST Effects**, search for **D-Cine**. Drag **D-Cine Stereo Upmix** into the **Effects** box on the advert’s **A1** mixer strip. You can also use **Effects +** on A1.
4. Check the track feeds **Bus 1** once. Mute any duplicate stereo reference.

![The musical note opens Fairlight.](images/pages.webp)

## 4. Listen and adjust

Select **Adverts** and play a voice-over. Try **Solo centre** to hear the dialogue. Reduce **Centre** if too much music follows it. Reduce **Surround** if speech is distracting behind you. Leave **LFE** at zero to start.

![Left and right are the stereo input. The six output meters show the cinema mix. A silent LFE is normal with Adverts.](images/DCineUpmix.webp)

**Return to Full mix** before measuring or exporting. Add [D-Cine Leq(m) to Bus 1](loudness.md), play the entire advert and adjust **Output trim** if needed. On Deliver, select **Bus 1 (5.1)** and check the rendered sound for sync.

<details>
<summary>Only if the stereo channels are wrong</summary>

![If you keep a stereo reference on A1, mute it and put Upmix on the 5.1 track, A2 here.](images/track-format.webp)

Bypass Upmix and check the source really is stereo. If a side is missing or other channels already carry audio, check **Clip Attributes → Audio**. For a normal stereo clip use **Stereo**, embedded channel 1 on the left and 2 on the right. Keep the timeline track at **5.1**. An existing 5.1 mix usually needs no upmix.

</details>

<details>
<summary>Save a preset or look up a control</summary>

Choose **Save as** to keep your changes. Factory presets are protected. **Delete** removes a selected personal preset.

![Choose a starting preset.](images/DCineUpmix-presets.webp)

![Give your version a name and save it.](images/DCineUpmix-save.webp)

![Open Help for the controls and centre detection meters.](images/DCineUpmix-help.webp)

</details>

[Measure the finished mix](loudness.md) · [Check HDR picture](hdr-light-budget.md) · [Missing plugin?](download.md)
