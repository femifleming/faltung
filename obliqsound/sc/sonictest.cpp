// ObliqSonic engine test: 16 voices (oscillator stack + filter, each a moving point) + the effects and a nature
// scene as points, encoded by OblqEncode into Ambisonics, through the server plug-ins and SynthDefs given.
//   obliq_sonic <plugins> <defs> [channels = 64] [order = 7] [out.wav]
// channels 16 runs SynthDefs from before 2.3 (third order only). Prints the cost, checks the output is finite,
// that the channels up to the order carry sound and those above it are silent, and can write the channels as
// a 32-bit float WAV.
#include "ScEngine.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

static void writeWav (const char* path, const std::vector<std::vector<float>>& ch, int rate)
{
    FILE* f = std::fopen (path, "wb");
    if (f == nullptr) return;
    const uint32_t nch = (uint32_t) ch.size(), frames = (uint32_t) ch[0].size(), bytes = nch * frames * 4;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (3); u16 ((uint16_t) nch); u32 ((uint32_t) rate); u32 ((uint32_t) rate * nch * 4); u16 ((uint16_t) (nch * 4)); u16 (32);
    std::fwrite ("data", 1, 4, f); u32 (bytes);
    std::vector<float> frame (nch);
    for (uint32_t i = 0; i < frames; ++i) { for (uint32_t c = 0; c < nch; ++c) frame[c] = ch[c][i]; std::fwrite (frame.data(), 4, nch, f); }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("usage: obliq_sonic <plugins> <defs> [channels] [order] [out.wav]"); return 2; }
    const int nOut = argc > 3 ? std::atoi (argv[3]) : 64;
    const int order = std::min (argc > 4 ? std::atoi (argv[4]) : 7, nOut >= 64 ? 7 : 3);
    const int base = nOut + 2, dly = base + 2, rev = base + 4, nat = base + 8, amb = base + 10, vb0 = amb + nOut;
    const int gb = 0, kb0 = 128, kn = 60, nv = 16;
    const double sr = 48000.0;
    ScEngine e;
    if (! e.start (sr, nOut, argv[1]) || ! e.loadDefs (argv[2])) { std::puts ("start/defs failed"); return 1; }
    e.send (OscMsg ("/g_new").i (10).i (0).i (0));
    e.send (OscMsg ("/s_new").s ("oNat2").i (20).i (1).i (0).s ("natbus").i (nat));
    e.send (OscMsg ("/s_new").s ("oFxS").i (30).i (1).i (0).s ("gb").i (gb).s ("amb").i (amb).s ("dly").i (dly).s ("rev").i (rev).s ("natbus").i (nat));
    const float g[9] = { 0.25f, 0.3f, 0.375f, 0.35f, 0.3f, 0.5f, 3.0f, 0.5f, 0.0f };
    e.setControls (gb, g, 9);
    const float ord = (float) order;
    e.setControls (40, &ord, 1);
    std::vector<float> ang ((size_t) nv + 4);
    for (int v = 0; v < nv; ++v)
    {
        const int kb = kb0 + v * kn, vbus = vb0 + v * 2, grp = 100 + v;
        float k[60] = {};
        const float f = 55.0f * std::pow (2.0f, (float) (v * 5 % 36) / 12.0f);
        k[0] = f; k[1] = 0.5f; k[2] = 0.18f; k[3] = 0.3f; k[4] = 0.6f; k[5] = 2.0f; k[9] = 2.0f; k[11] = 0.1f; k[12] = 800.f; k[13] = 0.6f; k[14] = 0.5f;
        k[15] = 3000.f; k[16] = 0.3f; k[17] = 0.f; k[18] = 0.5f; k[19] = 6000.f; k[20] = 0.12f; k[21] = 0.f; k[22] = 0.5f; k[23] = 1.f; k[24] = 0.3f; k[25] = 0.3f; k[26] = 0.12f;
        k[57] = 0.1f; k[58] = 0.4f;
        e.setControls (kb, k, 60);
        e.send (OscMsg ("/g_new").i (grp).i (1).i (10));
        e.send (OscMsg ("/s_new").s ("ovOsc3").i (1000 + v * 8).i (1).i (grp).s ("kb").i (kb).s ("vbus").i (vbus).s ("uni").i (3).s ("natbus").i (nat));
        e.send (OscMsg ("/s_new").s ("ovFiltS4").i (1003 + v * 8).i (1).i (grp).s ("kb").i (kb).s ("vbus").i (vbus).s ("amb").i (amb).s ("dly").i (dly).s ("rev").i (rev));
        ang[(size_t) v] = 6.2831853f * (float) v / (float) nv;
    }
    // every point circles round the head at its own speed, some close (Doppler, near-field spread), some far
    long block = 0;
    e.preBlock = [&] (int)
    {
        const float t = (float) (block++ * 64) / (float) sr;
        for (int v = 0; v < nv; ++v)
        {
            const float a = ang[(size_t) v] + t * (0.3f + 0.25f * (float) (v % 5)), r = 0.6f + 0.5f * (float) (v % 4);
            const float p[3] = { r * std::cos (a), r * std::sin (a), 0.8f * std::sin (0.7f * t + (float) v) };
            e.setControls (kb0 + v * kn + 54, p, 3);
        }
        float s[16];
        for (int k = 0; k < 4; ++k) { const float a = t * (0.2f + 0.1f * (float) k) + 1.5f * (float) k; s[k * 3] = 3.0f * std::cos (a); s[k * 3 + 1] = 3.0f * std::sin (a); s[k * 3 + 2] = 0.5f; }
        s[12] = 0.2f; s[13] = 0.4f; s[14] = 0.5f; s[15] = 2.0f;
        e.setControls (gb + 24, s, 16);
    };
    const int secs = 6, total = (int) sr * secs, B = 256;
    std::vector<std::vector<float>> all ((size_t) nOut, std::vector<float> ((size_t) total));
    std::vector<float*> outs ((size_t) nOut);
    double worst = 0; bool finite = true;
    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += B)
    {
        for (int c = 0; c < nOut; ++c) outs[(size_t) c] = all[(size_t) c].data() + pos;
        const auto b0 = std::chrono::steady_clock::now();
        e.process (outs.data(), nOut, B);
        worst = std::max (worst, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - b0).count());
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / secs * 100.0;
    e.stop();
    std::vector<double> rms ((size_t) nOut, 0.0);
    for (int c = 0; c < nOut; ++c)
    {
        for (float v : all[(size_t) c]) { if (! std::isfinite (v)) finite = false; rms[(size_t) c] += (double) v * v; }
        rms[(size_t) c] = std::sqrt (rms[(size_t) c] / total);
    }
    const int used = (order + 1) * (order + 1);
    double lo = 1.0e9, hi = 0.0;
    for (int c = 0; c < nOut; ++c) { if (c < used) lo = std::min (lo, rms[(size_t) c]); else hi = std::max (hi, rms[(size_t) c]); }
    std::printf ("%d channels, order %d: W rms %.4f, quietest used channel %.5f, loudest unused %.6f, finite %d | %.1f%% of real time, worst 256-block %.2f ms (budget 5.33)\n",
                 nOut, order, rms[0], lo, hi, (int) finite, cpu, worst);
    if (argc > 5) writeWav (argv[5], all, (int) sr);
    const bool ok = finite && rms[0] > 0.005 && lo > 1.0e-5 && hi < 1.0e-6;
    std::puts (ok ? "SONIC TEST PASSED" : "SONIC TEST FAILED");
    return ok ? 0 : 1;
}
