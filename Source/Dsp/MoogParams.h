#pragma once
#include <cmath>
#include <algorithm>

// Minimoog Model D style parameter model.
// Architecture: 3 VCOs + noise + external input -> mixer -> 24 dB transistor ladder VCF -> VCA.
namespace moog
{
    enum OscRange { R_LO = 0, R_32 = 1, R_16 = 2, R_8 = 3, R_4 = 4, R_2 = 5 };

    // Oscillator ranges relative to 8': LO (sub-audio), 32', 16', 8', 4', 2'
    static const float kRangeSemi[6] = { -72.0f, -24.0f, -12.0f, 0.0f, 12.0f, 24.0f };

    enum OscWave
    {
        W_TRI = 0,       // triangular
        W_SAW_TRI = 1,   // sawtooth-triangular (reverse sawtooth on OSC-3)
        W_SAW = 2,       // sawtooth
        W_SQUARE = 3,    // square / rectangle
        W_WIDE = 4,      // wide rectangular pulse
        W_NARROW = 5     // narrow rectangular pulse
    };

    struct Params
    {
        // output
        float volume = 0.78f;          // 0..1
        float masterTune = 0.0f;       // -50..+50 cents
        bool  mainOutput = true;

        // controllers
        bool  glideOn = false;
        bool  oscModOn = true;         // OSCILLATOR MODULATION rocker
        float glideTime = 0.16f;       // 0..1 -> constant-rate glide, 12 ms .. 7.2 s per octave
        float modMix = 0.0f;           // 0 = OSC-3, 1 = NOISE (continuous blend)
        float bendRange = 7.0f;        // pitch bend range, 1..12 semitones
        float modAmount = 1.0f;        // mod wheel amount 0..1
        int   modTarget = 0;           // 0 = PITCH, 1 = FILTER, 2 = BOTH
        float lfoRate = 0.666f;        // 0..1 -> 0.1 .. 30 Hz
        float lfoAmount = 0.0f;        // 0..1 dedicated triangle LFO depth
        float extInLevel = 0.0f;       // 0..1 external audio input level

        // oscillator bank
        int   osc1Range = R_8;
        int   osc1Wave = W_SAW;
        int   osc2Range = R_8;
        int   osc2Wave = W_SAW;
        int   osc2Coarse = 0;          // -7..+7 semitones (Model D front-panel frequency)
        float osc2Fine = 0.0f;         // -100..+100 cents (extended control)
        bool  osc2Sync = false;        // hard sync OSC-2 to OSC-1 (extended control)
        int   osc3Range = R_LO;
        int   osc3Wave = W_TRI;
        int   osc3Coarse = 0;          // -7..+7 semitones (Model D front-panel frequency)
        float osc3Fine = 0.0f;         // -100..+100 cents
        bool  osc3Kbd = false;         // OSC-3 CONTROL: true = keyboard tracking
        bool  osc3Sync = false;        // hard sync OSC-3 to OSC-1

        // mixer
        float osc1Level = 0.75f;  bool osc1On = true;
        float osc2Level = 0.65f;  bool osc2On = true;
        float osc3Level = 0.0f;   bool osc3On = false;
        float noiseLevel = 0.0f;  bool noiseOn = false;
        bool  extInOn = true;          // EXTERNAL INPUT mix bus rocker
        bool  noisePink = false;       // false = white, true = pink

        // filter / envelopes
        float cutoff = 0.56f;          // 0..1 -> 10 Hz .. 20 kHz
        float emphasis = 0.24f;        // 0..1, self-oscillates near max
        float contourAmt = 0.36f;      // amount of filter contour
        bool  kbdTrack1 = false;       // 1/3 keyboard tracking
        bool  kbdTrack2 = false;       // 2/3 keyboard tracking (both = 100%)
        bool  fltEnvOn = true;         // filter contour trigger switch
        float fltA = 0.01f, fltD = 0.36f, fltS = 0.25f, fltR = 0.22f;

        // loudness contour (ADS: release follows decay on the original Model D)
        float ampA = 0.01f, ampD = 0.30f, ampS = 0.86f, ampR = 0.18f;
    };

    namespace ids
    {
        static constexpr const char* volume = "volume";
        static constexpr const char* masterTune = "masterTune";
        static constexpr const char* mainOutput = "mainOutput";
        static constexpr const char* glideOn = "glideOn";
        static constexpr const char* oscModOn = "oscModOn";
        static constexpr const char* glideTime = "glideTime";
        static constexpr const char* modMix = "modMix";
        static constexpr const char* bendRange = "bendRange";
        static constexpr const char* modAmount = "modAmount";
        static constexpr const char* modTarget = "modTarget";
        static constexpr const char* lfoRate = "lfoRate";
        static constexpr const char* lfoAmount = "lfoAmount";
        static constexpr const char* extInLevel = "extInLevel";
        static constexpr const char* osc1Range = "osc1Range";
        static constexpr const char* osc1Wave = "osc1Wave";
        static constexpr const char* osc2Range = "osc2Range";
        static constexpr const char* osc2Wave = "osc2Wave";
        static constexpr const char* osc2Coarse = "osc2Coarse";
        static constexpr const char* osc2Fine = "osc2Fine";
        static constexpr const char* osc2Sync = "osc2Sync";
        static constexpr const char* osc3Range = "osc3Range";
        static constexpr const char* osc3Wave = "osc3Wave";
        static constexpr const char* osc3Coarse = "osc3Coarse";
        static constexpr const char* osc3Fine = "osc3Fine";
        static constexpr const char* osc3Kbd = "osc3Kbd";
        static constexpr const char* osc3Sync = "osc3Sync";
        static constexpr const char* osc1Level = "osc1Level";
        static constexpr const char* osc1On = "osc1On";
        static constexpr const char* osc2Level = "osc2Level";
        static constexpr const char* osc2On = "osc2On";
        static constexpr const char* osc3Level = "osc3Level";
        static constexpr const char* osc3On = "osc3On";
        static constexpr const char* noiseLevel = "noiseLevel";
        static constexpr const char* noiseOn = "noiseOn";
        static constexpr const char* extInOn = "extInOn";
        static constexpr const char* noisePink = "noisePink";
        static constexpr const char* cutoff = "cutoff";
        static constexpr const char* emphasis = "emphasis";
        static constexpr const char* contourAmt = "contourAmt";
        static constexpr const char* kbdTrack1 = "kbdTrack1";
        static constexpr const char* kbdTrack2 = "kbdTrack2";
        static constexpr const char* fltEnvOn = "fltEnvOn";
        static constexpr const char* fltA = "fltA";
        static constexpr const char* fltD = "fltD";
        static constexpr const char* fltS = "fltS";
        static constexpr const char* fltR = "fltR";
        static constexpr const char* ampA = "ampA";
        static constexpr const char* ampD = "ampD";
        static constexpr const char* ampS = "ampS";
        static constexpr const char* ampR = "ampR";
    }

    inline float clamp01 (float x) { return std::max (0.0f, std::min (1.0f, x)); }

    // Contour timing: 1 ms .. 10 s, exponential control law.
    inline float mapTimeSec (float x)
    {
        return 0.001f * std::pow (10000.0f, clamp01 (x));
    }

    // Glide: Model D portamento is proportional (constant rate in pitch),
    // the knob sets the time to glide one octave: 12 ms .. 7.2 s.
    inline float mapGlideSec (float x)
    {
        return 0.012f * std::pow (600.0f, clamp01 (x));
    }

    // Filter cutoff: 10 Hz .. 20.48 kHz.
    inline float mapCutoffHz (float x)
    {
        return 10.0f * std::pow (2048.0f, clamp01 (x));
    }

    // Dedicated LFO rate: 0.1 Hz .. 30 Hz.
    inline float mapLfoHz (float x)
    {
        return 0.1f * std::pow (300.0f, clamp01 (x));
    }

    struct Patch
    {
        const char* name;
        Params p;
    };
    const Patch* factoryPatches();
    int numFactoryPatches();
}