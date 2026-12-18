// BbdDelay.h - the analog (bucket-brigade) delay of Acid Line's delay section.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// Copied from DL BBD Delay (../bbd-delay-private, src/OliveDelay.cpp, version 1.1.0, MIT,
// veltrea), the delay in the manner of the MXR M169 Carbon Copy. The sound code (Channel::tick,
// the saturation, the BBD filter that follows the delay time, the regen and mix curves, the LFO)
// is the same; only these changed so that it fits inside a synth:
//   * one channel (the synth is mono), and the SDK's delay line, biquad and smoother are
//     written out here, so this header needs nothing but <cmath> and <vector>;
//   * the Mod Rate and Width trimmers stay at the pedal's factory settings (1 Hz, 4), and the
//     Compander and Hiss switches stay off, as in DL BBD Delay's "Classic" program.
// Each plugin keeps its own copy: no shared code.
//
//   in --+-------------------------------------------------------------+--> (+) --> out
//        |                                                             |     ^
//        +--> (+) --> sat --> BBD delay line (20 .. 600 ms) --> BBD filter -+--> x Mix (wet)
//              ^                                                 |
//              +---- x Regen <-- DC block / low cut <------------+
//
// Not from the schematic (as in DL BBD Delay): the cutoff curve of the BBD filter, the Regen
// maximum, the saturation curve and the echo level at Mix 10 are estimates.
//
// CPU: the delay time and the filter are recomputed every 16 samples and ramped in between.

#ifndef ACIDLINE_BBD_DELAY_H
#define ACIDLINE_BBD_DELAY_H

#include <cmath>
#include <vector>

namespace bbddelay {

constexpr int   kChunk      = 16;       // samples between delay-time / filter updates
constexpr float kMinDelayMs = 20.0f;
constexpr float kMaxDelayMs = 600.0f;
constexpr float kBbdStages  = 4096.0f;
constexpr float kMaxWidth   = 0.025f;   // Width 10: the delay time moves +/- 2.5 %
constexpr float kMaxRegen   = 1.12f;    // above 1 the loop gain exceeds unity
constexpr float kMinCutoff  = 700.0f;
constexpr float kMaxCutoff  = 3800.0f;
constexpr float kModRate    = 1.0f;     // Hz, the pedal's Rate trimmer at its factory setting
constexpr float kModWidth   = 4.0f;     // 0..10, the pedal's Width trimmer at its factory setting

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

// Soft clip: about linear below 0.5, levels off at +/-1.
inline float softClip(float x)
{
    x = clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

// The BBD's input headroom: linear up to about 1, levels off at +/-2.
inline float bbdSat(float x) { return 2.0f * softClip(0.5f * x); }

// Sine-like LFO in -1..1 from a phase in 0..1 (parabolic approximation, no sin()).
inline float lfoShape(float phase)
{
    const float x = 2.0f * phase - 1.0f;
    return -4.0f * x * (1.0f - std::fabs(x));
}

// Regen 0..10 -> loop gain 0..kMaxRegen; unity is reached at about 9.
inline float regenAmount(float knob)
{
    const float r = clampf(knob * 0.1f, 0.0f, 1.0f);
    return kMaxRegen * r * (0.7f + 0.3f * r);
}

// Mix 0..10 -> echo gain 0..1, a little finer at the low end.
inline float mixAmount(float knob)
{
    const float m = clampf(knob * 0.1f, 0.0f, 1.0f);
    return m * (0.5f + 0.5f * m);
}

// RBJ low-pass biquad (the same formula as the SDK's BiquadCoeffs::lowpass), direct form II
// transposed.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setLowpass(float fs, float hz, float q)
    {
        const float w = 2.0f * 3.14159265f * hz / fs;
        const float c = std::cos(w), s = std::sin(w), alpha = s / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = (1.0f - c) * 0.5f / a0; b1 = (1.0f - c) / a0; b2 = b0;
        a1 = -2.0f * c / a0;         a2 = (1.0f - alpha) / a0;
    }
    float process(float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

// One-pole smoother with a fixed time constant (the SDK's Smoother).
struct Smoother
{
    float value = 0, target = 0, coeff = 1;
    void setTime(float ms, float fs)
    {
        const float n = ms * 0.001f * fs;
        coeff = n <= 1.0f ? 1.0f : 1.0f - std::exp(-1.0f / n);
    }
    void snap(float v) { value = target = v; }
    float process()
    {
        value += coeff * (target - value);
        if (std::fabs(target - value) < 1.0e-6f) value = target;
        return value;
    }
};

class Delay
{
public:
    // Allocates the delay line: call from prepare(), never from process().
    void prepare(float fs)
    {
        fs_ = fs;
        const float maxMs = kMaxDelayMs * (1.0f + kMaxWidth) + 5.0f;
        maxDelay_ = (int)std::ceil(maxMs * 0.001f * fs_) + 4;
        int size = 16;
        while (size < maxDelay_ + 2) size <<= 1;
        buf_.assign((size_t)size, 0.0f);
        mask_ = size - 1;
        dcCoef_ = 1.0f - 2.0f * 3.14159265f * 60.0f / fs_;   // 60 Hz low cut in the loop
        if (delayMs_.target < kMinDelayMs) setParams(300.0f, 4.0f, 5.0f, false);   // before the first setParams
        delayMs_.setTime(120.0f, fs_);   // the glide when Time is turned
        width_.setTime(40.0f, fs_);
        regen_.setTime(20.0f, fs_);
        mix_.setTime(20.0f, fs_);
        reset();
    }

    void reset()
    {
        for (float& v : buf_) v = 0.0f;
        write_ = 0;
        lp1_.reset(); lp2_.reset();
        fb_ = dcX_ = dcY_ = 0.0f;
        phase_ = 0.0f;
        delayMs_.snap(delayMs_.target);
        width_.snap(width_.target);
        regen_.snap(regen_.target);
        mix_.snap(mix_.target);
        d_ = delaySamples(delayMs_.value, width_.value, phase_);
        step_ = 0.0f;
        left_ = 0;
        lastCutoff_ = -1.0f;
        updateFilter(delayMs_.value);
    }

    // Once per block: Time in ms, Regen and Mix 0..10, Mod on / off.
    void setParams(float timeMs, float regen, float mix, bool mod)
    {
        delayMs_.target = clampf(timeMs, kMinDelayMs, kMaxDelayMs);
        width_.target = mod ? kMaxWidth * kModWidth * 0.1f : 0.0f;
        regen_.target = regenAmount(regen);
        mix_.target = mixAmount(mix);
    }

    // One sample: returns the dry signal plus the echoes (the dry always passes at full level,
    // as on the pedal).
    float process(float in)
    {
        if (left_ == 0) startChunk();
        --left_;
        d_ += step_;
        const float regen = regen_.process();
        const float gWet = mix_.process();

        const float f = fb_ * regen;
        dcY_ = f - dcX_ + dcCoef_ * dcY_;
        dcX_ = f;
        buf_[(size_t)write_] = bbdSat(in + dcY_);
        write_ = (write_ + 1) & mask_;
        float wet = lp2_.process(lp1_.process(readLinear(d_)));
        if (std::fabs(wet) < 1.0e-15f) wet = 0.0f;   // no denormals while the echoes die away
        fb_ = wet;
        return in + wet * gWet;
    }

private:
    // Delay time at the end of the next 16 samples; ramp to it linearly.
    void startChunk()
    {
        float ms = 0.0f, width = 0.0f;
        for (int k = 0; k < kChunk; ++k) { ms = delayMs_.process(); width = width_.process(); }
        phase_ += kModRate / fs_ * (float)kChunk;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        step_ = (delaySamples(ms, width, phase_) - d_) / (float)kChunk;
        updateFilter(ms);
        left_ = kChunk;
    }

    float delaySamples(float ms, float width, float phase) const
    {
        return ms * (1.0f + width * lfoShape(phase)) * 0.001f * fs_;
    }

    float readLinear(float d) const
    {
        if (d < 1.0f) d = 1.0f;
        if (d > (float)maxDelay_) d = (float)maxDelay_;
        const int di = (int)d;
        const float fr = d - (float)di;
        const int i0 = (write_ - di) & mask_;
        const int i1 = (i0 - 1) & mask_;
        return buf_[(size_t)i0] + fr * (buf_[(size_t)i1] - buf_[(size_t)i0]);
    }

    // The BBD filter's cutoff follows the clock: clock = stages / (2 x delay).
    void updateFilter(float ms)
    {
        const float clock = kBbdStages / (2.0f * ms * 0.001f);
        const float fc = clampf(0.3f * clock, kMinCutoff, kMaxCutoff);
        if (std::fabs(fc - lastCutoff_) < 1.0f) return;
        lastCutoff_ = fc;
        lp1_.setLowpass(fs_, fc, 0.6f);
        lp2_.b0 = lp1_.b0; lp2_.b1 = lp1_.b1; lp2_.b2 = lp1_.b2; lp2_.a1 = lp1_.a1; lp2_.a2 = lp1_.a2;
    }

    std::vector<float> buf_;
    int mask_ = 0, maxDelay_ = 1, write_ = 0;
    Biquad lp1_, lp2_;
    Smoother delayMs_, width_, regen_, mix_;
    float fs_ = 44100.0f, fb_ = 0, dcX_ = 0, dcY_ = 0, dcCoef_ = 0.99f;
    float phase_ = 0, d_ = 1000.0f, step_ = 0, lastCutoff_ = -1.0f;
    int left_ = 0;
};

} // namespace bbddelay

#endif
