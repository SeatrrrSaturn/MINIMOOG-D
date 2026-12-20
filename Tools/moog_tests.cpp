// Moog engine offline bench / demo renderer
#include "../Source/Dsp/MoogEngine.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <chrono>
#include <string>
#include <filesystem>
#include <algorithm>

using namespace moog;

static void writeWav (const char* path, const std::vector<float>& l, const std::vector<float>& r, double sr)
{
    std::filesystem::create_directories (std::filesystem::path (path).parent_path());
    FILE* f = fopen (path, "wb");
    if (! f) { printf ("cannot write %s\n", path); return; }
    uint32_t n = (uint32_t) l.size();
    uint32_t dataBytes = n * 4;
    uint32_t riff = dataBytes + 36;
    uint32_t fmt = 16, rate = (uint32_t) sr, byteRate = (uint32_t) sr * 4;
    uint16_t pcm = 1, ch = 2, align = 4, bps = 16;
    fwrite ("RIFF", 1, 4, f); fwrite (&riff, 4, 1, f); fwrite ("WAVEfmt ", 1, 8, f);
    fwrite (&fmt, 4, 1, f); fwrite (&pcm, 2, 1, f); fwrite (&ch, 2, 1, f);
    fwrite (&rate, 4, 1, f); fwrite (&byteRate, 4, 1, f); fwrite (&align, 2, 1, f); fwrite (&bps, 2, 1, f);
    fwrite ("data", 1, 4, f); fwrite (&dataBytes, 4, 1, f);
    std::vector<int16_t> buf (n * 2);
    for (uint32_t i = 0; i < n; ++i)
    {
        float a = std::min (1.0f, std::max (-1.0f, l[i]));
        float b = std::min (1.0f, std::max (-1.0f, r[i]));
        buf[2 * i] = (int16_t) std::lround (a * 32767.0f);
        buf[2 * i + 1] = (int16_t) std::lround (b * 32767.0f);
    }
    fwrite (buf.data(), 2, buf.size(), f);
    fclose (f);
}

struct Ev { double t; int type; int note; };

static void render (const Params& p, const std::vector<Ev>& evs, double seconds, const char* wavPath, double sr = 48000.0)
{
    Engine e;
    e.prepare (sr);
    e.setParams (p);
    int n = (int) (seconds * sr);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    std::vector<Ev> sorted = evs;
    std::sort (sorted.begin(), sorted.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    size_t ei = 0;
    const int block = 64;
    for (int pos = 0; pos < n; )
    {
        double t = pos / sr;
        while (ei < sorted.size() && sorted[ei].t <= t)
        {
            if (sorted[ei].type == 0) e.noteOn (sorted[ei].note);
            else e.noteOff (sorted[ei].note);
            ++ei;
        }
        int m = std::min (block, n - pos);
        e.process (L.data() + pos, R.data() + pos, m);
        pos += m;
    }
    writeWav (wavPath, L, R, sr);
    double peak = 0, sq = 0;
    for (int i = 0; i < n; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += L[i] * L[i]; }
    printf ("%-38s peak %.3f  rms %.4f\n", wavPath, peak, std::sqrt (sq / std::max (1, n)));
}

static int countZeroCross (const std::vector<float>& x, int from, int to)
{
    int c = 0;
    for (int i = from + 1; i < to; ++i)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f) ++c;
    return c;
}

int main (int argc, char** argv)
{
    const double sr = 48000.0;

    // Tuning test: OSC-1 triangle at 8', note C4, no oscillator 2/3, filter open
    {
        Params p;
        p.osc1Range = R_8; p.osc1Wave = W_TRI; p.osc1Level = 0.9f; p.osc1On = true;
        p.osc2On = false; p.osc3On = false; p.noiseOn = false;
        p.cutoff = 1.0f; p.emphasis = 0.0f; p.contourAmt = 0.0f;
        p.ampA = 0.0f; p.ampD = 0.0f; p.ampS = 1.0f; p.ampR = 0.0f;
        p.volume = 0.8f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (60);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int zc = countZeroCross (L, 24000, 72000);
        double peak = 0, sq = 0;
        for (int i = 48000; i < 96000; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += L[i] * L[i]; }
        printf ("tuning test: ~%.2f Hz (expect 261.63), peak %.3f rms %.4f\n", zc / 1.0, peak, std::sqrt (sq / 48000));
        e.noteOff (60);
    }

    // Resonance sweep
    for (float res : { 0.0f, 0.3f, 0.6f, 0.85f, 0.95f, 1.0f })
    {
        Params p;
        p.osc1Wave = W_SAW; p.osc2On = false; p.osc3On = false;
        p.cutoff = 0.5f; p.emphasis = res; p.contourAmt = 0.0f;
        p.ampA = 0.0f; p.ampD = 0.0f; p.ampS = 1.0f; p.ampR = 0.05f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (48);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        double sq = 0, peak = 0;
        for (int i = 48000; i < 96000; ++i) { sq += L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("emphasis %.2f : rms %.4f peak %.3f\n", res, std::sqrt (sq / 48000), peak);
    }

    // Self-oscillation check: short noise burst seeds the ladder, then high emphasis sustains a sine
    for (float res : { 0.92f, 0.96f, 1.0f })
    {
        Params p;
        p.osc1On = false; p.osc2On = false; p.osc3On = false;
        p.noiseOn = true; p.noiseLevel = 0.6f; p.noisePink = false;
        p.cutoff = 0.5f; p.emphasis = res; p.contourAmt = 0.0f;
        p.ampA = 0.0f; p.ampD = 0.0f; p.ampS = 1.0f; p.ampR = 0.05f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (48);
        std::vector<float> L (144000), R (144000);
        for (int i = 0; i < 4800; i += 64) e.process (L.data() + i, R.data() + i, 64);
        Params p2 = p; p2.noiseOn = false; e.setParams (p2);
        for (int i = 4800; i < 144000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int zc = countZeroCross (L, 96000, 134400);
        double sq = 0, peak = 0;
        for (int i = 96000; i < 144000; ++i) { sq += L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("ladder self-osc emphasis %.2f : ~%.0f Hz (cutoff ~452 Hz) rms %.4f peak %.3f\n",
                res, zc / 0.8, std::sqrt (sq / 48000), peak);
    }

    // Benchmark (monophonic voice)
    {
        Params p = factoryPatches()[0].p;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (36);
        std::vector<float> L ((size_t) (sr * 5)), R ((size_t) (sr * 5));
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t i = 0; i < L.size(); i += 64) e.process (L.data() + i, R.data() + i, 64);
        auto t1 = std::chrono::high_resolution_clock::now();
        double sec = std::chrono::duration<double> (t1 - t0).count();
        printf ("benchmark 5.0s audio in %.3fs => %.2fx realtime (2x oversampled)\n", sec, 5.0 / sec);
    }

    // All presets render check
    const Patch* patches = factoryPatches();
    const int np = numFactoryPatches();
    printf ("factory patches: %d\n", np);
    std::string out = argc > 1 ? argv[1] : "D:/work/moog/build/out/";
    auto path = [&](const char* name) { return out + name; };

    int quiet = 0;
    for (int i = 0; i < np; ++i)
    {
        Engine e; e.prepare (sr); e.setParams (patches[i].p);
        e.noteOn (48);
        std::vector<float> L (48000), R (48000);
        for (int pos = 0; pos < 48000; pos += 64) e.process (L.data() + pos, R.data() + pos, 64);
        double sq = 0;
        for (float v : L) sq += v * v;
        double rms = std::sqrt (sq / 48000.0);
        if (rms < 0.002) { ++quiet; printf ("  quiet preset %d (%s) rms %.5f\n", i + 1, patches[i].name, rms); }
    }
    printf ("32-preset render check: %d quiet\n", quiet);

    // Demo renders
    {
        std::vector<Ev> ev;
        int notes[] = { 36, 36, 43, 36, 41, 36, 43, 46 };
        double t = 0.05;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.20, 1, n }); t += 0.24; }
        render (patches[0].p, ev, 2.3, path ("moog_demo_fatbass.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        int notes[] = { 60, 67, 64, 72, 67, 60 };
        double t = 0.10;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.28, 1, n }); t += 0.34; }
        render (patches[8].p, ev, 2.5, path ("moog_demo_lead.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 0.05, 0, n });
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 2.4, 1, n });
        render (patches[16].p, ev, 3.6, path ("moog_demo_brass.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        for (int n : { 55, 60, 64, 67, 72 }) ev.push_back ({ 0.15, 0, n });
        for (int n : { 55, 60, 64, 67, 72 }) ev.push_back ({ 2.5, 1, n });
        render (patches[18].p, ev, 4.2, path ("moog_demo_strings.wav").c_str(), sr);
    }
    return quiet == 0 ? 0 : 2;
}