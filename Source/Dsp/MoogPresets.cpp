#include "MoogParams.h"
#include <functional>
#include <vector>

namespace moog
{
static const Patch* buildPatches()
{
    static std::vector<Patch> patches;
    if (! patches.empty()) return patches.data();

    auto add = [](const char* name, const std::function<void (Params&)>& fn)
    {
        Params p;
        p.osc1On = true;
        p.osc2On = true;
        p.osc3On = false;
        p.noiseOn = false;
        p.osc3Range = R_LO;
        p.osc3Wave = W_TRI;
        p.osc3Kbd = false;
        p.osc3Coarse = 0; p.osc3Fine = 0.000f; p.lfoRate = 0.6663f;
        fn (p);
        patches.push_back ({ name, p });
    };

    // ================= BANK A : BASS =================
    add ("FAT BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_16; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -21.000f; p.osc2Level = 0.78f;
        p.osc3Range = R_32; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Level = 0.58f; p.osc3On = true;
        p.cutoff = 0.34f; p.emphasis = 0.32f; p.contourAmt = 0.56f;
        p.kbdTrack1 = true;
        p.fltA = 0.002f; p.fltD = 0.32f; p.fltS = 0.14f; p.fltR = 0.15f;
        p.ampA = 0.002f; p.ampD = 0.30f; p.ampS = 0.90f; p.ampR = 0.12f;
    });
    add ("SUB BASS", [](Params& p)
    {
        p.osc1Range = R_32; p.osc1Wave = W_TRI; p.osc1Level = 0.78f;
        p.osc2Range = R_16; p.osc2Wave = W_TRI; p.osc2Coarse = 0; p.osc2Fine = 0.000f; p.osc2Level = 0.42f;
        p.osc3Range = R_32; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Level = 0.30f; p.osc3On = true;
        p.cutoff = 0.30f; p.emphasis = 0.12f; p.contourAmt = 0.22f;
        p.fltA = 0.006f; p.fltD = 0.34f; p.fltS = 0.30f; p.fltR = 0.20f;
        p.ampA = 0.008f; p.ampD = 0.28f; p.ampS = 0.95f; p.ampR = 0.15f;
    });
    add ("FUNK BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_16; p.osc2Wave = W_SQUARE; p.osc2Coarse = 0; p.osc2Fine = 17.500f; p.osc2Level = 0.55f;
        p.osc3Range = R_32; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Level = 0.48f; p.osc3On = true;
        p.cutoff = 0.28f; p.emphasis = 0.55f; p.contourAmt = 0.62f;
        p.kbdTrack1 = true;
        p.fltA = 0.001f; p.fltD = 0.22f; p.fltS = 0.05f; p.fltR = 0.10f;
        p.ampA = 0.001f; p.ampD = 0.28f; p.ampS = 0.78f; p.ampR = 0.08f;
    });
    add ("ACID LINE", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.88f;
        p.osc2On = false; p.osc3On = false;
        p.cutoff = 0.22f; p.emphasis = 0.78f; p.contourAmt = 0.70f;
        p.kbdTrack1 = true; p.glideOn = true; p.glideTime = 0.18f;
        p.fltA = 0.001f; p.fltD = 0.26f; p.fltS = 0.02f; p.fltR = 0.10f;
        p.ampA = 0.001f; p.ampD = 0.26f; p.ampS = 0.80f; p.ampR = 0.07f;
    });
    add ("RUBBER BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SQUARE; p.osc1Level = 0.80f;
        p.osc2Range = R_16; p.osc2Wave = W_WIDE; p.osc2Level = 0.48f;
        p.osc3Range = R_32; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Level = 0.42f; p.osc3On = true;
        p.cutoff = 0.30f; p.emphasis = 0.28f; p.contourAmt = 0.45f;
        p.glideOn = true; p.glideTime = 0.16f;
        p.fltA = 0.002f; p.fltD = 0.30f; p.fltS = 0.15f; p.fltR = 0.15f;
        p.ampA = 0.003f; p.ampD = 0.3f; p.ampS = 0.84f; p.ampR = 0.12f;
    });
    add ("GROWL BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_16; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -31.500f; p.osc2Level = 0.78f;
        p.osc3Range = R_16; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 28.000f; p.osc3Level = 0.66f; p.osc3On = true;
        p.cutoff = 0.32f; p.emphasis = 0.62f; p.contourAmt = 0.50f;
        p.kbdTrack1 = true;
        p.fltA = 0.002f; p.fltD = 0.35f; p.fltS = 0.20f; p.fltR = 0.18f;
        p.ampA = 0.002f; p.ampD = 0.30f; p.ampS = 0.86f; p.ampR = 0.15f;
        p.noiseOn = true; p.noiseLevel = 0.12f; p.noisePink = false;
    });
    add ("MOOG BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = 0.000f; p.osc2Level = 0.72f;
        p.osc3Range = R_8; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = -17.500f; p.osc3Level = 0.60f; p.osc3On = true;
        p.cutoff = 0.36f; p.emphasis = 0.38f; p.contourAmt = 0.60f;
        p.kbdTrack1 = true;
        p.fltA = 0.002f; p.fltD = 0.34f; p.fltS = 0.15f; p.fltR = 0.18f;
        p.ampA = 0.002f; p.ampD = 0.3f; p.ampS = 0.90f; p.ampR = 0.12f;
    });
    add ("PICK BASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_TRI; p.osc1Level = 0.76f;
        p.osc2Range = R_8; p.osc2Wave = W_WIDE; p.osc2Level = 0.45f;
        p.osc3Range = R_32; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Level = 0.50f; p.osc3On = true;
        p.cutoff = 0.42f; p.emphasis = 0.35f; p.contourAmt = 0.55f;
        p.kbdTrack1 = true;
        p.fltA = 0.001f; p.fltD = 0.15f; p.fltS = 0.0f; p.fltR = 0.08f;
        p.ampA = 0.001f; p.ampD = 0.18f; p.ampS = 0.65f; p.ampR = 0.10f;
    });

    // ================= BANK B : LEAD =================
    add ("CLASSIC LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -24.500f; p.osc2Level = 0.72f;
        p.osc3Range = R_8; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 17.500f; p.osc3Level = 0.52f; p.osc3On = true;
        p.cutoff = 0.50f; p.emphasis = 0.35f; p.contourAmt = 0.45f;
        p.kbdTrack1 = true; p.glideOn = true; p.glideTime = 0.12f;
        p.fltA = 0.004f; p.fltD = 0.30f; p.fltS = 0.35f; p.fltR = 0.20f;
        p.ampA = 0.012f; p.ampD = 0.25f; p.ampS = 0.90f; p.ampR = 0.20f;
    });
    add ("SOLO LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.86f;
        p.osc2Range = R_4; p.osc2Wave = W_SQUARE; p.osc2Level = 0.42f;
        p.osc3On = false; // OSC-3 stays as vibrato LFO source
        p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false; p.osc3Coarse = 0; p.osc3Fine = 6.250f; p.lfoRate = 0.6996f;
        p.cutoff = 0.56f; p.emphasis = 0.42f; p.contourAmt = 0.38f;
        p.glideOn = true; p.glideTime = 0.14f; p.modTarget = 2;
        p.fltD = 0.3f; p.ampA = 0.01f; p.ampD = 0.25f; p.ampS = 0.92f; p.ampR = 0.18f;
    });
    add ("THIRD LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 3; p.osc2Fine = 0.000f; p.osc2Level = 0.55f;
        p.osc3Range = R_8; p.osc3Wave = W_SQUARE; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = -21.000f; p.osc3Level = 0.42f; p.osc3On = true;
        p.cutoff = 0.52f; p.emphasis = 0.30f; p.contourAmt = 0.40f;
        p.kbdTrack1 = true; p.glideOn = true; p.glideTime = 0.10f;
        p.fltD = 0.3f; p.fltS = 0.35f; p.ampS = 0.90f; p.ampR = 0.2f;
    });
    add ("FIFTH LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SQUARE; p.osc2Coarse = 5; p.osc2Fine = 0.000f; p.osc2Level = 0.52f;
        p.osc3Range = R_4; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 0.000f; p.osc3Level = 0.40f; p.osc3On = true;
        p.cutoff = 0.50f; p.emphasis = 0.35f; p.contourAmt = 0.45f;
        p.kbdTrack1 = true; p.glideOn = true; p.glideTime = 0.10f;
        p.fltD = 0.3f; p.fltS = 0.35f; p.ampS = 0.90f; p.ampR = 0.2f;
    });
    add ("FAT LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -31.500f; p.osc2Level = 0.78f;
        p.osc3Range = R_8; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 26.600f; p.osc3Level = 0.68f; p.osc3On = true;
        p.cutoff = 0.55f; p.emphasis = 0.28f; p.contourAmt = 0.42f;
        p.glideOn = true; p.glideTime = 0.10f;
        p.fltA = 0.005f; p.fltD = 0.3f; p.fltS = 0.4f; p.fltR = 0.22f;
        p.ampA = 0.01f; p.ampD = 0.25f; p.ampS = 0.92f; p.ampR = 0.2f;
    });
    add ("WHISTLE LEAD", [](Params& p)
    {
        p.osc1Range = R_4; p.osc1Wave = W_TRI; p.osc1Level = 0.86f;
        p.osc2Range = R_4; p.osc2Wave = W_TRI; p.osc2Coarse = 0; p.osc2Fine = 8.400f; p.osc2Level = 0.32f;
        p.osc3On = false; p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false; p.osc3Coarse = 0; p.osc3Fine = 3.750f; p.lfoRate = 0.6863f;
        p.cutoff = 0.72f; p.emphasis = 0.20f; p.contourAmt = 0.25f;
        p.glideOn = true; p.glideTime = 0.18f; p.modTarget = 2;
        p.fltD = 0.3f; p.fltS = 0.5f;
        p.ampA = 0.02f; p.ampD = 0.3f; p.ampS = 0.95f; p.ampR = 0.25f;
    });
    add ("BRIGHT LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_NARROW; p.osc1Level = 0.76f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = 7.000f; p.osc2Level = 0.52f;
        p.osc3Range = R_8; p.osc3Wave = W_SQUARE; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 0.000f; p.osc3Level = 0.35f; p.osc3On = true;
        p.cutoff = 0.62f; p.emphasis = 0.40f; p.contourAmt = 0.45f;
        p.glideOn = true; p.glideTime = 0.12f;
        p.fltD = 0.28f; p.fltS = 0.4f; p.ampS = 0.9f; p.ampR = 0.18f;
    });
    add ("SCREAM LEAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_WIDE; p.osc2Coarse = 0; p.osc2Fine = 24.500f; p.osc2Level = 0.52f;
        p.osc3On = false; p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false; p.osc3Coarse = 0; p.osc3Fine = 0.000f; p.lfoRate = 0.6663f;
        p.cutoff = 0.48f; p.emphasis = 0.72f; p.contourAmt = 0.50f;
        p.kbdTrack1 = true; p.glideOn = true; p.glideTime = 0.12f; p.modTarget = 2;
        p.fltA = 0.004f; p.fltD = 0.30f; p.fltS = 0.4f; p.fltR = 0.2f;
        p.ampA = 0.01f; p.ampD = 0.25f; p.ampS = 0.9f; p.ampR = 0.2f;
    });

    // ================= BANK C : PAD / BRASS / KEYS =================
    add ("BRASS SECTION", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.76f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -21.000f; p.osc2Level = 0.72f;
        p.osc3Range = R_8; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 17.500f; p.osc3Level = 0.50f; p.osc3On = true;
        p.cutoff = 0.38f; p.emphasis = 0.25f; p.contourAmt = 0.55f;
        p.kbdTrack1 = true;
        p.fltA = 0.12f; p.fltD = 0.40f; p.fltS = 0.35f; p.fltR = 0.30f;
        p.ampA = 0.06f; p.ampD = 0.35f; p.ampS = 0.85f; p.ampR = 0.30f;
    });
    add ("SOFT BRASS", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_TRI; p.osc1Level = 0.66f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -14.000f; p.osc2Level = 0.55f;
        p.osc3Range = R_8; p.osc3Wave = W_TRI; p.osc3Kbd = true; p.osc3Level = 0.32f; p.osc3On = true;
        p.cutoff = 0.42f; p.emphasis = 0.18f; p.contourAmt = 0.40f;
        p.kbdTrack1 = true;
        p.fltA = 0.10f; p.fltD = 0.42f; p.fltS = 0.4f; p.fltR = 0.35f;
        p.ampA = 0.08f; p.ampD = 0.4f; p.ampS = 0.9f; p.ampR = 0.35f;
    });
    add ("STRINGS ENSEMBLE", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.72f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -38.500f; p.osc2Level = 0.72f;
        p.osc3Range = R_8; p.osc3Wave = W_SAW; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 33.600f; p.osc3Level = 0.56f; p.osc3On = true;
        p.cutoff = 0.48f; p.emphasis = 0.22f; p.contourAmt = 0.32f;
        p.kbdTrack1 = true; p.modTarget = 2;
        p.fltA = 0.25f; p.fltD = 0.50f; p.fltS = 0.50f; p.fltR = 0.40f;
        p.ampA = 0.18f; p.ampD = 0.5f; p.ampS = 0.9f; p.ampR = 0.5f;
    });
    add ("WARM PAD", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_TRI; p.osc1Level = 0.76f;
        p.osc2Range = R_16; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = 14.000f; p.osc2Level = 0.45f;
        p.osc3Range = R_8; p.osc3Wave = W_SQUARE; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = -12.600f; p.osc3Level = 0.32f; p.osc3On = true;
        p.cutoff = 0.40f; p.emphasis = 0.15f; p.contourAmt = 0.28f;
        p.fltA = 0.30f; p.fltD = 0.5f; p.fltS = 0.5f; p.fltR = 0.45f;
        p.ampA = 0.25f; p.ampD = 0.5f; p.ampS = 0.9f; p.ampR = 0.55f;
        p.noiseOn = true; p.noiseLevel = 0.06f; p.noisePink = true;
    });
    add ("GLASS PAD", [](Params& p)
    {
        p.osc1Range = R_4; p.osc1Wave = W_TRI; p.osc1Level = 0.70f;
        p.osc2Range = R_8; p.osc2Wave = W_TRI; p.osc2Coarse = 0; p.osc2Fine = 15.400f; p.osc2Level = 0.50f;
        p.osc3Range = R_8; p.osc3Wave = W_TRI; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = -21.000f; p.osc3Level = 0.36f; p.osc3On = true;
        p.cutoff = 0.70f; p.emphasis = 0.25f; p.contourAmt = 0.22f;
        p.modTarget = 2;
        p.fltA = 0.22f; p.fltD = 0.5f; p.fltS = 0.55f; p.fltR = 0.5f;
        p.ampA = 0.20f; p.ampD = 0.5f; p.ampS = 0.9f; p.ampR = 0.5f;
        p.noiseOn = true; p.noiseLevel = 0.10f; p.noisePink = true;
    });
    add ("CLICK ORGAN", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SQUARE; p.osc1Level = 0.72f;
        p.osc2Range = R_4; p.osc2Wave = W_SQUARE; p.osc2Level = 0.55f;
        p.osc3Range = R_16; p.osc3Wave = W_SQUARE; p.osc3Kbd = true; p.osc3Level = 0.50f; p.osc3On = true;
        p.cutoff = 0.56f; p.emphasis = 0.15f; p.contourAmt = 0.30f;
        p.kbdTrack1 = true;
        p.fltA = 0.004f; p.fltD = 0.12f; p.fltS = 0.0f; p.fltR = 0.07f;
        p.ampA = 0.002f; p.ampD = 0.08f; p.ampS = 0.95f; p.ampR = 0.06f;
        p.noiseOn = true; p.noiseLevel = 0.06f; p.noisePink = false;
    });
    add ("ELECTRIC PIANO", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_TRI; p.osc1Level = 0.80f;
        p.osc2Range = R_8; p.osc2Wave = W_WIDE; p.osc2Coarse = 0; p.osc2Fine = 0.000f; p.osc2Level = 0.42f;
        p.osc3Range = R_16; p.osc3Wave = W_TRI; p.osc3Kbd = true; p.osc3Level = 0.28f; p.osc3On = true;
        p.cutoff = 0.46f; p.emphasis = 0.22f; p.contourAmt = 0.50f;
        p.kbdTrack1 = true;
        p.fltA = 0.002f; p.fltD = 0.28f; p.fltS = 0.08f; p.fltR = 0.18f;
        p.ampA = 0.002f; p.ampD = 0.45f; p.ampS = 0.25f; p.ampR = 0.20f;
    });
    add ("BELL KEYS", [](Params& p)
    {
        p.osc1Range = R_4; p.osc1Wave = W_TRI; p.osc1Level = 0.72f;
        p.osc2Range = R_2; p.osc2Wave = W_WIDE; p.osc2Coarse = 0; p.osc2Fine = 0.000f; p.osc2Level = 0.34f;
        p.osc3Range = R_8; p.osc3Wave = W_TRI; p.osc3Kbd = true; p.osc3Coarse = 0; p.osc3Fine = 0.000f; p.osc3Level = 0.26f; p.osc3On = true;
        p.cutoff = 0.68f; p.emphasis = 0.38f; p.contourAmt = 0.55f;
        p.fltA = 0.002f; p.fltD = 0.35f; p.fltS = 0.05f; p.fltR = 0.35f;
        p.ampA = 0.002f; p.ampD = 0.50f; p.ampS = 0.20f; p.ampR = 0.35f;
        p.noiseOn = true; p.noiseLevel = 0.05f; p.noisePink = true;
    });

    // ================= BANK D : FX / PERC / INIT =================
    add ("SPACE DRONE", [](Params& p)
    {
        p.osc1Range = R_16; p.osc1Wave = W_SAW; p.osc1Level = 0.66f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -28.000f; p.osc2Level = 0.55f;
        p.osc3On = false; p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false; p.osc3Coarse = 0; p.osc3Fine = 15.000f; p.lfoRate = 0.7463f;
        p.cutoff = 0.38f; p.emphasis = 0.45f; p.contourAmt = 0.25f;
        p.kbdTrack1 = true; p.modTarget = 2;
        p.fltA = 0.30f; p.fltD = 0.6f; p.fltS = 0.6f; p.fltR = 0.5f;
        p.ampA = 0.30f; p.ampD = 0.6f; p.ampS = 0.95f; p.ampR = 0.6f;
        p.noiseOn = true; p.noiseLevel = 0.08f; p.noisePink = true;
    });
    add ("WIND STORM", [](Params& p)
    {
        p.osc1On = false; p.osc2On = false; p.osc3On = false;
        p.noiseOn = true; p.noiseLevel = 0.85f; p.noisePink = true;
        p.cutoff = 0.42f; p.emphasis = 0.55f; p.contourAmt = 0.40f;
        p.kbdTrack2 = true; p.modTarget = 2;
        p.fltA = 0.35f; p.fltD = 0.6f; p.fltS = 0.6f; p.fltR = 0.5f;
        p.ampA = 0.35f; p.ampD = 0.5f; p.ampS = 0.9f; p.ampR = 0.5f;
    });
    add ("SLOW SIREN", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.82f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -42.000f; p.osc2Level = 0.55f;
        p.osc3On = false; p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false;
        p.cutoff = 0.50f; p.emphasis = 0.65f; p.contourAmt = 0.50f;
        p.glideOn = true; p.glideTime = 0.55f; p.modTarget = 2;
        p.fltD = 0.35f; p.fltS = 0.4f; p.ampA = 0.01f; p.ampS = 0.92f; p.ampR = 0.25f;
    });
    add ("LASER ZAP", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.90f;
        p.osc2On = false; p.osc3On = false;
        p.cutoff = 0.22f; p.emphasis = 0.72f; p.contourAmt = 0.80f;
        p.kbdTrack2 = true;
        p.fltA = 0.001f; p.fltD = 0.12f; p.fltS = 0.0f; p.fltR = 0.15f;
        p.ampA = 0.001f; p.ampD = 0.16f; p.ampS = 0.10f; p.ampR = 0.20f;
        p.noiseOn = true; p.noiseLevel = 0.08f; p.noisePink = false;
    });
    add ("BUBBLE FX", [](Params& p)
    {
        p.osc1Range = R_4; p.osc1Wave = W_WIDE; p.osc1Level = 0.72f;
        p.osc2Range = R_8; p.osc2Wave = W_SQUARE; p.osc2Coarse = 0; p.osc2Fine = 14.000f; p.osc2Level = 0.42f;
        p.osc3On = false; p.osc3Range = R_LO; p.osc3Wave = W_TRI; p.osc3Kbd = false;
        p.cutoff = 0.50f; p.emphasis = 0.70f; p.contourAmt = 0.45f;
        p.kbdTrack2 = true; p.glideOn = true; p.glideTime = 0.45f;
        p.fltA = 0.002f; p.fltD = 0.18f; p.fltS = 0.10f; p.fltR = 0.2f;
        p.ampA = 0.002f; p.ampD = 0.22f; p.ampS = 0.60f; p.ampR = 0.25f;
    });
    add ("THUNDER", [](Params& p)
    {
        p.osc1Range = R_32; p.osc1Wave = W_SAW; p.osc1Level = 0.78f;
        p.osc2On = false; p.osc3On = false;
        p.noiseOn = true; p.noiseLevel = 0.90f; p.noisePink = true;
        p.cutoff = 0.25f; p.emphasis = 0.35f; p.contourAmt = 0.50f;
        p.fltA = 0.01f; p.fltD = 0.55f; p.fltS = 0.20f; p.fltR = 0.45f;
        p.ampA = 0.005f; p.ampD = 0.60f; p.ampS = 0.50f; p.ampR = 0.50f;
    });
    add ("CHIME FX", [](Params& p)
    {
        p.osc1Range = R_4; p.osc1Wave = W_TRI; p.osc1Level = 0.72f;
        p.osc2Range = R_4; p.osc2Wave = W_SQUARE; p.osc2Coarse = 0; p.osc2Fine = 0.000f; p.osc2Level = 0.34f;
        p.osc3Range = R_2; p.osc3Wave = W_TRI; p.osc3Kbd = true; p.osc3Level = 0.26f; p.osc3On = true;
        p.cutoff = 0.65f; p.emphasis = 0.55f; p.contourAmt = 0.50f;
        p.fltA = 0.002f; p.fltD = 0.30f; p.fltS = 0.05f; p.fltR = 0.45f;
        p.ampA = 0.002f; p.ampD = 0.50f; p.ampS = 0.15f; p.ampR = 0.50f;
        p.noiseOn = true; p.noiseLevel = 0.06f; p.noisePink = true;
    });
    add ("INIT MOOG", [](Params& p)
    {
        p.osc1Range = R_8; p.osc1Wave = W_SAW; p.osc1Level = 0.76f;
        p.osc2Range = R_8; p.osc2Wave = W_SAW; p.osc2Coarse = 0; p.osc2Fine = -21.000f; p.osc2Level = 0.60f;
        p.osc3On = false;
        p.cutoff = 0.56f; p.emphasis = 0.25f; p.contourAmt = 0.36f;
        p.kbdTrack1 = true;
        p.fltD = 0.36f; p.fltS = 0.25f;
    });

    return patches.data();
}

const Patch* factoryPatches() { return buildPatches(); }
int numFactoryPatches() { return 32; }
}