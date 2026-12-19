// midi_render.cpp - play a list of MIDI events through the built Acid Line plugin (the same
// .dylib that goes on the MPC, loaded through its VST2 entry point) and write a stereo WAV.
//
//   c++ -std=c++17 -O2 -I ../../sdk/framework test/midi_render.cpp -o midi_render
//   midi_render <plugin.dylib> <events.txt> <out.wav> [index=normalized ...]
//
// events.txt: one event per line, "<sample> <status> <data1> <data2>" (decimal), sorted by time.
// Parameters are given as normalized values (0..1), as the MPC sends them.
// The WAV is 32-bit float, 44.1 kHz, with 3 s of tail after the last event.

#include "mpc_vst2_abi.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <string>
#include <vector>

static VstIntPtr hostCb(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float)
{
    if (op == 1) return 2400;   // audioMasterVersion
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 4) { std::fprintf(stderr, "usage: midi_render plugin events out.wav [i=v ...]\n"); return 1; }
    void* h = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!h) { std::fprintf(stderr, "dlopen: %s\n", dlerror()); return 1; }
    typedef AEffect* (*Entry)(audioMasterCallback);
    Entry entry = (Entry)dlsym(h, "VSTPluginMain");
    if (!entry) { std::fprintf(stderr, "no VSTPluginMain\n"); return 1; }
    AEffect* e = entry(hostCb);

    const double sr = 44100.0;
    const int block = 128;
    e->dispatcher(e, 0 /*effOpen*/, 0, 0, nullptr, 0);
    e->dispatcher(e, 10 /*effSetSampleRate*/, 0, 0, nullptr, (float)sr);
    e->dispatcher(e, 11 /*effSetBlockSize*/, 0, block, nullptr, 0);
    for (int i = 4; i < argc; ++i)
    {
        int idx; float v;
        if (std::sscanf(argv[i], "%d=%f", &idx, &v) == 2) e->setParameter(e, idx, v);
    }
    e->dispatcher(e, 12 /*effMainsChanged*/, 0, 1, nullptr, 0);

    struct Ev { long t; int s, d1, d2; };
    std::vector<Ev> evs;
    if (FILE* f = std::fopen(argv[2], "r"))
    {
        Ev x;
        while (std::fscanf(f, "%ld %d %d %d", &x.t, &x.s, &x.d1, &x.d2) == 4) evs.push_back(x);
        std::fclose(f);
    }
    const long total = (evs.empty() ? 0 : evs.back().t) + (long)(3 * sr);

    std::vector<float> L(block), R(block), out;
    out.reserve((size_t)total * 2);
    float* outs[2] = {L.data(), R.data()};
    std::vector<VstMidiEvent> mev;
    std::vector<VstEvent*> ptrs;
    std::vector<char> evbuf;
    size_t k = 0;
    for (long pos = 0; pos < total; pos += block)
    {
        const int n = (int)std::min<long>(block, total - pos);
        mev.clear();
        while (k < evs.size() && evs[k].t < pos + n)
        {
            VstMidiEvent m; std::memset(&m, 0, sizeof(m));
            m.type = 1 /*kVstMidiType*/; m.byteSize = sizeof(VstMidiEvent);
            m.deltaFrames = (VstInt32)(evs[k].t - pos);
            m.midiData[0] = (char)evs[k].s; m.midiData[1] = (char)evs[k].d1; m.midiData[2] = (char)evs[k].d2;
            mev.push_back(m);
            ++k;
        }
        if (!mev.empty())
        {
            ptrs.clear();
            for (auto& m : mev) ptrs.push_back((VstEvent*)&m);
            evbuf.assign(sizeof(VstEvents) + sizeof(VstEvent*) * ptrs.size(), 0);
            VstEvents* ve = (VstEvents*)evbuf.data();
            ve->numEvents = (VstInt32)ptrs.size();
            std::memcpy(ve->events, ptrs.data(), sizeof(VstEvent*) * ptrs.size());
            e->dispatcher(e, 25 /*effProcessEvents*/, 0, 0, ve, 0);
        }
        e->processReplacing(e, nullptr, outs, n);
        for (int i = 0; i < n; ++i) { out.push_back(L[i]); out.push_back(R[i]); }
    }
    e->dispatcher(e, 12, 0, 0, nullptr, 0);
    e->dispatcher(e, 1 /*effClose*/, 0, 0, nullptr, 0);

    FILE* w = std::fopen(argv[3], "wb");
    if (!w) return 1;
    const unsigned dataBytes = (unsigned)(out.size() * 4);
    auto u32 = [&](unsigned v) { std::fwrite(&v, 4, 1, w); };
    auto u16 = [&](unsigned short v) { std::fwrite(&v, 2, 1, w); };
    std::fwrite("RIFF", 1, 4, w); u32(36 + dataBytes); std::fwrite("WAVEfmt ", 1, 8, w);
    u32(16); u16(3); u16(2); u32((unsigned)sr); u32((unsigned)sr * 8); u16(8); u16(32);
    std::fwrite("data", 1, 4, w); u32(dataBytes);
    std::fwrite(out.data(), 4, out.size(), w);
    std::fclose(w);
    float pk = 0;
    for (float v : out) pk = std::max(pk, std::fabs(v));
    std::printf("%ld samples, peak %.3f\n", total, pk);
    return 0;
}
