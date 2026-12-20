#pragma once
#include "MoogParams.h"
#include <atomic>
#include <cstdint>

namespace moog
{
    struct Env
    {
        float level = 0.0f;
        float sustain = 0.8f;
        float ca = 0.999f, cd = 0.999f, cr = 0.999f;
        int   stage = 0; // 0 idle, 1 attack, 2 decay, 3 sustain, 4 release

        bool active() const { return stage != 0 || level > 1e-5f; }
        void trigger() { stage = 1; }
        void release() { if (stage != 0) stage = 4; }
        void reset() { level = 0.0f; stage = 0; }

        inline float step()
        {
            switch (stage)
            {
                case 1:
                    level += (1.15f - level) * (1.0f - ca);
                    if (level >= 1.0f) { level = 1.0f; stage = 2; }
                    break;
                case 2:
                    level += (sustain - level) * (1.0f - cd);
                    if (std::fabs (level - sustain) < 5.0e-4f)
                    {
                        level = sustain;
                        stage = (sustain > 1.0e-4f) ? 3 : 0;
                    }
                    break;
                case 3:
                    level = sustain;
                    break;
                case 4:
                    level -= level * (1.0f - cr);
                    if (level < 1.0e-4f) { level = 0.0f; stage = 0; }
                    break;
                default:
                    break;
            }
            return level;
        }
    };

    class Engine
    {
    public:
        Engine();

        void prepare (double hostSampleRate);
        void reset();
        void setParams (const Params& p);
        const Params& params() const { return tgt; }

        void noteOn (int note);
        void noteOff (int note);
        void allNotesOff();
        // Pitch bend is normalised -1..+1 and scaled by the bendRange parameter.
        void setPitchBend (float normalised) { pitchBend = std::max (-1.0f, std::min (1.0f, normalised)); }
        void setModWheel (float v) { modWheel = clamp01 (v); }

        // Optional external audio input (sidechain / External Input patch point).
        void process (float* outL, float* outR, int numSamples,
                      const float* extL = nullptr, const float* extR = nullptr);

        // UI meters (lock-free, written once per block)
        float keyEnvValue (int note) const
        {
            return (note >= 0 && note < 128) ? keyEnv[note].load (std::memory_order_relaxed) : 0.0f;
        }
        float modMeterValue() const { return modMeter.load (std::memory_order_relaxed); }
        int   activeNoteValue() const { return activeNoteMeter.load (std::memory_order_relaxed); }
        float ampLevel() const { return ampMeter.load (std::memory_order_relaxed); }
        float overloadLevel() const { return overloadMeter.load (std::memory_order_relaxed); }

    private:
        void updateEnvTimes();
        float renderSample (float sr, float dt, float extSample);
        static float midiHz (float note);
        static float polyBlep (float t, float dt);
        static float oscWave (int wave, float phase, float dt, int oscIndex);
        float nextRand();
        float noiseSample (bool pink);

        double hostSr = 48000.0;
        double sr = 96000.0;
        Params tgt, cur;
        bool paramsInit = false;

        // monophonic voice state
        bool held[128] = {};
        int  activeNote = -1;
        int  lastNote = 60;
        bool gate = false;
        bool everPlayed = false;
        float curNote = 60.0f, targetNote = 60.0f;

        Env ampEnv, fltEnv;

        // free-running VCO cores
        double ph1 = 0.0, ph2 = 0.137, ph3 = 0.291;
        float drift1 = -1.7f, drift2 = 1.3f, drift3 = 2.1f; // cents
        float driftPh1 = 0.0f, driftPh2 = 0.31f, driftPh3 = 0.67f;
        float driftRate = 0.11f;

        // Moog 4-pole transistor ladder integrators
        float z1 = 0.0f, z2 = 0.0f, z3 = 0.0f, z4 = 0.0f;
        float y4 = 0.0f;

        // noise generator
        uint32_t rng = 0x12345678u;
        float pink0 = 0.0f, pink1 = 0.0f, pink2 = 0.0f;

        // modulation / controllers
        float pitchBend = 0.0f;   // normalised -1..+1
        float modWheel = 0.0f;
        float bendSm = 0.0f, modSm = 0.0f;   // de-zippered controller values
        float lfoPhase = 0.0f;
        float lastOsc3 = 0.0f, lastNoise = 0.0f, modSigSm = 0.0f;
        float decPrev = 0.0f;
        float blockMixPeak = 0.0f;

        std::atomic<float> keyEnv[128];
        std::atomic<float> modMeter { 0.0f };
        std::atomic<int>   activeNoteMeter { -1 };
        std::atomic<float> ampMeter { 0.0f };
        std::atomic<float> overloadMeter { 0.0f };
    };
}