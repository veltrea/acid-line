**Read this in other languages:** [日本語](README.ja.md)

# Acid Line

A monophonic acid bass synthesizer for Akai MPC standalone hardware. It does not play samples; it generates the sound in real time.

It is built on Robin Schmidt's [Open303](https://github.com/RobinSchmidt/Open303) (MIT licence). The accent circuit and the envelope behaviour were rebuilt to match the Roland TB-303 schematic, and it adds Devil Fish style modifications plus a built-in drive pedal, analog delay and plate reverb.

This plugin is not affiliated with Roland or with the author of Open303.

- [Website and manual](https://veltrea.github.io/acid-line/)

## Screenshots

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

- **Slide (portamento):** If you play the next note so that it overlaps the previous one (legato), the pitch glides smoothly to the new note and the envelopes are not retriggered. In the MPC sequencer, lengthen the previous note until it overlaps the next one to get a slide.
- **Accent:** A note with a MIDI velocity at or above Acc. Vel (100 by default) is accented: it is louder and the filter opens. (This is an on/off switch: a note is either at or above Acc. Vel, or below it.) If you enter accented notes one after another at short intervals, such as 16th notes, the second and third notes open the filter further even though the velocity stays the same, giving the swell typical of the TB-303.
- **Below about half Accent the filter barely moves and only the level rises.** In the
  original circuit the accent voltage must exceed a diode drop and a bias voltage before it
  reaches the filter.
- Pitch bend moves the pitch by up to Bend Range semitones.
- **MIDI CC (from 0.9.1):** CC 74 Cut Off Freq, CC 71 Resonance, CC 75 Decay, CC 76 Env Mod, CC 77 Accent, CC 78 Pedal Drive. From 0.9.2 the MOD page too: CC 102 Acc. Decay, CC 103 Soft Attack, CC 104 Sweep Speed, CC 105 Acc. Sweep, CC 106 Filter Track, CC 107 Filter FM, CC 108 Muffler. Values 0 to 127 cover each knob's whole range, so a sequence can sweep the filter.
- **Loading a preset (fixed in 0.9.2):** Up to 0.9.1, loading a preset (.xpl) on the MPC left the knobs on the screen at their old values. The sound already used the loaded values, and closing and opening the plugin window showed them. From 0.9.2 the knobs change as soon as the preset is loaded.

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

## What was tested

- The accent circuit (`src/AccentSweep.h`) was compared with ngspice running the same part
  of the schematic (`spice/accent_check.py`). Over six playing patterns the largest
  difference was 0.0017 octaves (2 cents). Four accents 125 ms apart opened the filter by
  1.01, 1.23, 1.27 and 1.28 octaves (Accent and Resonance at maximum).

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

## Licence and credits

Acid Line (including the pedal, delay and reverb) is released under the MIT licence. See `LICENSE` for details.

This plugin is built on the following open-source software. See `THIRD_PARTY_LICENSES.md` and `Content/LICENSES.txt` for details.

- Open303: MIT licence (Copyright (c) 2009 Robin Schmidt)
  - including `fft4g.c`: Takuya Ooura

## Source layout

- `src/AcidLine.cpp`: the MPC plugin
- `src/AccentSweep.h`: the accent circuit
- `src/open303/`: the Open303 source this plugin is built on
- `src/Open303Engine.cpp`: compiles the Open303 sources
- `spice/`: the ngspice comparison and the list of differences from the schematic
- `test/render_line.cpp`: test tool that writes a WAV file
- `art/`: draws the screen art
- `Content/LICENSES.txt`: all licence notices (also inside the installed plugin folder)
