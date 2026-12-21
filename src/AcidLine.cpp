// Acid Line - an MPC instrument plugin by veltrea
//
// A monophonic acid bass synthesizer built on Open303 (Robin Schmidt, MIT
// licence), an emulation of a classic analog bass line synthesizer. Nothing in
// here plays samples.
//
// Signal flow (all inside rosic::Open303, one voice):
//
//   MIDI note --> oscillator (saw <-> square blend, 4x oversampled)
//             --> pre-filter highpass --> diode ladder filter (Cutoff, Resonance,
//                 modulated by the filter envelope: Env Mod, Decay, Accent)
//             --> anti-alias filter --> highpasses, notch --> amp envelope --> Volume
//
// Playing it from the MPC:
//   - Notes that overlap slide into each other (legato): hold the previous note
//     until the next one starts. Slide sets the glide time.
//   - A note whose velocity is at or above "Acc. Vel" is accented (louder,
//     brighter, shorter filter envelope). Accent sets how strong. The filter part
//     of the accent is the original's accent sweep circuit (AccentSweep.h): with
//     Resonance turned up the cutoff sweeps up after the note starts, and accents
//     close together rise higher each time.
//   - Pitch bend moves the pitch by up to Bend Range semitones.
//
// Open303 has its own step sequencer; it is not used here. The MPC sequencer
// plays the notes.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/smoother.h"
#include "dsp/biquad.h"

#include "open303/rosic_Open303.h"
#include "TubeScreamer.h"
#include "DS1.h"
#include "DistPlus.h"
#include "RatDSP.h"
#include "BbdDelay.h"
#include "PlateReverb.h"

#include <cmath>
#include <memory>

using namespace mpc::dsp;

namespace {

// Parameter order is permanent once users have projects: append, never reorder.
enum ParamIndex
{
    kVolume = 0,     // dB, master output. Parameter 0 is nudged by the host on load: harmless.
    kWaveform,       // 0 % = saw, 100 % = square, blends in between
    kCutoff,         // filter cutoff before the envelope, Hz
    kResonance,      // filter resonance, %
    kEnvMod,         // how far the filter envelope opens the filter, %
    kDecay,          // filter envelope decay for normal notes: time to fall to 10 %, ms
    kAccent,         // strength of accented notes, %
    kSlide,          // glide time between overlapping notes, ms
    kTune,           // tuning, cents (+-700, as the original's TUNING knob)
    kFilter,         // filter type: Diode (the original model), LP 24, LP 18, LP 12
    kAccentVel,      // velocity at or above which a note is accented
    kAmpDecay,       // amplitude envelope decay, ms
    kAmpSustain,     // amplitude envelope sustain level, dB (-60 = notes die away)
    kAmpRelease,     // amplitude envelope release after note-off, ms (lowest = the original's 16 ms end)
    kBendRange,      // pitch bend range, semitones
    kFeedbackHpf,    // highpass inside the filter's resonance loop, Hz
    // Added 2026-12-17: the well-known modifications of the original (Devil Fish style).
    kAccentDecay,    // filter envelope decay for accented notes: time to fall to 10 %, ms (original: 200)
    kSoftAttack,     // amp attack of normal notes, ms (original: 3)
    kSweepSpeed,     // accent sweep speed: Slow, Norm (original), Fast
    kAccentSweep,    // accent sweep circuit Off / On (original: On)
    kFilterTrack,    // the note's pitch moves the cutoff, % (original: 0)
    kFilterFm,       // the VCA output moves the cutoff, % (original: 0)
    kOverdrive,      // oscillator level into the filter, dB (original: 0)
    kMuffler,        // soft clipping of the VCA output: Off (original), Soft, Hard
    // A pedal after the synth, before Volume: a TS9 (TubeScreamer.h, copied from Green Nine),
    // a DS-1 (DS1.h, copied from Orange DS) or a Distortion+ (DistPlus.h, copied from Mustard
    // Dist) or a RAT (RatDSP.h, computed here from the RAT schematics). The three knobs work on
    // whichever is chosen.
    kPedal,          // Off / TS9 / DS-1 / Dist+ / RAT (default Off: the synth as before)
    kPedalDrive,     // the pedal's Drive (TS9), Dist (DS-1) or Distortion (Dist+) knob, 0..10
    kPedalTone,      // the pedal's Tone knob, 0..10 (10 = brightest); the Dist+ has none
    kPedalLevel,     // the pedal's Level, dB
    // A delay after the pedal (BbdDelay.h, copied from DL BBD Delay: the Carbon Copy type).
    kDelayOn,        // Off / On (default Off)
    kDelayTime,      // ms, 20..600
    kDelayRegen,     // feedback, 0..10 (above about 9: self-oscillation)
    kDelayMix,       // echo level, 0..10 (the dry signal always passes)
    kDelayMod,       // the pedal's MOD button: a slow wobble of the delay time
    // A plate reverb after the delay (PlateReverb.h, copied from Obsidian Stack's Plate), with a
    // long pre-delay so the bass line stays dry and the reverb comes in behind it.
    kRevOn,          // Off / On (default Off)
    kRevPre,         // pre-delay, ms, 0..500
    kRevDecay,       // s to fall 60 dB, 0.5..8
    kRevTone,        // 0..10: the high end of the tail (loop low-pass 2 kHz .. 12 kHz)
    kRevMix,         // 0..10: reverb level; 10 = about 3 dB below the dry sound
    // Two knobs for the pedal section (asked for by players who put a distortion after a 303).
    kPedalMix,       // %, 0..100: the pedal mixed with the synth's own sound; 100 = pedal only
    kPedalLow,       // 0..10: the synth's own low end (below about 120 Hz) added back after the
                     // pedal, which thins the bass; 10 = as much low end as the synth has
    kNumParams
};

// Filter choices and the matching rosic::TeeBeeFilter modes.
const int kFilterModes[] = {
    rosic::TeeBeeFilter::TB_303, rosic::TeeBeeFilter::LP_24,
    rosic::TeeBeeFilter::LP_18,  rosic::TeeBeeFilter::LP_12,
};

} // namespace

class AcidLine : public mpc::Plugin
{
public:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "Acid Line";
        info.vendor       = "veltrea";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);   // must match plugin.json "uid"
        info.version      = 900;
        info.isInstrument = true;
        info.numInputs    = 0;
        info.numOutputs   = 2;
        return info;
    }

    AcidLine() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        addParam(floatParam("vol",     "Volume",      -40.0f, 6.0f, -6.0f, "dB", 1));
        addParam(floatParam("wave",    "Waveform",    0.0f, 100.0f, 85.0f, "%", 0));
        addParam(logParam  ("cutoff",  "Cutoff",      314.0f, 2394.0f, 500.0f, "Hz", 0));
        addParam(floatParam("reso",    "Resonance",   0.0f, 100.0f, 50.0f, "%", 0));
        addParam(floatParam("envmod",  "Env Mod",     0.0f, 100.0f, 25.0f, "%", 0));
        addParam(logParam  ("decay",   "Decay",       30.0f, 3000.0f, 400.0f, "ms", 0));
        addParam(floatParam("accent",  "Accent",      0.0f, 100.0f, 50.0f, "%", 0));
        addParam(floatParam("slide",   "Slide",       0.0f, 500.0f, 60.0f, "ms", 0, 0.5f));
        addParam(floatParam("tune",    "Tune",        -700.0f, 700.0f, 0.0f, "ct", 0));
        addParam(choiceParam("filter", "Filter",      {"Diode", "LP 24", "LP 18", "LP 12"}, 0));
        addParam(intParam  ("accvel",  "Acc. Vel",    1, 127, 100));
        addParam(logParam  ("ampdec",  "Amp Decay",   50.0f, 5000.0f, 1500.0f, "ms", 0));
        addParam(floatParam("ampsus",  "Amp Sustain", -60.0f, 0.0f, -60.0f, "dB", 1));
        addParam(logParam  ("amprel",  "Amp Release", 0.5f, 1000.0f, 1.0f, "ms", 1));
        addParam(intParam  ("bend",    "Bend Range",  0, 12, 2, "st"));
        addParam(logParam  ("fbhpf",   "FB HPF",      10.0f, 500.0f, 150.0f, "Hz", 0));
        addParam(logParam  ("accdec",  "Acc. Decay",  30.0f, 3000.0f, 200.0f, "ms", 0));
        addParam(logParam  ("softatk", "Soft Attack", 0.3f, 30.0f, 3.0f, "ms", 1));
        addParam(choiceParam("sweep",  "Sweep Speed", {"Slow", "Norm", "Fast"}, 1));
        addParam(choiceParam("accsw",  "Acc. Sweep",  {"Off", "On"}, 1));
        addParam(floatParam("track",   "Filter Track", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam("ffm",     "Filter FM",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam("drive",   "Overdrive",   -24.0f, 36.0f, 0.0f, "dB", 1));
        addParam(choiceParam("muffler","Muffler",     {"Off", "Soft", "Hard"}, 0));
        addParam(choiceParam("pedal",  "Pedal",       {"Off", "TS9", "DS-1", "Dist+", "RAT"}, 0));
        addParam(floatParam("pdrive",  "Pedal Drive", 0.0f, 10.0f, 5.0f, "", 1));
        addParam(floatParam("ptone",   "Pedal Tone",  0.0f, 10.0f, 5.0f, "", 1));
        addParam(floatParam("plevel",  "Pedal Level", -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(choiceParam("delay",  "Delay",       {"Off", "On"}, 0));
        addParam(logParam("dtime",     "Delay Time",  20.0f, 600.0f, 300.0f, "ms", 0));
        addParam(floatParam("dregen",  "Delay Regen", 0.0f, 10.0f, 4.0f, "", 1));
        addParam(floatParam("dmix",    "Delay Mix",   0.0f, 10.0f, 5.0f, "", 1));
        addParam(choiceParam("dmod",   "Delay Mod",   {"Off", "On"}, 0));
        addParam(choiceParam("reverb", "Reverb",      {"Off", "On"}, 0));
        addParam(floatParam("rpre",    "Rev PreDelay", 0.0f, 500.0f, 150.0f, "ms", 0));
        addParam(logParam("rdecay",    "Rev Decay",   0.5f, 8.0f, 2.5f, "s", 1));
        addParam(floatParam("rtone",   "Rev Tone",    0.0f, 10.0f, 5.0f, "", 1));
        addParam(floatParam("rmix",    "Rev Mix",     0.0f, 10.0f, 5.0f, "", 1));
        addParam(floatParam("pmix",    "Pedal Mix",   0.0f, 100.0f, 100.0f, "%", 0));
        addParam(floatParam("plow",    "Pedal Low",   0.0f, 10.0f, 0.0f, "", 1));

        if (numParams() != kNumParams) mpc::log("AcidLine: parameter count mismatch (%d vs %d)", numParams(), (int)kNumParams);

        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> overrides)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& o : overrides) v[(size_t)o.first] = o.second;
            addProgram(name, std::move(v));
        };
        // Levels: every program plays the same 16-step line (test/render_line.cpp) at about
        // -21 dBFS RMS with its peaks below -1 dBFS.
        program("Classic Acid", {{kWaveform, 0}, {kCutoff, 500}, {kResonance, 60}, {kEnvMod, 40}, {kDecay, 400},
                                 {kAccent, 60}, {kVolume, -10}});
        program("Saw Squelch",  {{kWaveform, 0}, {kCutoff, 400}, {kResonance, 85}, {kEnvMod, 70}, {kDecay, 300},
                                 {kAccent, 100}, {kVolume, -13}});
        program("Square Bass",  {{kWaveform, 100}, {kCutoff, 600}, {kResonance, 30}, {kEnvMod, 15}, {kVolume, -9}});
        program("Deep Sub",     {{kWaveform, 0}, {kCutoff, 314}, {kResonance, 20}, {kEnvMod, 10}, {kDecay, 1200},
                                 {kFilter, 1}, {kVolume, -10.5f}});
        program("Screamer",     {{kWaveform, 40}, {kCutoff, 700}, {kResonance, 95}, {kEnvMod, 90}, {kAccent, 100},
                                 {kDecay, 250}, {kVolume, -11.5f}});
        program("Long Note",    {{kWaveform, 0}, {kAmpSustain, -6}, {kDecay, 1500}, {kEnvMod, 40},
                                 {kAmpRelease, 80}, {kVolume, -10}});
        // Self-resonant filter, no Env Mod, Accent and Resonance up: accents close together
        // leave charge in C13 and rise higher each time (the original's accent sweep).
        program("Accent Build", {{kWaveform, 0}, {kCutoff, 314}, {kResonance, 100}, {kEnvMod, 0}, {kDecay, 200},
                                 {kAccent, 100}, {kVolume, -12}});

        // Open303 builds its wavetables (with an FFT) in its constructor: do it here, not in process().
        core_.reset(new rosic::Open303());
        core_->setVolume(0.0);   // the Volume parameter is applied by this plugin, smoothed
        // Fixed values of the original (see README): accented notes' filter envelope falls to
        // 10 % in 200 ms; the filter envelope of normal notes rises in 3 ms.
        core_->setNormalAttack(3.0);
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 44100.0;
        core_->setSampleRate(sampleRate_);
        applied_.valid = false;
        sleepAfter_ = (int)(0.2 * sampleRate_);
        volume_.setTime(10.0f, sampleRate_);
        ts_.prepare(sampleRate_);
        ts_.setModel(true);   // TS9
        ds_.prepare(sampleRate_);
        dp_.prepare(sampleRate_);
        rat_.prepare(sampleRate_);
        {
            const auto lc = BiquadCoeffs::lowpass(sampleRate_, 120.0f, 0.5412f);
            const auto lc2 = BiquadCoeffs::lowpass(sampleRate_, 120.0f, 1.3066f);
            lowLp1_.setCoeffs(lc); lowLp2_.setCoeffs(lc2);
        }
        delay_.prepare((float)sampleRate_);
        reverb_.prepare(sampleRate_);
        tsDrive_ = tsTone_ = -1.0f;
        tsSmooth_ = 1.0f - std::exp(-1.0f / (0.010f * (float)sampleRate_));
        volume_.snap(dbToGain(get(kVolume)));
    }

    void reset() override
    {
        core_->allNotesOff();
        core_->setPitchBend(0.0);
        bend_ = 0.0f;
        for (bool& h : held_) h = false;
        heldCount_ = 0;
        silentSamples_ = 0;
        asleep_ = true;
        volume_.snap(dbToGain(get(kVolume)));
        ts_.reset();
        ds_.reset();
        dp_.reset();
        rat_.reset();
        lowLp1_.reset(); lowLp2_.reset();
        delay_.reset();
        reverb_.reset();
    }

    // The framework's internalLoadState() sets the values from a preset (.xpl) or a project but
    // does not tell the host. Without these the MPC's knobs keep showing the old values until
    // the plugin window is closed and opened again. Acid Line keeps no extra state, so both
    // hooks only tell the host about every parameter.
    void loadExtraState(const uint8_t* /*data*/, size_t /*size*/) override
    {
        for (int k = 0; k < numParams(); ++k) notifyHostParameterChanged(k);
    }

    void stateLoadedWithoutExtra() override
    {
        for (int k = 0; k < numParams(); ++k) notifyHostParameterChanged(k);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        float* L = ctx.outputs[0];
        float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        const int n = ctx.numFrames;

        applySettings();

        volume_.setTarget(dbToGain(get(kVolume)));
        const float tsLevelTarget = updatePedal();
        const float revMixTarget = updateDelayReverb();
        pedalMixTarget_ = mpc::clamp(get(kPedalMix), 0.0f, 100.0f) * 0.01f;
        pedalLowTarget_ = mpc::clamp(get(kPedalLow), 0.0f, 10.0f) * 0.1f;
        int ev = 0;
        for (int i = 0; i < n; ++i)
        {
            while (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset <= i)
                handleMidi(ctx.midi[ev++]);
            const float g = volume_.process();
            float x = 0.0f;
            if (!asleep_)
            {
                x = (float)core_->getSample();
                // Open303 never stops computing on its own. Once no key is held and the
                // output has stayed below -120 dB for 0.2 s, stop calling it: this saves
                // CPU and keeps decaying filter states from running into denormals.
                if (heldCount_ == 0 && std::fabs(x) < 1e-6f)
                {
                    if (++silentSamples_ >= sleepAfter_) { asleep_ = true; x = 0.0f; }
                }
                else
                {
                    silentSamples_ = 0;
                }
            }
            if (pedal_ != 0)
            {
                const float dry = x;
                tsLevel_ += tsSmooth_ * (tsLevelTarget - tsLevel_);
                pedalMix_ += tsSmooth_ * (pedalMixTarget_ - pedalMix_);
                pedalLow_ += tsSmooth_ * (pedalLowTarget_ - pedalLow_);
                if (pedal_ == 1)
                    x = (float)ts_.process((greennine::real)(x * kTsVoltsIn)) * kTsUnitsOut * tsLevel_ * kTsMakeup;
                else if (pedal_ == 2)
                    x = (float)ds_.process((orangeds::real)(x * kDsVoltsIn)) * tsLevel_ * kDsMakeup;
                else if (pedal_ == 3)
                    x = (float)dp_.process((mustarddist::real)(x * kDpIn)) * tsLevel_ * kDpMakeup;
                else
                    x = (float)rat_.process((ratdist::real)(dry * kDsVoltsIn)) * tsLevel_ * kRatMakeup;
                // Mix with the synth's own sound, then add back its low end.
                x = dry + (x - dry) * pedalMix_;
                x += lowLp2_.process(lowLp1_.process(dry)) * pedalLow_;
            }
            if (delayOn_) x = delay_.process(x);
            float l = x, r = x;
            if (revOn_)
            {
                revMix_ += tsSmooth_ * (revMixTarget - revMix_);
                float wl, wr;
                reverb_.process(x, wl, wr);
                l += wl * revMix_;
                r += wr * revMix_;
            }
            l *= g; r *= g;
            if (std::fabs(l) < 1e-20f) l = 0.0f;   // decaying tails would otherwise reach denormals
            if (std::fabs(r) < 1e-20f) r = 0.0f;
            L[i] = l;
            if (R) R[i] = r;
        }
        while (ev < ctx.numMidiEvents) handleMidi(ctx.midi[ev++]);
    }

private:
    static constexpr char kUid[5] = "VKin";

    // The TS section. Open303's output peaks at about 2-3 (+6..+10 dBFS before Volume);
    // kTsVoltsIn turns that into about 1-1.5 V at the pedal's input, a hot line level.
    // kTsUnitsOut is Green Nine's 0.5: volts at the pedal's output back to digital.
    static constexpr float kTsVoltsIn = 0.5f;
    static constexpr float kTsUnitsOut = 0.5f;
    // Fixed make-up gain after the pedal (+9 dB): with Drive 5 and TS Level 0 dB, turning
    // TS on keeps about the same loudness (measured with test/render_line.cpp on three
    // patterns: -8.3, -9.4 and -9.3 dB without it).
    static constexpr float kTsMakeup = 2.8f;
    // The DS-1: same input level as the TS9; Orange DS's output scale is 1.0. kDsMakeup does
    // for it what kTsMakeup does for the TS9 (Dist 5, Pedal Level 0 dB: about the same
    // loudness as Off; measured with test/render_line.cpp on three patterns: -6.1, -7.5 and
    // -10.0 dB without it).
    static constexpr float kDsVoltsIn = 0.5f;
    static constexpr float kDsMakeup = 2.5f;
    // The Distortion+: Mustard Dist takes 1.0 digital = InScale volts, so divide it out to give
    // the same 0.5 V per unit; its output is in volts. Make-up measured as above (-6.8, -8.5
    // and -9.4 dB without it at Distortion 5).
    static constexpr double kDpIn = 0.5 / mustarddist::c::InScale;
    static constexpr float kDpMakeup = 2.6f;
    mustarddist::Channel dp_;
    // The RAT: 0.5 V per unit like the others; its output is in volts. It is about 3 dB louder
    // than Off at Distortion 5, so it is turned down (0.7) to match.
    static constexpr float kRatMakeup = 0.7f;
    ratdist::Channel rat_;
    // Pedal Mix and Pedal Low.
    Biquad lowLp1_, lowLp2_;   // 120 Hz low-pass (4 poles) of the synth's own sound
    float pedalMix_ = 1.0f, pedalLow_ = 0.0f, pedalMixTarget_ = 1.0f, pedalLowTarget_ = 0.0f;
    bbddelay::Delay delay_;
    platereverb::Reverb reverb_;
    bool  delayOn_ = false, revOn_ = false;
    float revMix_ = 0.0f;

    // Once per block: the delay's and the reverb's knobs. Returns the reverb level.
    float updateDelayReverb()
    {
        const bool dOn = mpc::clamp(getInt(kDelayOn), 0, 1) == 1;
        if (dOn && !delayOn_) delay_.reset();   // no old echoes when it is switched on
        delayOn_ = dOn;
        delay_.setParams(get(kDelayTime), get(kDelayRegen), get(kDelayMix),
                         mpc::clamp(getInt(kDelayMod), 0, 1) == 1);
        const bool rOn = mpc::clamp(getInt(kRevOn), 0, 1) == 1;
        if (rOn && !revOn_) { reverb_.reset(); revMix_ = 0.0f; }
        revOn_ = rOn;
        const float tone = mpc::clamp(get(kRevTone), 0.0f, 10.0f) * 0.1f;
        reverb_.setParams(get(kRevPre), mpc::clamp(get(kRevDecay), 0.5f, 8.0f),
                          2000.0f * std::pow(6.0f, tone));
        // Audio taper, as Obsidian Stack's Reverb knob: 10 = 1.0, 5 = about 0.18.
        const float m = mpc::clamp(get(kRevMix), 0.0f, 10.0f) * 0.1f;
        return std::pow(m, 2.5f);
    }
    greennine::Channel ts_;
    orangeds::Channel ds_;
    int   pedal_ = 0;          // 0 Off, 1 TS9, 2 DS-1, 3 Dist+
    float tsDrive_ = -1.0f, tsTone_ = -1.0f, tsLevel_ = 1.0f;
    float tsSmooth_ = 0.001f;

    // Once per block: pass the pedal's knobs on (setDrive and setTone use pow()).
    // Returns the Level gain to move towards.
    float updatePedal()
    {
        const int pedal = mpc::clamp(getInt(kPedal), 0, 4);
        if (pedal != pedal_) { ts_.reset(); ds_.reset(); dp_.reset(); rat_.reset(); lowLp1_.reset(); lowLp2_.reset(); }   // start the chosen pedal from rest
        pedal_ = pedal;
        const float drive = mpc::clamp(get(kPedalDrive), 0.0f, 10.0f) * 0.1f;
        const float tone = mpc::clamp(get(kPedalTone), 0.0f, 10.0f) * 0.1f;
        if (drive != tsDrive_) { tsDrive_ = drive; ts_.setDrive(drive); ds_.setDist(drive); dp_.setGain(drive); rat_.setDist(drive); }
        if (tone != tsTone_)   { tsTone_ = tone;   ts_.setTone(tone);   ds_.setTone(tone); rat_.setTone(tone); }
        const float level = dbToGain(mpc::clamp(get(kPedalLevel), -24.0f, 12.0f));
        ts_.setVolume((double)(kTsUnitsOut * level));   // as Green Nine: where the output buffer clips
        return level;
    }
    static constexpr double kLn10 = 2.302585092994046;

    // The values last handed to Open303, so a setter runs only when a value changes.
    struct Applied
    {
        bool valid = false;
        float wave = 0, cutoff = 0, reso = 0, envMod = 0, decay = 0, accent = 0, slide = 0, tune = 0;
        float ampDecay = 0, ampSustain = 0, ampRelease = 0, fbHpf = 0;
        float accDecay = 0, softAttack = 0, track = 0, ffm = 0, drive = 0;
        int filter = -1, sweep = -1, accSweep = -1, muffler = -1;
    } applied_;

    static bool changed(float& last, float now, bool force)
    {
        if (!force && last == now) return false;
        last = now;
        return true;
    }

    void applySettings()
    {
        rosic::Open303& c = *core_;
        const bool f = !applied_.valid;
        applied_.valid = true;

        float v;
        v = mpc::clamp(get(kWaveform), 0.0f, 100.0f);
        if (changed(applied_.wave, v, f)) c.setWaveform(v * 0.01);
        v = mpc::clamp(get(kCutoff), 314.0f, 2394.0f);
        if (changed(applied_.cutoff, v, f)) c.setCutoff(v);
        v = mpc::clamp(get(kResonance), 0.0f, 100.0f);
        if (changed(applied_.reso, v, f)) c.setResonance(v);
        v = mpc::clamp(get(kEnvMod), 0.0f, 100.0f);
        if (changed(applied_.envMod, v, f)) c.setEnvMod(v);
        v = mpc::clamp(get(kDecay), 30.0f, 3000.0f);
        if (changed(applied_.decay, v, f)) c.setDecay(v / kLn10);   // time to 10 % -> time constant
        v = mpc::clamp(get(kAccent), 0.0f, 100.0f);
        if (changed(applied_.accent, v, f)) c.setAccent(v);
        v = mpc::clamp(get(kSlide), 0.0f, 500.0f);
        if (changed(applied_.slide, v, f)) c.setSlideTime(v);
        v = mpc::clamp(get(kTune), -700.0f, 700.0f);
        if (changed(applied_.tune, v, f)) c.setTuning(440.0 * std::pow(2.0, v / 1200.0));
        v = mpc::clamp(get(kAmpDecay), 50.0f, 5000.0f);
        if (changed(applied_.ampDecay, v, f)) c.setAmpDecay(v);
        v = mpc::clamp(get(kAmpSustain), -60.0f, 0.0f);
        if (changed(applied_.ampSustain, v, f)) c.setAmpSustain(v);
        v = mpc::clamp(get(kAmpRelease), 0.5f, 1000.0f);
        if (changed(applied_.ampRelease, v, f))
        {
            c.setAmpRelease(v);
            c.setClassicGateEnd(v <= 1.0f);   // at its lowest: 8 ms hold + 8 ms fade, as the original
        }
        v = mpc::clamp(get(kFeedbackHpf), 10.0f, 500.0f);
        if (changed(applied_.fbHpf, v, f)) c.setFeedbackHighpass(v);
        v = mpc::clamp(get(kAccentDecay), 30.0f, 3000.0f);
        if (changed(applied_.accDecay, v, f)) c.setAccentDecay(v / kLn10);   // time to 10 % -> time constant
        v = mpc::clamp(get(kSoftAttack), 0.3f, 30.0f);
        if (changed(applied_.softAttack, v, f)) c.setSoftAttack(v);
        v = mpc::clamp(get(kFilterTrack), 0.0f, 100.0f);
        if (changed(applied_.track, v, f)) c.setFilterTracking(v * 0.01);
        v = mpc::clamp(get(kFilterFm), 0.0f, 100.0f);
        if (changed(applied_.ffm, v, f)) c.setFilterFM(v * 0.01);
        // Overdrive (parameter 22) is kept so saved projects still load, but it no longer
        // changes the sound: Open303's filter is linear, so it only made the output louder
        // until it clipped. The TS section (parameters 24-27) is the overdrive now.
        const int sweep = mpc::clamp(getInt(kSweepSpeed), 0, 2);
        if (f || sweep != applied_.sweep) { applied_.sweep = sweep; c.setSweepSpeed(sweep); }
        const int accSweep = mpc::clamp(getInt(kAccentSweep), 0, 1);
        if (f || accSweep != applied_.accSweep) { applied_.accSweep = accSweep; c.setAccentSweepOn(accSweep == 1); }
        const int muffler = mpc::clamp(getInt(kMuffler), 0, 2);
        if (f || muffler != applied_.muffler) { applied_.muffler = muffler; c.setMuffler(muffler); }

        const int filter = mpc::clamp(getInt(kFilter), 0, 3);
        if (f || filter != applied_.filter)
        {
            applied_.filter = filter;
            c.filter.setMode(kFilterModes[filter]);
        }

        c.setPitchBend(bend_ * (float)mpc::clamp(getInt(kBendRange), 0, 12));
    }

    void handleMidi(const mpc::MidiEvent& e)
    {
        rosic::Open303& c = *core_;
        if (e.isNoteOn())
        {
            // Open303 accents notes with velocity >= 100; map our threshold onto that.
            const bool accent = e.velocity() >= mpc::clamp(getInt(kAccentVel), 1, 127);
            c.noteOn(e.note(), accent ? 127 : 64, 0.0);
            setHeld(e.note(), true);
            asleep_ = false;
            silentSamples_ = 0;
        }
        else if (e.isNoteOff())
        {
            c.noteOn(e.note(), 0, 0.0);
            setHeld(e.note(), false);
        }
        else if (e.isPitchBend())
        {
            bend_ = (float)e.pitchBend() / 8192.0f;
            c.setPitchBend(bend_ * (float)mpc::clamp(getInt(kBendRange), 0, 12));
        }
        else if (e.isAllNotesOff())
        {
            c.allNotesOff();
            for (bool& h : held_) h = false;
            heldCount_ = 0;
        }
        else if (e.isController())
        {
            // MIDI CC moves the main knobs, so a sequence can sweep the filter.
            // The value 0..127 covers the knob's whole range. It takes effect from the next block.
            int p = -1;
            switch (e.controller())
            {
                case 74: p = kCutoff;    break;   // CC 74: Cutoff (brightness, the usual filter CC)
                case 71: p = kResonance; break;   // CC 71: Resonance
                case 75: p = kDecay;     break;   // CC 75: Decay
                case 76: p = kEnvMod;    break;   // CC 76: Env Mod
                case 77: p = kAccent;    break;   // CC 77: Accent
                case 78: p = kPedalDrive; break;  // CC 78: Pedal Drive
                // The MOD page, in screen order. CC 102..119 are free in the MIDI standard,
                // so no other device gives them a fixed meaning. Switches split 0..127 evenly.
                case 102: p = kAccentDecay; break; // CC 102: Acc. Decay
                case 103: p = kSoftAttack;  break; // CC 103: Soft Attack
                case 104: p = kSweepSpeed;  break; // CC 104: Sweep Speed (Slow / Norm / Fast)
                case 105: p = kAccentSweep; break; // CC 105: Acc. Sweep (Off / On)
                case 106: p = kFilterTrack; break; // CC 106: Filter Track
                case 107: p = kFilterFm;    break; // CC 107: Filter FM
                case 108: p = kMuffler;     break; // CC 108: Muffler (Off / Soft / Hard)
                default: break;
            }
            if (p == kSweepSpeed || p == kMuffler)
            {
                // Three positions: 0..42, 43..85, 86..127 (equal thirds of the CC range).
                const int pos = mpc::clamp(e.controllerValue() * 3 / 128, 0, 2);
                setNormalised(p, (float)pos * 0.5f);
            }
            else if (p >= 0) setNormalised(p, (float)e.controllerValue() / 127.0f);
        }
    }

    void setHeld(int note, bool on)
    {
        if (note < 0 || note > 127 || held_[note] == on) return;
        held_[note] = on;
        heldCount_ += on ? 1 : -1;
    }

    std::unique_ptr<rosic::Open303> core_;
    double sampleRate_ = 44100.0;
    float bend_ = 0.0f;     // -1..1
    bool held_[128] = {};   // keys currently held
    int heldCount_ = 0;
    int silentSamples_ = 0;
    int sleepAfter_ = 8820;
    bool asleep_ = true;    // Open303 is not being computed (nothing to hear)
    Smoother volume_;
};

MPC_PLUGIN_ENTRY(AcidLine)
