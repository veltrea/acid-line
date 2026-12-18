**Read this in other languages:** [日本語](README.ja.md)

# Acid Line

A monophonic acid bass synthesizer for Akai MPC standalone hardware, by veltrea. It is
built on Open303 by Robin Schmidt (MIT licence), an emulation of a classic analog bass line
synthesizer: a saw/square oscillator, a resonant diode ladder filter with its decay
envelope, accent and slide. In this plugin the accent circuit and the envelope times were
matched to the original machine, read from the schematic in its service notes. It does not
play samples. This plugin is not affiliated with Roland or with the author of Open303.

Website and manual: https://veltrea.github.io/acid-line/

## Screenshots

All screens were captured on an MPC One.

![ACID page](docs/manual/images/04_acid.png)

![MORE page](docs/manual/images/05_more.png)

![MOD page](docs/manual/images/06_mod.png)

![PEDAL page](docs/manual/images/07_pedal.png)

![DELAY page](docs/manual/images/08_delay.png)

![REVERB page](docs/manual/images/09_reverb.png)

## Requirements

- MPC OS 3.10.1 or later, with External plugins enabled:
  Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support.
- It is an instrument, so it does not run on the MPC Sample.

## How to play it

- One note at a time. **Overlapping notes slide**: if a note starts before the previous
  one ends, the pitch glides to the new note and the envelopes are not restarted. In the
  MPC sequencer, lengthen a note until it overlaps the next one to get a slide.
- **Accent**: a note with velocity at or above Acc. Vel (100 by default) is accented. It
  is louder and the filter opens. Accent sets how strong this is.
- **Accents build up.** As on the original, an accent charges a capacitor (C13) that opens
  the filter. The further Resonance is turned up, the slower it charges, so the cutoff
  sweeps up after the note starts. Accents close together leave charge behind, so the
  second and third open the filter further.
- **Below about half Accent the filter barely moves and only the level rises.** In the
  original circuit the accent voltage must exceed a diode drop and a bias voltage before it
  reaches the filter.
- Pitch bend moves the pitch by up to Bend Range semitones.

## Screen

- **ACID**: the six knobs of the original's top row in the same order: Tuning, Cut Off Freq,
  Resonance, Env Mod, Decay, Accent. Waveform and Volume are on the lower band. The Q-Links
  take the first four, then the other four.
- **MORE**: controls the original does not have: Slide, Acc. Vel, Bend Range, Filter,
  Amp Decay, Amp Sustain, Amp Release, FB HPF.
- **MOD**: modification controls: Acc. Decay, Soft Attack, Sweep Speed, Acc. Sweep,
  Filter Track, Filter FM, Muffler.
- **PEDAL**: a drive pedal after the filter: TS9, DS-1, Dist+ or RAT.
- **DELAY**: an analog delay in the style of the MXR Carbon Copy.
- **REVERB**: a plate reverb with a long pre-delay.

## Signal flow

Oscillator (Waveform blends saw and square; computed at 4× the sample rate) → highpass →
filter (Cutoff and Resonance, opened by the filter envelope: Env Mod and Decay, and by
the accent circuit) → anti-alias filter → highpass and notch → amplitude envelope →
pedal → delay → reverb → Volume.
The output is mono, on both channels, except that the reverb spreads to stereo when it is on.

## Parameters

| # | Name | What it does |
|---|---|---|
| 0 | Volume | Output level, dB |
| 1 | Waveform | 0 % = saw, 100 % = square; values in between blend the two (the original has a switch) |
| 2 | Cutoff | Filter cutoff before the envelope, 314 to 2394 Hz |
| 3 | Resonance | Filter resonance; also sets how fast the accent circuit charges (the original's dual-gang pot) |
| 4 | Env Mod | How far the filter envelope opens the filter |
| 5 | Decay | Time for the filter envelope of normal notes to fall to 10 %, 30 to 3000 ms (original: 200 to 2500 ms) |
| 6 | Accent | How strong accented notes are |
| 7 | Slide | Glide time between overlapping notes, ms |
| 8 | Tune | Tuning, -700 to 700 cents (the range of the original's TUNING knob) |
| 9 | Filter | Diode (the Open303 model of the original filter), LP 24, LP 18, LP 12 |
| 10 | Acc. Vel | Notes with this velocity or higher are accented |
| 11 | Amp Decay | Time constant of the amplitude envelope, ms; the 1500 ms default is the original's value |
| 12 | Amp Sustain | Level the amplitude decays to while the key is held; -60 dB = the note dies away |
| 13 | Amp Release | Fade after the key is released, ms; at 1 ms or less the note ends as on the original: 8 ms at the same level, then a straight 8 ms fade |
| 14 | Bend Range | Pitch bend range, semitones |
| 15 | FB HPF | Highpass inside the filter's resonance loop; higher values thin the resonance in the bass |

Modification controls (MOD page), of the kind found in the well-known Devil Fish
modification. **At their defaults the sound is the original's.**

| # | Name | What it does |
|---|---|---|
| 16 | Acc. Decay | Time for the filter envelope of accented notes to fall to 10 %, 30 to 3000 ms (original: 200 ms) |
| 17 | Soft Attack | Amplitude attack of normal notes, 0.3 to 30 ms (original: 3 ms) |
| 18 | Sweep Speed | Speed of the accent sweep circuit: Slow, Norm (original), Fast |
| 19 | Acc. Sweep | Off: accents no longer push the filter and the level up |
| 20 | Filter Track | The note's pitch moves the cutoff; at 100 % one octave up moves the cutoff 1.5 octaves |
| 21 | Filter FM | The output moves the cutoff; higher values sound rougher |
| 22 | Overdrive | No longer changes the sound and is not on the screen; kept so saved projects still load. Use the PEDAL page for drive |
| 23 | Muffler | Soft clipping of loud signals only: Off (original), Soft, Hard |

The Decay range (5) was widened to 30 to 3000 ms, as in the modification.

Fixed value taken from the original: the filter envelope of normal notes rises in 3 ms.

## Built-in programs

Classic Acid, Saw Squelch, Square Bass, Deep Sub, Screamer, Long Note, Accent Build.
All play the same 16-step line at about -21 dBFS RMS with peaks below -1 dBFS. Accent Build
is there to hear accents building up.

You can add your own presets as files in
`VST2 Plugins/Presets/veltrea - VST - Acid Line/` (format in the SDK's `docs/presets.md`).

## What was tested

- The accent circuit (`src/AccentSweep.h`) was compared with ngspice running the same part
  of the schematic (`spice/accent_check.py`). Over six playing patterns the largest
  difference was 0.0017 octaves (2 cents). Four accents 125 ms apart opened the filter by
  1.01, 1.23, 1.27 and 1.28 octaves (Accent and Resonance at maximum).
- The SDK host simulator test passes (19 checks, no warnings).

It has not been compared with recordings of the original (none are at hand). Values not on the schematic (assumed values) are listed in
`spice/回路図と違う所.md`.

## Changes from Open303

- **The accent path to the filter was replaced by the original circuit (D24, R46, the
  second gang of Resonance, C13, R72, R71) computed from its part values**
  (`src/AccentSweep.h`). Open303 used a fixed 15 ms smoother that Resonance did not change,
  and a normal note reset the stored charge to zero. The accent path to the amplifier is
  Open303's (on the original it does not pass through C13 either).
- The filter cutoff is limited to 20 kHz.
- A released note can end as on the original (8 ms hold, 8 ms straight fade).
- The note list used memory allocation on every note; it is now a fixed-size list
  (allocation inside the audio callback can cause dropouts).
- `exp10` was renamed `rosic_exp10`, because the MPC's C library already has a function
  with that name.
- Open303 never stops computing, even in silence. This plugin stops calling it once no
  key is held and the output has stayed below -120 dB for 0.2 s.
- The step sequencer that was in Open303 has been removed.
- Not available as controls: Drive and the square wave's phase shift. Changing them
  rebuilds Open303's wavetables, which is too slow to do while playing. Their Open303
  default values are used.

## CPU

Measured on an MPC One (MPC OS 3.11.0.12) at 44100 Hz and 128-frame blocks, playing a
16th-note line with accents and slides. Share of one core:

- Classic Acid, synth only: average 6 %
- Classic Acid with the TS9 pedal: average 12 %
- Classic Acid with pedal, delay and reverb all on: average 15 %
- Silence: 0.4 %

## Source and licence

- `src/AcidLine.cpp`: the MPC plugin (MIT, veltrea).
- `src/AccentSweep.h`: the accent circuit (MIT, veltrea).
- `src/open303/`: Open303 by Robin Schmidt (MIT), with `fft4g.c` by Takuya Ooura. See
  `THIRD_PARTY_LICENSES.md`.
- `src/Open303Engine.cpp`: compiles the Open303 sources (the SDK builds only the `.cpp`
  files directly in `src/`).
- `spice/`: the ngspice comparison and the list of differences from the schematic.
- `test/render_line.cpp`: writes a 16-step line to a WAV file for tests.
- `art/`: draws the screen art (`boss_art.py` is copied from Blue Drive).
- `Content/LICENSES.txt` carries all licence notices inside the installed plugin folder.
