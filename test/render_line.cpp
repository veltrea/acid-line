// Renders a 16th-note bass line through the Open303 core with the plugin's fixed settings,
// for listening and level checks. Not part of the plugin.
//   c++ -O2 -std=c++17 -I ../src render_line.cpp ../src/Open303Engine.cpp -o render_line
//   ./render_line out.wav wave cutoff reso envmod decay accent [x filterMode ampSustainDb ampReleaseMs]
#include "open303/rosic_Open303.h"
#include "TubeScreamer.h"
#include "DS1.h"
#include "DistPlus.h"
#include "RatDSP.h"
#include "BbdDelay.h"
#include "PlateReverb.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <cstdint>

static void wav(const char* path, const std::vector<float>& x, int fs)
{
    FILE* f = std::fopen(path, "wb");
    auto u32 = [f](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [f](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + (uint32_t)x.size() * 2); std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16); u16(1); u16(1); u32(fs); u32(fs * 2); u16(2); u16(16);
    std::fwrite("data", 1, 4, f); u32((uint32_t)x.size() * 2);
    for (float s : x) { int v = (int)std::lrint(std::fmax(-1.f, std::fmin(1.f, s)) * 32767); u16((uint16_t)(int16_t)v); }
    std::fclose(f);
}

int main(int argc, char** argv)
{
    if (argc < 8) { std::fprintf(stderr, "usage: out.wav wave cutoff reso envmod decay accent [classicEnd]\n"); return 1; }
    const int fs = 44100;
    rosic::Open303 c;
    c.setSampleRate(fs);
    c.setVolume(0.0);
#ifndef OLD
    c.setAccentDecay(200.0 / 2.302585);
    c.setNormalAttack(3.0);
    c.setAmpDecay(1500.0);
#endif
    c.setAmpSustain(-60.0);
    c.setWaveform(std::atof(argv[2]) * 0.01);
    c.setCutoff(std::atof(argv[3]));
    c.setResonance(std::atof(argv[4]));
    c.setEnvMod(std::atof(argv[5]));
#ifndef OLD
    c.setDecay(std::atof(argv[6]) / 2.302585);
#else
    c.setDecay(std::atof(argv[6]));
#endif
    c.setAccent(std::atof(argv[7]));
    c.setSlideTime(60.0);
    const double ampRel = argc > 11 ? std::atof(argv[11]) : 1.0;
    c.setAmpRelease(ampRel);
    if (argc > 9) c.filter.setMode(std::atoi(argv[9]));
    if (argc > 10) c.setAmpSustain(std::atof(argv[10]));
#ifndef OLD
    c.setClassicGateEnd(ampRel <= 1.0);
    // Overdrive in dB from the environment (DRIVE_DB=12), so the argument list stays the same.
    if (const char* v = std::getenv("OUT_DB")) c.setVolume(std::atof(v));   // keeps the WAV from clipping
    if (const char* d = std::getenv("DRIVE_DB")) c.setOverdrive(std::pow(10.0, std::atof(d) / 20.0));
#endif
    // 16 steps at 125 BPM: note offset from 36, accent, slide (slide = hold into the next step)
    struct Step { int n; bool acc, slide, rest; };
    const Step pat[16] = {
        {0,0,0,0},{0,1,0,0},{12,0,1,0},{0,0,0,0}, {3,1,0,0},{0,0,0,1},{0,1,0,0},{15,0,1,0},
        {12,1,0,0},{0,0,0,0},{0,1,0,0},{0,1,0,0}, {7,0,1,0},{10,1,0,0},{0,0,0,1},{12,1,0,0}};
    const int step = (int)(fs * 60.0 / 125.0 / 4.0);
    const int bars = 2;
    std::vector<float> out((size_t)(step * 16 * bars + fs));
    int held = -1;
    for (int s = 0; s < 16 * bars; ++s)
    {
        const Step& p = pat[s % 16];
        const int start = s * step;
        if (!p.rest)
        {
            int note = 36 + p.n;
            c.noteOn(note, p.acc ? 127 : 64, 0.0);          // overlap with a held note = slide
            if (held >= 0 && held != note) c.noteOn(held, 0, 0.0);
            else if (held == note) {}                         // same note slid: keep
            held = note;
        }
        for (int i = 0; i < step; ++i)
        {
            if (i == step / 2 && !p.slide && held >= 0) { c.noteOn(held, 0, 0.0); held = -1; }
            out[(size_t)(start + i)] = (float)c.getSample();
        }
    }
    if (held >= 0) c.noteOn(held, 0, 0.0);
    for (int i = step * 16 * bars; i < (int)out.size(); ++i) out[(size_t)i] = (float)c.getSample();
    // TS section, as the plugin does it (TS_DRIVE 0..10, TS_TONE 0..10, TS_LEVEL dB).
    if (const char* d = std::getenv("TS_DRIVE"))
    {
        greennine::Channel ts;
        ts.prepare(fs);
        ts.setModel(true);
        ts.setDrive(std::atof(d) * 0.1);
        ts.setTone((std::getenv("TS_TONE") ? std::atof(std::getenv("TS_TONE")) : 5.0) * 0.1);
        const double lv = std::pow(10.0, (std::getenv("TS_LEVEL") ? std::atof(std::getenv("TS_LEVEL")) : 0.0) / 20.0);
        ts.setVolume(0.5 * lv);
        for (float& s : out) s = (float)(ts.process((greennine::real)(s * 0.5f)) * 0.5 * lv * 2.8);
    }
    // DS-1 section (DS_DIST 0..10, TS_TONE for its Tone, DS_MAKEUP gain): input x 0.5 as the plugin.
    if (const char* d = std::getenv("DS_DIST"))
    {
        orangeds::Channel ds;
        ds.prepare(fs);
        ds.setDist(std::atof(d) * 0.1);
        ds.setTone((std::getenv("TS_TONE") ? std::atof(std::getenv("TS_TONE")) : 5.0) * 0.1);
        const double mk = std::getenv("DS_MAKEUP") ? std::atof(std::getenv("DS_MAKEUP")) : 1.0;
        for (float& s : out) s = (float)(ds.process((orangeds::real)(s * 0.5f)) * mk);
    }
    // Distortion+ section (DP_GAIN 0..10, DP_MAKEUP): 0.5 V per unit, as the other pedals.
    if (const char* d = std::getenv("DP_GAIN"))
    {
        mustarddist::Channel dp;
        dp.prepare(fs);
        dp.setGain(std::atof(d) * 0.1);
        const double mk = std::getenv("DP_MAKEUP") ? std::atof(std::getenv("DP_MAKEUP")) : 1.0;
        for (float& s : out) s = (float)(dp.process(s * 0.5 / mustarddist::c::InScale) * mk);
    }
    // RAT section (RAT_DIST 0..10, TS_TONE for its Tone, RAT_MAKEUP): 0.5 V per unit.
    if (const char* d = std::getenv("RAT_DIST"))
    {
        ratdist::Channel rt;
        rt.prepare(fs);
        rt.setDist(std::atof(d) * 0.1);
        rt.setTone((std::getenv("TS_TONE") ? std::atof(std::getenv("TS_TONE")) : 5.0) * 0.1);
        const double mk = std::getenv("RAT_MAKEUP") ? std::atof(std::getenv("RAT_MAKEUP")) : 1.0;
        for (float& s : out) s = (float)(rt.process(s * 0.5) * mk);
    }
    // Delay section (DELAY_MS, regen 4, mix 5), then reverb (REV_PRE ms, decay 2.5 s, tone 5,
    // REV_MIX 0..10), as in the plugin. Only the left side of the reverb is kept here.
    if (const char* d = std::getenv("DELAY_MS"))
    {
        bbddelay::Delay dl;
        dl.prepare((float)fs);
        dl.setParams((float)std::atof(d), 4.0f, 5.0f, false);
        dl.reset();
        for (float& s : out) s = dl.process(s);
    }
    if (const char* d = std::getenv("REV_PRE"))
    {
        static platereverb::Reverb rv;
        rv.prepare(fs);
        rv.setParams((float)std::atof(d), 2.5f, 2000.0f * std::pow(6.0f, 0.5f));
        const float m = std::getenv("REV_MIX") ? (float)std::atof(std::getenv("REV_MIX")) * 0.1f : 0.5f;
        const float g = std::pow(m, 2.5f);
        for (float& s : out) { float l, r; rv.process(s, l, r); s += l * g; }
    }
    float pk = 0; double rms = 0;
    for (float s : out) { pk = std::fmax(pk, std::fabs(s)); rms += (double)s * s; }
    std::printf("peak %.2f dBFS  rms %.2f dBFS\n", 20 * std::log10(pk + 1e-12), 10 * std::log10(rms / out.size() + 1e-24));
    wav(argv[1], out, fs);
}
