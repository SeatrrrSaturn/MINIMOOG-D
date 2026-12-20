#include "MoogEngine.h"
#include <cmath>
#include <cstring>

namespace moog
{
namespace
{
    inline void sm (float& a, float b, float k) { a += (b - a) * k; }
    inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
    constexpr float kPi = 3.14159265358979323846f;
}

Engine::Engine()
{
    for (int i = 0; i < 128; ++i) keyEnv[i].store (0.0f, std::memory_order_relaxed);
}

float Engine::midiHz (float note)
{
    return 8.1757989f * std::exp (note * (0.69314718f / 12.0f));
}

float Engine::polyBlep (float t, float dt)
{
    if (dt <= 0.0f) return 0.0f;
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

float Engine::oscWave (int wave, float phase, float dt, int oscIndex)
{
    switch (wave)
    {
        case W_TRI:
            return 1.0f - 4.0f * std::fabs (phase - 0.5f);

        case W_SAW_TRI:
        {
            // Continuous asymmetric triangle (fast return, 3:1 slope ratio):
            // sits between the plain triangle and the hard-reset sawtooth.
            if (oscIndex == 2)
            {
                // Oscillator 3 substitutes a reverse sawtooth for saw-triangle.
                const float saw = 2.0f * phase - 1.0f - polyBlep (phase, dt);
                return -saw * 0.9f;
            }
            const float rise = 0.75f;
            if (phase < rise)
                return -1.0f + 2.0f * (phase / rise);
            return 1.0f - 2.0f * ((phase - rise) / (1.0f - rise));
        }

        case W_SAW:
            return (2.0f * phase - 1.0f - polyBlep (phase, dt)) * 0.9f;

        case W_SQUARE:
        case W_WIDE:
        case W_NARROW:
        {
            const float width = (wave == W_SQUARE) ? 0.5f : (wave == W_WIDE ? 0.36f : 0.13f);
            float q = phase - width;
            if (q < 0.0f) q += 1.0f;
            float v = (phase < width ? 1.0f : -1.0f)
                    + polyBlep (phase, dt) - polyBlep (q, dt);
            return v * 0.80f;
        }

        default:
            return 0.0f;
    }
}

float Engine::nextRand()
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float) (int32_t) rng * (1.0f / 2147483648.0f);
}

float Engine::noiseSample (bool pink)
{
    const float w = nextRand();
    if (! pink) return w * 0.9f;

    // Paul Kellet style pink filter approximation
    pink0 = 0.99765f * pink0 + w * 0.0990460f;
    pink1 = 0.96300f * pink1 + w * 0.2965164f;
    pink2 = 0.57000f * pink2 + w * 1.0526913f;
    return (pink0 + pink1 + pink2 + w * 0.1848f) * 0.16f;
}

void Engine::prepare (double hostSampleRate)
{
    hostSr = hostSampleRate > 1000.0 ? hostSampleRate : 48000.0;
    sr = hostSr * 2.0;
    reset();
    updateEnvTimes();
}

void Engine::reset()
{
    for (bool& h : held) h = false;
    activeNote = -1;
    lastNote = 60;
    gate = false;
    everPlayed = false;
    curNote = targetNote = 60.0f;
    ampEnv.reset();
    fltEnv.reset();
    z1 = z2 = z3 = z4 = y4 = 0.0f;
    pink0 = pink1 = pink2 = 0.0f;
    lastOsc3 = lastNoise = modSigSm = decPrev = 0.0f;
    lfoPhase = 0.0f;
    bendSm = modSm = 0.0f;
    blockMixPeak = 0.0f;
    activeNoteMeter.store (-1, std::memory_order_relaxed);
    ampMeter.store (0.0f, std::memory_order_relaxed);
    modMeter.store (0.0f, std::memory_order_relaxed);
    overloadMeter.store (0.0f, std::memory_order_relaxed);
    for (int i = 0; i < 128; ++i) keyEnv[i].store (0.0f, std::memory_order_relaxed);
}

void Engine::updateEnvTimes()
{
    const double s = sr > 1000.0 ? sr : 96000.0;
    const float a1 = mapTimeSec (tgt.ampA);
    const float d1 = mapTimeSec (tgt.ampD);
    // Model D contour is ADS: release uses the decay time constant.
    const float r1 = d1;
    const float a2 = mapTimeSec (tgt.fltA);
    const float d2 = mapTimeSec (tgt.fltD);
    const float r2 = d2;

    ampEnv.ca = std::exp (-2.2f / (float) (a1 * s));
    ampEnv.cd = std::exp (-2.2f / (float) (d1 * s));
    ampEnv.cr = std::exp (-2.2f / (float) (r1 * s));
    ampEnv.sustain = tgt.ampS;

    fltEnv.ca = std::exp (-2.2f / (float) (a2 * s));
    fltEnv.cd = std::exp (-2.2f / (float) (d2 * s));
    fltEnv.cr = std::exp (-2.2f / (float) (r2 * s));
    fltEnv.sustain = tgt.fltS;
}

void Engine::setParams (const Params& p)
{
    tgt = p;

    if (! paramsInit)
    {
        cur = p;
        paramsInit = true;
    }
    else
    {
        // Keep smoothed continuous controls from the previous block; discrete
        // switches and selector positions change immediately.
        const Params old = cur;
        cur = p;
        cur.volume = old.volume;
        cur.masterTune = old.masterTune;
        cur.glideTime = old.glideTime;
        cur.modMix = old.modMix;
        cur.bendRange = old.bendRange;
        cur.modAmount = old.modAmount;
        cur.lfoRate = old.lfoRate;
        cur.lfoAmount = old.lfoAmount;
        cur.extInLevel = old.extInLevel;
        cur.osc2Fine = old.osc2Fine;
        cur.osc3Fine = old.osc3Fine;
        cur.osc1Level = old.osc1Level;
        cur.osc2Level = old.osc2Level;
        cur.osc3Level = old.osc3Level;
        cur.noiseLevel = old.noiseLevel;
        cur.cutoff = old.cutoff;
        cur.emphasis = old.emphasis;
        cur.contourAmt = old.contourAmt;
    }

    ampEnv.sustain = tgt.ampS;
    fltEnv.sustain = tgt.fltS;
    updateEnvTimes();
}

void Engine::noteOn (int note)
{
    if (note < 0 || note > 127) return;
    if (held[note]) return;
    held[note] = true;

    int lowest = note;
    for (int i = 0; i < 128; ++i)
        if (held[i]) { lowest = i; break; }

    if (! gate)
    {
        if (! everPlayed) curNote = (float) lowest;
        gate = true;
        everPlayed = true;
        activeNote = lowest;
        targetNote = (float) lowest;
        lastNote = lowest;
        ampEnv.trigger();
        fltEnv.trigger();
    }
    else if (lowest != activeNote)
    {
        activeNote = lowest;
        targetNote = (float) lowest;
        lastNote = lowest;
    }
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (! held[note]) return;
    held[note] = false;

    if (note == activeNote)
    {
        int lowest = -1;
        for (int i = 0; i < 128; ++i)
            if (held[i]) { lowest = i; break; }

        if (lowest >= 0)
        {
            activeNote = lowest;
            targetNote = (float) lowest;
            lastNote = lowest;
        }
        else
        {
            activeNote = -1;
            gate = false;
            ampEnv.release();
            fltEnv.release();
        }
    }
}

void Engine::allNotesOff()
{
    for (bool& h : held) h = false;
    activeNote = -1;
    gate = false;
    ampEnv.release();
    fltEnv.release();
}

float Engine::renderSample (float sampleRate, float dt, float extSample)
{
    ampEnv.step();
    fltEnv.step();

    // De-zipper wheel controllers (about 4 ms).
    const float ctlC = 1.0f - std::exp (-dt / 0.004f);
    sm (bendSm, pitchBend, ctlC);
    sm (modSm, modWheel, ctlC);

    // Glide / portamento: the Model D is proportional (constant-rate) glide,
    // moving linearly in pitch at one octave per mapGlideSec(glideTime).
    if (cur.glideOn)
    {
        const float secPerOct = mapGlideSec (cur.glideTime);
        const float stepSemi = (12.0f / secPerOct) * dt;
        if (curNote < targetNote)
        {
            curNote += stepSemi;
            if (curNote > targetNote) curNote = targetNote;
        }
        else if (curNote > targetNote)
        {
            curNote -= stepSemi;
            if (curNote < targetNote) curNote = targetNote;
        }
    }
    else
    {
        curNote = targetNote;
    }

    // Slow analog drift
    driftPh1 += driftRate / sampleRate; if (driftPh1 >= 1.0f) driftPh1 -= 1.0f;
    driftPh2 += driftRate * 0.73f / sampleRate; if (driftPh2 >= 1.0f) driftPh2 -= 1.0f;
    driftPh3 += driftRate * 1.37f / sampleRate; if (driftPh3 >= 1.0f) driftPh3 -= 1.0f;
    const float d1 = std::sin (2.0f * kPi * driftPh1) * 1.2f;
    const float d2 = std::sin (2.0f * kPi * driftPh2) * 1.2f;
    const float d3 = std::sin (2.0f * kPi * driftPh3) * 1.2f;

    // Dedicated triangle LFO for the MODIFIERS LFO rate / amount controls.
    lfoPhase += mapLfoHz (cur.lfoRate) / sampleRate;
    if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
    const float lfoSig = 1.0f - 4.0f * std::fabs (lfoPhase - 0.5f);

    // Modulation: OSC-3 / noise source feeds the wheel bus; the dedicated LFO
    // (EXT drawer) is independent of the wheel position.
    const float rawMod = (1.0f - cur.modMix) * lastOsc3 + cur.modMix * lastNoise;
    modSigSm += (rawMod - modSigSm) * 0.32f;
    const float wheelDepth = (cur.oscModOn ? modSm : 0.0f) * cur.modAmount;
    const float lfoSrc = lfoSig * cur.lfoAmount;
    const bool modToPitch = cur.modTarget != 1;
    const bool modToFilter = cur.modTarget != 0;
    const float pitchModSemi = modToPitch
        ? clampf (wheelDepth * 7.0f * modSigSm + lfoSrc * 1.2f, -9.0f, 9.0f) : 0.0f;
    const float filterModOct = modToFilter
        ? clampf (wheelDepth * 2.0f * modSigSm + lfoSrc * 1.2f, -4.0f, 4.0f) : 0.0f;

    const float base = curNote + cur.masterTune * 0.01f + bendSm * cur.bendRange;

    const float n1 = base + kRangeSemi[cur.osc1Range] + pitchModSemi + (drift1 + d1) * 0.01f;
    const float n2 = base + kRangeSemi[cur.osc2Range] + (float) cur.osc2Coarse + cur.osc2Fine * 0.01f
                   + pitchModSemi + (drift2 + d2) * 0.01f;

    float f3;
    if (cur.osc3Kbd)
    {
        const float n3 = base + kRangeSemi[cur.osc3Range] + (float) cur.osc3Coarse + cur.osc3Fine * 0.01f
                       + pitchModSemi + (drift3 + d3) * 0.01f;
        f3 = midiHz (n3);
    }
    else if (cur.osc3Range == R_LO)
    {
        // OSC-3 CONTROL off + LO range: free-running 0.1 .. 200 Hz LFO.
        const float t = clamp01 (0.5f + (float) cur.osc3Coarse * 0.06f + cur.osc3Fine * 0.004f);
        f3 = 0.1f * std::pow (2000.0f, t);
    }
    else
    {
        // OSC-3 CONTROL off: fixed reference pitch (no keyboard tracking)
        const float n3 = 60.0f + cur.masterTune * 0.01f + kRangeSemi[cur.osc3Range]
                       + (float) cur.osc3Coarse + cur.osc3Fine * 0.01f + (drift3 + d3) * 0.01f;
        f3 = midiHz (n3);
    }

    const float f1 = midiHz (n1);
    const float f2 = midiHz (n2);
    const float nyq = 0.45f * sampleRate;
    const float dt1 = clampf (f1 / sampleRate, 0.0f, 0.45f);
    const float dt2 = clampf (f2 / sampleRate, 0.0f, 0.45f);
    const float dt3 = clampf (std::min (f3, nyq) / sampleRate, 0.0f, 0.45f);

    ph1 += dt1; bool wrap1 = false; if (ph1 >= 1.0) { ph1 -= 1.0; wrap1 = true; }
    ph2 += dt2; if (ph2 >= 1.0) ph2 -= 1.0;
    if (wrap1 && cur.osc2Sync) ph2 = 0.0;
    ph3 += dt3; if (ph3 >= 1.0) ph3 -= 1.0;
    if (wrap1 && cur.osc3Sync) ph3 = 0.0;

    const float o1 = oscWave (cur.osc1Wave, (float) ph1, dt1, 0);
    const float o2 = oscWave (cur.osc2Wave, (float) ph2, dt2, 1);
    const float o3 = oscWave (cur.osc3Wave, (float) ph3, dt3, 2);
    float nz = noiseSample (cur.noisePink);

    lastOsc3 = o3;
    lastNoise = nz;

    // 5-channel mixer (3 VCOs + noise + external input) with Model D overload
    float mix = 0.0f;
    if (cur.osc1On)   mix += o1 * cur.osc1Level;
    if (cur.osc2On)   mix += o2 * cur.osc2Level;
    if (cur.osc3On)   mix += o3 * cur.osc3Level;
    if (cur.noiseOn)  mix += nz * cur.noiseLevel;
    if (cur.extInOn && cur.extInLevel > 0.0f) mix += extSample * cur.extInLevel;
    blockMixPeak = std::max (blockMixPeak, std::fabs (mix));
    mix = std::tanh (mix * 1.25f);

    // Filter cutoff control: manual + contour + keyboard tracking + modulation
    const float kbdAmt = (cur.kbdTrack1 ? 1.0f / 3.0f : 0.0f) + (cur.kbdTrack2 ? 2.0f / 3.0f : 0.0f);
    const float keyOct = kbdAmt * (curNote - 60.0f) / 12.0f;
    const float contourLevel = cur.fltEnvOn ? fltEnv.level : 0.0f;
    const float oct = cur.cutoff * 11.0f + cur.contourAmt * 5.5f * contourLevel + keyOct + filterModOct;
    float fc = 10.0f * std::pow (2.0f, clampf (oct, 0.0f, 11.0f));
    fc = clampf (fc, 8.0f, 0.42f * sampleRate);

    // 4-pole transistor ladder, zero-delay feedback form at 2x oversampling.
    // Each stage is a TPT one-pole lowpass; the linear feedback loop is solved
    // for y4 in closed form so self-oscillation tracks cutoff without a
    // one-sample delay, then the input differential pair saturates the sum.
    const float g = std::tan (kPi * fc / sampleRate);
    const float G = g / (1.0f + g);
    const float G2 = G * G, G3 = G2 * G, G4 = G2 * G2;
    const float k = cur.emphasis * 4.35f;
    const float c1 = (1.0f - G) * z1;
    const float c2 = (1.0f - G) * z2;
    const float c3 = (1.0f - G) * z3;
    const float c4 = (1.0f - G) * z4;
    const float S = G3 * c1 + G2 * c2 + G * c3 + c4;
    const float x = mix * 1.10f;
    const float y4lin = (G4 * x + S) / (1.0f + k * G4);
    float u = std::tanh (x - k * y4lin);

    float v = (u - z1) * G; float a1 = v + z1; z1 = a1 + v; u = a1;
    v = (u - z2) * G; float a2 = v + z2; z2 = a2 + v; u = a2;
    v = (u - z3) * G; float a3 = v + z3; z3 = a3 + v; u = a3;
    v = (u - z4) * G; float a4 = v + z4; z4 = a4 + v; u = a4;
    y4 = u;

    const float amp = ampEnv.level;
    float out = u * amp;
    out = std::tanh (out * 1.35f) * cur.volume;
    if (! cur.mainOutput) out = 0.0f;
    return out;
}

void Engine::process (float* outL, float* outR, int numSamples, const float* extL, const float* extR)
{
    if (numSamples <= 0) return;

    updateEnvTimes();

    const float k = 1.0f - std::exp (-1.0f / (0.008f * (float) hostSr));
    const float sampleRate = (float) sr;
    const float dt = 1.0f / sampleRate;

    for (int i = 0; i < numSamples; ++i)
    {
        sm (cur.volume, tgt.volume, k);
        sm (cur.masterTune, tgt.masterTune, k);
        sm (cur.glideTime, tgt.glideTime, k);
        sm (cur.modMix, tgt.modMix, k);
        sm (cur.bendRange, tgt.bendRange, k);
        sm (cur.modAmount, tgt.modAmount, k);
        sm (cur.lfoRate, tgt.lfoRate, k);
        sm (cur.lfoAmount, tgt.lfoAmount, k);
        sm (cur.extInLevel, tgt.extInLevel, k);
        sm (cur.osc2Fine, tgt.osc2Fine, k);
        sm (cur.osc3Fine, tgt.osc3Fine, k);
        sm (cur.osc1Level, tgt.osc1Level, k);
        sm (cur.osc2Level, tgt.osc2Level, k);
        sm (cur.osc3Level, tgt.osc3Level, k);
        sm (cur.noiseLevel, tgt.noiseLevel, k);
        sm (cur.cutoff, tgt.cutoff, k);
        sm (cur.emphasis, tgt.emphasis, k);
        sm (cur.contourAmt, tgt.contourAmt, k);

        const float ex = extL ? 0.5f * (extL[i] + (extR ? extR[i] : extL[i])) : 0.0f;

        float avg = 0.0f;
        for (int s = 0; s < 2; ++s)
        {
            const float vs = renderSample (sampleRate, dt, ex);
            avg = 0.5f * (vs + decPrev);
            decPrev = vs;
        }

        if (! std::isfinite (avg)) avg = 0.0f;
        avg = clampf (avg, -1.2f, 1.2f);
        outL[i] = avg;
        if (outR) outR[i] = avg;
    }

    // UI meters
    const float env = clampf (ampEnv.level, 0.0f, 1.0f);
    for (int n = 0; n < 128; ++n)
        keyEnv[n].store ((n == lastNote && (gate || ampEnv.active())) ? env : 0.0f, std::memory_order_relaxed);
    activeNoteMeter.store ((gate || ampEnv.active()) ? lastNote : -1, std::memory_order_relaxed);
    ampMeter.store (env, std::memory_order_relaxed);
    modMeter.store (clampf (modSigSm, -1.0f, 1.0f), std::memory_order_relaxed);
    overloadMeter.store (clampf (blockMixPeak, 0.0f, 4.0f), std::memory_order_relaxed);
    blockMixPeak = 0.0f;
}
}