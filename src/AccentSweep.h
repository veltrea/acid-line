// AccentSweep.h - the accent sweep circuit of a classic analog bass line synthesizer,
// computed from its component values. Part of Acid Line (MIT licence, veltrea).
//
// What it models (service notes, main board, page 5):
//
//   MEG --(accent switch)--> VR7 Accent 50k(B) --wiper--> D24 --> R46 47k --> A
//   A = pin 1 of the second gang of VR4 Resonance 50k(B); its pin 3 goes to C13 1uF (to ground);
//   its wiper W --> R72 100k --> Q10 base; Q10 base --> R71 2.2k --> the bias of Q9 (VQ9).
//
// The current through R72 moves the base of Q10, and Q10/Q11 turn that voltage into the filter's
// cutoff exponentially: one octave per Vt*ln(2) = 17.9 mV across R71.
//
// Why it matters: with Resonance turned up, the wiper sits near C13, so the accent pulse has to charge
// C13 through 47k + 50k. The cutoff then sweeps up after the start of the note ("wow"). C13 can only
// charge through D24 and empties slowly through R72 (about 0.1 to 0.15 s), so accents that come close
// together start from the charge the last one left and rise higher each time.
//
// Values that are not printed on the schematic are listed in spice/回路図と違う所.md.

#pragma once

#include <cmath>

namespace acid {

class AccentSweep
{
public:
    // Component values from the schematic.
    static constexpr double kPot    = 50e3;     // VR7 and VR4 (both 50k, B = linear taper)
    static constexpr double kR46    = 47e3;
    static constexpr double kR72    = 100e3;
    static constexpr double kR71    = 2.2e3;
    static constexpr double kC13    = 1e-6;
    // D24, 1N4148 (the usual SPICE model).
    static constexpr double kIs     = 2.52e-9;
    static constexpr double kN      = 1.752;
    // Not printed on the schematic (see spice/回路図と違う所.md).
    static constexpr double kVt     = 0.025852;  // thermal voltage at 300 K
    static constexpr double kVq9    = 3.32;      // bias of Q9: 5.333 V * 10k/(10k+10k) + one Vbe
    static constexpr double kMegPeak = 8.6;      // peak of the MEG output, from Open303's measured Env Mod range

    void setSampleRate(double fs) { dt_ = 1.0 / (fs > 0.0 ? fs : 44100.0); }

    /** Scales C13 (the Sweep Speed switch of the well-known Devil Fish modification):
    1 = the original, smaller = faster sweep, larger = slower sweep. */
    void setCapScale(double k) { c13_ = kC13 * (k > 0.01 ? k : 0.01); }

    // accent and resonance: knob positions, 0..1.
    void setControls(double accent, double resonance)
    {
        k_ = clamp01(accent);
        r_ = clamp01(resonance);
        const double rs = kPot * k_ * (1.0 - k_);          // output resistance of the Accent pot's wiper
        rSeries_ = rs + kR46 + kPot * r_;                  // wiper of VR7 .. D24 .. R46 .. pin 1 .. wiper of VR4
        const double r2 = kPot * (1.0 - r_);               // wiper of VR4 .. C13
        g2_ = 1.0 / (r2 > 1.0 ? r2 : 1.0);
    }

    void reset()
    {
        vc_ = kVq9;   // with no accent, C13 rests at the bias of Q9
        vw_ = kVq9;
        vd_ = 0.4;
    }

    // megVolts: the MEG output in volts while an accented note is held, 0 otherwise.
    // Returns the cutoff change in octaves.
    double process(double megVolts)
    {
        const double vs  = k_ * megVolts;                  // VR7 wiper, open circuit
        const double gl  = 1.0 / (kR72 + kR71);            // W to the bias of Q9
        const double a   = dt_ * g2_ / c13_;               // backward Euler step of C13
        const double geff = g2_ / (1.0 + a);
        const double gt  = geff + gl;
        const double vw0 = (geff * vc_ + gl * kVq9) / gt;  // W with D24 not conducting
        const double rtot = rSeries_ + 1.0 / gt;

        double i = 0.0;
        if (vs - vw0 > 0.0)
        {
            // Solve Is*(exp(Vd/(n*Vt)) - 1) = (vs - Vd - vw0) / rtot for the voltage across D24.
            const double nvt = kN * kVt;
            double vd = vd_;
            const double hi = vs - vw0;
            if (vd > hi) vd = hi;
            if (vd < 0.0) vd = 0.0;
            for (int it = 0; it < 8; ++it)
            {
                const double e  = std::exp(vd / nvt);
                const double f  = kIs * (e - 1.0) - (hi - vd) / rtot;
                const double fp = kIs * e / nvt + 1.0 / rtot;
                double step = f / fp;
                if (step > 0.1) step = 0.1;
                if (step < -0.1) step = -0.1;
                vd -= step;
                if (vd < 0.0) vd = 0.0;
                if (vd > hi) vd = hi;
                if (std::fabs(step) < 1e-9) break;
            }
            vd_ = vd;
            i = (hi - vd) / rtot;
        }

        vw_ = (i + geff * vc_ + gl * kVq9) / gt;
        vc_ = (vc_ + a * vw_) / (1.0 + a);

        // Current through R72 + R71 into the bias of Q9; the part across R71 moves Q10's base.
        const double dvBase = kR71 * (vw_ - kVq9) / (kR72 + kR71);
        return dvBase / (kVt * 0.69314718055994531);
    }

    double wiperVolts() const { return vw_; }

private:
    static double clamp01(double x) { return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x); }

    double dt_ = 1.0 / 44100.0;
    double k_ = 0.5, r_ = 0.5;
    double rSeries_ = kR46, g2_ = 1.0 / 25e3;
    double vc_ = kVq9, vw_ = kVq9, vd_ = 0.4;
    double c13_ = kC13;
};

} // namespace acid
