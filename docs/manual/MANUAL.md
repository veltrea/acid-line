# Acid Line manual (a monophonic bass synth for the MPC)

[日本語](MANUAL.ja.md)

Every screen in this document was captured on a real MPC One.

This manual keeps two terms apart:

- **Install**: copy the Acid Line folder into the `VST2 Plugins` folder on a drive. You do this once
- **Load onto a track**: on the MPC screen, choose Acid Line in a track's plugin field. You do this for each track that uses Acid Line

## Acid Line is a monophonic acid bass synth

Acid Line is an instrument plugin (VST2) that runs inside an Akai MPC.
It plays one note at a time. It has a saw/square oscillator, a resonant diode-ladder filter, accent and slide.
It does not play samples.

It is built on Robin Schmidt's [Open303](https://github.com/RobinSchmidt/Open303) (MIT licence).
In this plugin the accent circuit and the envelope times were matched to the original machine, read from the schematic in its service notes.
Acid Line is veltrea's personal port to the MPC.
It is not affiliated with Roland or with the author of Open303. Please do not contact the author of Open303 about Acid Line.

- Free. The source code is public (MIT licence)
- Seven built-in programs
- You can add your own preset files

## It needs an MPC with MPC OS 3.10.1 or later

- MPC OS 3.10.1 or later is required. Older versions ignore the plugin folder
- It is an instrument, so it does not run on the MPC Sample
- The author has tested it only on the MPC One

**Akai (inMusic) does not support third-party plugins.**
If something goes wrong with Acid Line, Akai support cannot help.
A faulty plugin can freeze the MPC. Save your work often.

## To install, copy one folder to `VST2 Plugins` and turn on two settings

The download zip is not out yet. It will be posted on [Releases](https://github.com/veltrea/acid-line/releases).

1. Download the zip from [Releases](https://github.com/veltrea/acid-line/releases) and unzip it.
2. Copy the `veltrea - VST - Acid Line` folder into the `VST2 Plugins` folder on an MPC drive.
   - The drive can be an SD card, a USB drive or the MPC's internal drive
   - `VST2 Plugins` goes at the top level of the drive. Create it if it is not there
   - Do not rename the folder. The MPC finds the plugin by this name

   ```
   (top of the drive)
   └ VST2 Plugins
      └ veltrea - VST - Acid Line
         ├ plugin.json
         ├ version.xml
         └ VST
   ```

3. On the MPC open **Preferences → ENHANCEMENTS** and turn on both:
   - **ENABLE ENHANCEMENTS**
   - **EXTERNAL PLUGIN SUPPORT**
4. Insert the drive into the MPC. If the plugin does not appear, restart the MPC.

How to check the OS version and these settings is in [Getting the MPC ready for external plugins](https://veltrea.github.io/mpc-plugin-setup-guide/), with pictures.

## To load it, double-tap a track name in the Track Mixer and pick Acid Line in PLUGIN

Acid Line is an instrument, so you load it on a plugin track.
Do not put it in an insert (INSERTS on the EFFECTS tab).

Open a project first. Without a project open, the Track Mixer will not let you edit a track.

- To use Acid Line in an existing project, open that project first
- To start fresh, press **NEW PROJECT** at the bottom right of the first Menu page

1. Press the hardware **Menu** button, then **TRACK MIXER**

   ![Menu screen with TRACK MIXER and TRACK EDIT](images/10_menu.png)

2. The Track Mixer opens. Double-tap the name of the track you want (Plugin 004 is selected in the picture below)

   ![Track Mixer with Plugin 004 selected and the EFFECTS tab active](images/01_track_mixer.png)

3. A window titled **TRACK SETTINGS** opens. In the middle of it is a field with a small **PLUGIN** label at its top left (the **PRESET** field is to its right). Double-tap this field. A single tap only puts a red frame around it; it does not open the list
   - If you cannot see the PLUGIN field, scroll the window up or down with your finger

   ![The TRACK SETTINGS window. The PLUGIN field has a red frame. In this example Acid Line is already selected](images/11_track_settings.png)

4. The plugin list opens. Choose **External Plugins → veltrea → Acid Line** and press **SELECT**

   ![Plugin list sorted by TYPE, with External Plugins near the bottom](images/02_plugin_list.png)

5. Acid Line loads on the track and you return to the Track Mixer

You can also double-tap the plugin field in Track View; the same list opens.

INSERTS on the EFFECTS tab is for effect plugins. Acid Line is an instrument, so it does not appear there. Choose it from the PLUGIN field in TRACK SETTINGS.

![INSERTS screen with four NO EFFECT slots](images/03_inserts.png)

## Track Edit opens the plugin screen

On MPC OS 3.4 and later, this mode is named **Track Edit**. It replaced Program Edit.
On the MPC One used here (MPC OS 3.11.0), the Menu grid shows **TRACK EDIT**.

Select the Acid Line track and press the hardware edit button; the Acid Line screen opens.
On the original MPC One that button is still silk-screened **Prog Edit**. On the MPC One G2 the button itself says **Track Edit**.

Other ways to open it:

- Menu → TRACK EDIT
- On the Main screen, the round right-arrow next to the track's plugin name

![Menu screen with TRACK EDIT](images/10_menu.png)

The author has only checked the MPC One.

## The Acid Line screen has six pages; switch them with the buttons along the bottom of the screen

Along the bottom of the Acid Line screen is a row of buttons labelled **ACID**, **MORE**, **MOD**, **PEDAL**, **DELAY** and **REVERB**.
Tap one to switch to that page. The button of the page you are on has a red line above it.

Touch a control and the group of four it belongs to gets an orange frame with a **Q** mark at its top left.
The framed controls follow the four Q-Link knobs on the MPC.
On the ACID page, Tuning, Cut Off Freq, Resonance and Env Mod are the first group; Decay, Accent, Waveform and Volume are the second.

### The ACID page has the original's six knobs in the same order

![ACID page](images/04_acid.png)

Left to right: Tuning, Cut Off Freq, Resonance, Env Mod, Decay, Accent — the same order as the original's top row.
Waveform and Volume sit on the lower band.

| Name | Range | Default | What it does |
|---|---|---|---|
| Tune | −700 to 700 ct | 0 | Pitch. Same width as the original TUNING |
| Cutoff | 314 to 2394 Hz | 500 Hz | Filter frequency before the envelope moves it |
| Resonance | 0 to 100 % | 50 % | Filter resonance. Also slows the accent charge (same dual pot as the original) |
| Env Mod | 0 to 100 % | 25 % | How far the filter envelope opens the filter |
| Decay | 30 to 3000 ms | 400 ms | Time for the filter envelope of a normal note to fall to 10 %. The original was 200 to 2500 ms |
| Accent | 0 to 100 % | 50 % | Strength of accented notes. Below halfway, the filter barely moves and only the level rises |
| Waveform | 0 to 100 % | 85 % | 0 % saw, 100 % square; blends in between (the original was a switch) |
| Volume | −40 to 6 dB | −6 dB | Output level |

### The MORE page lets you edit features the original hardware did not have

![MORE page](images/05_more.png)

| Name | Range | Default | What it does |
|---|---|---|---|
| Slide | 0 to 500 ms | 60 ms | How long overlapping notes take to glide in pitch |
| Acc. Vel | 1 to 127 | 100 | Notes at or above this velocity are accented |
| Bend Range | 0 to 12 st | 2 | Pitch-bend range in semitones |
| Filter | Diode / LP 24 / LP 18 / LP 12 | Diode | Diode is Open303's take on the original filter |
| Amp Decay | 50 to 5000 ms | 1500 ms | Amp envelope decay time constant. Default matches the original |
| Amp Sustain | −60 to 0 dB | −60 dB | Level the amp settles at while a key is held. At −60 dB notes die away |
| Amp Release | 0.5 to 1000 ms | 1 ms | Time after note-off. At 1 ms or below: 8 ms hold then 8 ms linear fade, as on the original |
| FB HPF | 10 to 500 Hz | 150 Hz | Highpass inside the resonance path. Higher values thin the resonance on low notes |

### The MOD page is for well-known modifications

![MOD page](images/06_mod.png)

These are the same kind of controls as on a Devil Fish-style mod of the original.
**At their defaults the sound matches the original.**

| Name | Range | Default | What it does |
|---|---|---|---|
| Acc. Decay | 30 to 3000 ms | 200 ms | Filter envelope fall to 10 % on accented notes. The original is 200 ms |
| Soft Attack | 0.3 to 30 ms | 3 ms | Amp attack of normal notes. The original is 3 ms |
| Sweep Speed | Slow / Norm / Fast | Norm | Accent-circuit speed. Norm is the original |
| Acc. Sweep | Off / On | On | Off stops accent from lifting the filter and level |
| Filter Track | 0 to 100 % | 0 % | Pitch moves the cutoff. At 100 %, one octave up moves cutoff by 1.5 octaves |
| Filter FM | 0 to 100 % | 0 % | The output modulates the cutoff. Higher values sound harsher |
| Muffler | Off / Soft / Hard | Off | Soft-clips loud peaks. Off is the original |

### The PEDAL page puts a distortion pedal after the filter

![PEDAL page](images/07_pedal.png)

A TB-303 is commonly played through a distortion or overdrive pedal.
So Acid Line has four popular pedals that are often paired with a TB-303 built in: TS9, DS-1, Dist+ and RAT.
You get that sound without connecting a real pedal, and the pedal settings save with the preset.

Choose the pedal with the **Pedal** knob at the top left of the PEDAL page. As you turn it, the value to its right changes through Off, TS9, DS-1, Dist+ and RAT.
With anything other than Off, the synth is distorted by that pedal. With Off, it is not.

| Name | Range | Default | What it does |
|---|---|---|---|
| Pedal | Off / TS9 / DS-1 / Dist+ / RAT | Off | Which pedal is in the path |
| Pedal Drive | 0 to 10 | 5 | Distortion amount |
| Pedal Tone | 0 to 10 | 5 | Tone. Works on TS9, DS-1 and RAT. Dist+ has no tone pot. On RAT, 10 is bright and 0 is dark |
| Pedal Level | −24 to 12 dB | 0 dB | Level after the pedal |
| Pedal Mix | 0 to 100 % | 100 % | Blend of the pedaled sound with the dry synth |
| Pedal Low | 0 to 10 | 0 | Adds back the dry synth's lows (about 120 Hz low-pass). Use when the pedal thins the bass |

- **TS9**: overdrive
- **DS-1**: distortion
- **Dist+**: germanium-diode distortion
- **RAT**: hard-clipping distortion

At Drive 5 and Pedal Level 0 dB, each pedal is level-matched so On is about as loud as Off.

### The DELAY page is a bucket-brigade analog delay

![DELAY page](images/08_delay.png)

An MXR Carbon Copy style delay.
In this version the echoes come out the same on left and right (mono). Stereo output is planned for the next version.
The modulation rate (1 Hz) and depth are also fixed at the pedal's factory settings for now, but knobs to adjust them are planned for a future update.

| Name | Range | Default | What it does |
|---|---|---|---|
| Delay | Off / On | Off | Turns the delay on. Turning it on clears old echoes |
| Delay Time | 20 to 600 ms | 300 ms | Delay time |
| Delay Regen | 0 to 10 | 4 | Feedback |
| Delay Mix | 0 to 10 | 5 | Echo level |
| Delay Mod | Off / On | Off | Slowly wobbles the delay time |

### The REVERB page is a plate with a long pre-delay

![REVERB page](images/09_reverb.png)

A plate reverb. Mono in; left and right use slightly different lengths so the tail is wide.
A long pre-delay keeps the bass line dry while the reverb arrives after it.

| Name | Range | Default | What it does |
|---|---|---|---|
| Reverb | Off / On | Off | Turns the reverb on. Turning it on clears the old tail |
| Rev PreDelay | 0 to 500 ms | 150 ms | Wait before the reverb starts |
| Rev Decay | 0.5 to 8 s | 2.5 s | How long the tail lasts |
| Rev Tone | 0 to 10 | 5 | Brightness of the tail (loop low-pass) |
| Rev Mix | 0 to 10 | 5 | Reverb level. 5 is about 0.18 of full (near-log taper) |

## How slide (portamento) works

If you play the next note so that it overlaps the previous one (legato), the pitch glides smoothly to the new note without retriggering the envelopes.
When entering notes in the MPC sequencer, lengthen the previous note until it overlaps the next one.
The slide speed can be set with `Slide` on the MORE page.

Pitch bend moves the pitch by up to Bend Range semitones.

## How accent works

Notes with a MIDI velocity at or above Acc. Vel (default 100) are accented: they get louder and the filter opens wide. (This is an on/off switch, not a matter of how hard the note is: a note is either at or above Acc. Vel, or below it.) Accent sets how strong this is.

As on the TB-303, if you enter accented notes one after another at short intervals, such as 16th notes, the second and third notes open the filter further and the sound gets brighter and more pronounced, even though the velocity stays the same (most noticeable with Resonance and Accent turned up). This reproduces the TB-303's characteristic swell, where the next accent arrives before the previous one has faded.

**Below halfway on Accent, the filter barely moves and only the level rises.**
On the original circuit the accent voltage must clear a diode and a reference before it reaches the filter.

The filter envelope of a normal note rises in 3 ms. That is fixed, as on the original.

## Signal flow is oscillator, filter, pedal, delay, then reverb

Oscillator (Waveform blends saw and square; computed at 4× the sample rate)
→ highpass
→ filter (Cutoff and Resonance; opened by the filter envelope and the accent circuit)
→ anti-alias filter
→ highpass and notch
→ amp envelope
→ pedal (when not Off; Pedal Mix and Pedal Low blend with the dry synth)
→ delay
→ reverb (widens left/right)
→ Volume.

The dry path is mono. Left and right differ only when reverb is on. With reverb off, both sides get the same signal.

## Adding presets

To add your own presets as files, put them here (see the SDK's `docs/presets.md`):

```
VST2 Plugins/Presets/veltrea - VST - Acid Line/
```

Acid Line reads that folder when it is loaded on a track. After adding files, set the track's plugin to [NONE], then choose Acid Line again.

## To uninstall, delete the Acid Line folder from `VST2 Plugins`

Delete `veltrea - VST - Acid Line` inside `VST2 Plugins`.
Projects that used Acid Line still open, but Acid Line no longer makes sound.

If the MPC freezes or the plugin vanishes from the list, delete that folder and restart the MPC.

## Known issues and things not checked yet

- Measured on an MPC One (MPC OS 3.11.0.12) at 44100 Hz, 128-frame blocks, with a 16th-note line that includes accents and slides. Share of one core: Classic Acid (synth only) averaged 6 %, Classic Acid with the TS9 pedal averaged 12 %, and Classic Acid with pedal, delay and reverb all on averaged 15 %. Silence averaged 0.4 %
- It has not been compared to a recording of the original machine (none on hand)
- Open303's Drive (square distortion) and square phase knobs are absent. Changing them rebuilds wavetables, which is too slow mid-performance. Defaults are kept
- The step sequencer that was in Open303 has been removed

## Licence and credits

Acid Line (including the pedal, delay and reverb) is released under the MIT licence.

- Acid Line: MIT licence (Copyright (c) 2026 veltrea)
- Source code: https://github.com/veltrea/acid-line

This plugin is built on the following open-source software.

- Open303: MIT licence (Copyright (c) 2009 Robin Schmidt)
  - including `fft4g.c`: Takuya Ooura
