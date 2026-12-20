#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstring>

using namespace juce;
using APVTS = juce::AudioProcessorValueTreeState;
using namespace moog;

namespace
{
    AudioParameterFloat* fP (const char* id, const char* name, float lo, float hi, float def, float interval = 0.0f)
    {
        return new juce::AudioParameterFloat (id, name, juce::NormalisableRange<float> (lo, hi, interval), def);
    }
    AudioParameterChoice* cP (const char* id, const char* name, const char* const* choices, int count, int def)
    {
        juce::StringArray sa;
        for (int i = 0; i < count; ++i) sa.add (choices[i]);
        return new juce::AudioParameterChoice (id, name, sa, def);
    }
    AudioParameterBool* bP (const char* id, const char* name, bool def)
    {
        return new juce::AudioParameterBool (id, name, def);
    }
}

MoogProcessor::MoogProcessor()
    : AudioProcessor (BusesProperties().withInput ("External", juce::AudioChannelSet::stereo(), false)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    refreshPatchTable();
    loadPatch (0);
}

void MoogProcessor::refreshPatchTable()
{
    const Patch* f = factoryPatches();
    const int n = std::min (32, numFactoryPatches());
    for (int i = 0; i < 32; ++i)
    {
        if (i < n)
        {
            memory[(size_t) i] = f[i].p;
            patchNames[(size_t) i] = f[i].name;
        }
        else
        {
            memory[(size_t) i] = Params();
            patchNames[(size_t) i] = "INIT";
        }
    }
    userPatch.fill (false);
}

APVTS::ParameterLayout MoogProcessor::createLayout()
{
    APVTS::ParameterLayout l;
    auto add = [&l](juce::RangedAudioParameter* p) { l.add (std::unique_ptr<juce::RangedAudioParameter> (p)); };
    const Params d; // defaults mirror the parameter model

    // Output
    add (fP (ids::volume, "Volume", 0.0f, 1.0f, d.volume));
    add (fP (ids::masterTune, "Master Tune", -50.0f, 50.0f, d.masterTune));
    add (bP (ids::mainOutput, "Main Output", d.mainOutput));

    // Controllers
    add (bP (ids::glideOn, "Glide", d.glideOn));
    add (bP (ids::oscModOn, "Oscillator Modulation", d.oscModOn));
    add (fP (ids::glideTime, "Glide Time", 0.0f, 1.0f, d.glideTime));
    add (fP (ids::modMix, "Modulation Mix", 0.0f, 1.0f, d.modMix));
    add (fP (ids::bendRange, "Pitch Bend Range", 1.0f, 12.0f, d.bendRange, 1.0f));
    add (fP (ids::modAmount, "Mod Wheel Amount", 0.0f, 1.0f, d.modAmount));
    static const char* const modTargetChoices[] = { "PITCH", "FILTER", "BOTH" };
    add (cP (ids::modTarget, "Modulation Target", modTargetChoices, 3, d.modTarget));
    add (fP (ids::lfoRate, "LFO Rate", 0.0f, 1.0f, d.lfoRate));
    add (fP (ids::lfoAmount, "LFO Amount", 0.0f, 1.0f, d.lfoAmount));
    add (fP (ids::extInLevel, "External Input Level", 0.0f, 1.0f, d.extInLevel));

    static const char* const rangeChoices[] = { "LO", "32'", "16'", "8'", "4'", "2'" };
    static const char* const waveChoices[] = { "TRI", "SAW-TRI", "SAW", "SQUARE", "WIDE", "NARROW" };

    // Oscillator bank
    add (cP (ids::osc1Range, "OSC-1 Range", rangeChoices, 6, d.osc1Range));
    add (cP (ids::osc1Wave, "OSC-1 Waveform", waveChoices, 6, d.osc1Wave));
    add (cP (ids::osc2Range, "OSC-2 Range", rangeChoices, 6, d.osc2Range));
    add (cP (ids::osc2Wave, "OSC-2 Waveform", waveChoices, 6, d.osc2Wave));
    add (fP (ids::osc2Coarse, "OSC-2 Frequency", -7.0f, 7.0f, (float) d.osc2Coarse, 1.0f));
    add (fP (ids::osc2Fine, "OSC-2 Fine Tune", -100.0f, 100.0f, d.osc2Fine));
    add (bP (ids::osc2Sync, "OSC-2 Sync to OSC-1", d.osc2Sync));
    add (cP (ids::osc3Range, "OSC-3 Range", rangeChoices, 6, d.osc3Range));
    add (cP (ids::osc3Wave, "OSC-3 Waveform", waveChoices, 6, d.osc3Wave));
    add (fP (ids::osc3Coarse, "OSC-3 Frequency", -7.0f, 7.0f, (float) d.osc3Coarse, 1.0f));
    add (fP (ids::osc3Fine, "OSC-3 Fine Tune", -100.0f, 100.0f, d.osc3Fine));
    add (bP (ids::osc3Kbd, "OSC-3 Control", d.osc3Kbd));
    add (bP (ids::osc3Sync, "OSC-3 Sync to OSC-1", d.osc3Sync));

    // Mixer
    add (fP (ids::osc1Level, "OSC-1 Level", 0.0f, 1.0f, d.osc1Level));
    add (bP (ids::osc1On, "OSC-1 On", d.osc1On));
    add (fP (ids::osc2Level, "OSC-2 Level", 0.0f, 1.0f, d.osc2Level));
    add (bP (ids::osc2On, "OSC-2 On", d.osc2On));
    add (fP (ids::osc3Level, "OSC-3 Level", 0.0f, 1.0f, d.osc3Level));
    add (bP (ids::osc3On, "OSC-3 On", d.osc3On));
    add (fP (ids::noiseLevel, "Noise Level", 0.0f, 1.0f, d.noiseLevel));
    add (bP (ids::noiseOn, "Noise On", d.noiseOn));
    add (bP (ids::extInOn, "External Input On", d.extInOn));
    add (bP (ids::noisePink, "Pink Noise", d.noisePink));

    // Filter
    add (fP (ids::cutoff, "Cutoff", 0.0f, 1.0f, d.cutoff));
    add (fP (ids::emphasis, "Emphasis", 0.0f, 1.0f, d.emphasis));
    add (fP (ids::contourAmt, "Filter Contour Amount", 0.0f, 1.0f, d.contourAmt));
    add (bP (ids::kbdTrack1, "Keyboard Tracking 1", d.kbdTrack1));
    add (bP (ids::kbdTrack2, "Keyboard Tracking 2", d.kbdTrack2));
    add (bP (ids::fltEnvOn, "Filter Contour Trigger", d.fltEnvOn));
    add (fP (ids::fltA, "Filter Attack", 0.0f, 1.0f, d.fltA));
    add (fP (ids::fltD, "Filter Decay", 0.0f, 1.0f, d.fltD));
    add (fP (ids::fltS, "Filter Sustain", 0.0f, 1.0f, d.fltS));
    add (fP (ids::fltR, "Filter Release", 0.0f, 1.0f, d.fltR));

    // Loudness contour
    add (fP (ids::ampA, "Loudness Attack", 0.0f, 1.0f, d.ampA));
    add (fP (ids::ampD, "Loudness Decay", 0.0f, 1.0f, d.ampD));
    add (fP (ids::ampS, "Loudness Sustain", 0.0f, 1.0f, d.ampS));
    add (fP (ids::ampR, "Loudness Release", 0.0f, 1.0f, d.ampR));
    return l;
}

Params MoogProcessor::readParams() const
{
    Params p;
    auto F = [this](const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto B = [&F](const char* id) { return F (id) >= 0.5f; };
    auto I = [&F](const char* id) { return (int) std::lround (F (id)); };

    p.volume = F (ids::volume);
    p.masterTune = F (ids::masterTune);
    p.mainOutput = B (ids::mainOutput);

    p.glideOn = B (ids::glideOn);
    p.oscModOn = B (ids::oscModOn);
    p.glideTime = F (ids::glideTime);
    p.modMix = F (ids::modMix);
    p.bendRange = F (ids::bendRange);
    p.modAmount = F (ids::modAmount);
    p.modTarget = I (ids::modTarget);
    p.lfoRate = F (ids::lfoRate);
    p.lfoAmount = F (ids::lfoAmount);
    p.extInLevel = F (ids::extInLevel);

    p.osc1Range = I (ids::osc1Range);
    p.osc1Wave = I (ids::osc1Wave);
    p.osc2Range = I (ids::osc2Range);
    p.osc2Wave = I (ids::osc2Wave);
    p.osc2Coarse = I (ids::osc2Coarse);
    p.osc2Fine = F (ids::osc2Fine);
    p.osc2Sync = B (ids::osc2Sync);
    p.osc3Range = I (ids::osc3Range);
    p.osc3Wave = I (ids::osc3Wave);
    p.osc3Coarse = I (ids::osc3Coarse);
    p.osc3Fine = F (ids::osc3Fine);
    p.osc3Kbd = B (ids::osc3Kbd);
    p.osc3Sync = B (ids::osc3Sync);

    p.osc1Level = F (ids::osc1Level);
    p.osc1On = B (ids::osc1On);
    p.osc2Level = F (ids::osc2Level);
    p.osc2On = B (ids::osc2On);
    p.osc3Level = F (ids::osc3Level);
    p.osc3On = B (ids::osc3On);
    p.noiseLevel = F (ids::noiseLevel);
    p.noiseOn = B (ids::noiseOn);
    p.extInOn = B (ids::extInOn);
    p.noisePink = B (ids::noisePink);

    p.cutoff = F (ids::cutoff);
    p.emphasis = F (ids::emphasis);
    p.contourAmt = F (ids::contourAmt);
    p.kbdTrack1 = B (ids::kbdTrack1);
    p.kbdTrack2 = B (ids::kbdTrack2);
    p.fltEnvOn = B (ids::fltEnvOn);
    p.fltA = F (ids::fltA);
    p.fltD = F (ids::fltD);
    p.fltS = F (ids::fltS);
    p.fltR = F (ids::fltR);

    p.ampA = F (ids::ampA);
    p.ampD = F (ids::ampD);
    p.ampS = F (ids::ampS);
    p.ampR = F (ids::ampR);
    return p;
}

void MoogProcessor::writeParams (const Params& p)
{
    auto S = [this](const char* id, float actual)
    {
        if (auto* par = apvts.getParameter (id))
        {
            par->beginChangeGesture();
            par->setValueNotifyingHost (par->convertTo0to1 (actual));
            par->endChangeGesture();
        }
    };
    S (ids::volume, p.volume);
    S (ids::masterTune, p.masterTune);
    S (ids::mainOutput, p.mainOutput ? 1.0f : 0.0f);

    S (ids::glideOn, p.glideOn ? 1.0f : 0.0f);
    S (ids::oscModOn, p.oscModOn ? 1.0f : 0.0f);
    S (ids::glideTime, p.glideTime);
    S (ids::modMix, p.modMix);
    S (ids::bendRange, p.bendRange);
    S (ids::modAmount, p.modAmount);
    S (ids::modTarget, (float) p.modTarget);
    S (ids::lfoRate, p.lfoRate);
    S (ids::lfoAmount, p.lfoAmount);
    S (ids::extInLevel, p.extInLevel);

    S (ids::osc1Range, (float) p.osc1Range);
    S (ids::osc1Wave, (float) p.osc1Wave);
    S (ids::osc2Range, (float) p.osc2Range);
    S (ids::osc2Wave, (float) p.osc2Wave);
    S (ids::osc2Coarse, (float) p.osc2Coarse);
    S (ids::osc2Fine, p.osc2Fine);
    S (ids::osc2Sync, p.osc2Sync ? 1.0f : 0.0f);
    S (ids::osc3Range, (float) p.osc3Range);
    S (ids::osc3Wave, (float) p.osc3Wave);
    S (ids::osc3Coarse, (float) p.osc3Coarse);
    S (ids::osc3Fine, p.osc3Fine);
    S (ids::osc3Kbd, p.osc3Kbd ? 1.0f : 0.0f);
    S (ids::osc3Sync, p.osc3Sync ? 1.0f : 0.0f);

    S (ids::osc1Level, p.osc1Level);
    S (ids::osc1On, p.osc1On ? 1.0f : 0.0f);
    S (ids::osc2Level, p.osc2Level);
    S (ids::osc2On, p.osc2On ? 1.0f : 0.0f);
    S (ids::osc3Level, p.osc3Level);
    S (ids::osc3On, p.osc3On ? 1.0f : 0.0f);
    S (ids::noiseLevel, p.noiseLevel);
    S (ids::noiseOn, p.noiseOn ? 1.0f : 0.0f);
    S (ids::extInOn, p.extInOn ? 1.0f : 0.0f);
    S (ids::noisePink, p.noisePink ? 1.0f : 0.0f);

    S (ids::cutoff, p.cutoff);
    S (ids::emphasis, p.emphasis);
    S (ids::contourAmt, p.contourAmt);
    S (ids::kbdTrack1, p.kbdTrack1 ? 1.0f : 0.0f);
    S (ids::kbdTrack2, p.kbdTrack2 ? 1.0f : 0.0f);
    S (ids::fltEnvOn, p.fltEnvOn ? 1.0f : 0.0f);
    S (ids::fltA, p.fltA);
    S (ids::fltD, p.fltD);
    S (ids::fltS, p.fltS);
    S (ids::fltR, p.fltR);

    S (ids::ampA, p.ampA);
    S (ids::ampD, p.ampD);
    S (ids::ampS, p.ampS);
    S (ids::ampR, p.ampR);
}

void MoogProcessor::loadPatch (int idx)
{
    if (idx < 0 || idx >= 32) return;
    writeParams (memory[(size_t) idx]);
    currentPatch.store (idx);
    manual.store (false);
}

void MoogProcessor::writePatch()
{
    int idx = currentPatch.load();
    if (idx < 0 || idx >= 32) return;
    memory[(size_t) idx] = readParams();
    userPatch[(size_t) idx] = true;
    manual.store (false);
}

void MoogProcessor::setManual (bool m) { manual.store (m); }

void MoogProcessor::pushParams()
{
    engine.setParams (readParams());
}

void MoogProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
    engine.prepare (fs);
    monoScratch.setSize (1, std::max (64, samplesPerBlock));
    extScratch.setSize (2, std::max (64, samplesPerBlock));
    pushParams();
}

bool MoogProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    const auto in = layouts.getMainInputChannelSet();
    if (! in.isDisabled() && in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono())
        return false;
    return true;
}

void MoogProcessor::uiNoteOn (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
}

void MoogProcessor::uiNoteOff (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
}

void MoogProcessor::uiAllNotesOff()
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::controllerEvent (1, 123, 0), 0);
}

void MoogProcessor::uiSetPitchBend (float normalised)
{
    pitchBendNorm.store (juce::jlimit (-1.0f, 1.0f, normalised));
}

void MoogProcessor::uiSetModWheel (float normalised)
{
    modWheelNorm.store (juce::jlimit (0.0f, 1.0f, normalised));
}

void MoogProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (nch == 0 || n <= 0) return;

    pushParams();
    engine.setPitchBend (pitchBendNorm.load());
    engine.setModWheel (modWheelNorm.load());

    // Capture the optional External Input bus before overwriting the buffer.
    const bool hasInput = getTotalNumInputChannels() > 0;
    float* extL = nullptr;
    float* extR = nullptr;
    if (hasInput)
    {
        if (extScratch.getNumSamples() < n) extScratch.setSize (2, n, false, false, true);
        extScratch.copyFrom (0, 0, buffer, 0, 0, n);
        extScratch.copyFrom (1, 0, buffer, std::min (1, nch - 1), 0, n);
        extL = extScratch.getWritePointer (0);
        extR = extScratch.getWritePointer (1);
    }

    float* L = buffer.getWritePointer (0);
    float* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        if (monoScratch.getNumSamples() < n) monoScratch.setSize (1, n, false, false, true);
        R = monoScratch.getWritePointer (0);
    }
    for (int c = 2; c < nch; ++c)
        buffer.clear (c, 0, n);

    {
        const juce::SpinLock::ScopedLockType sl (uiLock);
        for (const auto meta : uiMidi)
            midi.addEvent (meta.getMessage(), 0);
        uiMidi.clear();
    }

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        if (t > pos)
        {
            engine.process (L + pos, R + pos, t - pos,
                            extL ? extL + pos : nullptr, extR ? extR + pos : nullptr);
            pos = t;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff();
        else if (m.isPitchWheel())
        {
            const float norm = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f;
            pitchBendNorm.store (norm);
            engine.setPitchBend (norm);
        }
        else if (m.isController() && m.getControllerNumber() == 1)
        {
            const float v = m.getControllerValue() / 127.0f;
            modWheelNorm.store (v);
            engine.setModWheel (v);
        }
    }
    if (pos < n)
        engine.process (L + pos, R + pos, n - pos,
                        extL ? extL + pos : nullptr, extR ? extR + pos : nullptr);

    if (nch == 1)
    {
        const float* r = monoScratch.getReadPointer (0);
        for (int i = 0; i < n; ++i)
            L[i] = 0.5f * (L[i] + r[i]);
    }
}

void MoogProcessor::setCurrentProgram (int index) { loadPatch (index); }

const juce::String MoogProcessor::getProgramName (int index)
{
    if (index < 0 || index >= 32) return {};
    return patchNames[(size_t) index];
}

void MoogProcessor::changeProgramName (int, const juce::String&) {}

void MoogProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (! xml) return;

    xml->setAttribute ("cur", currentPatch.load());
    xml->setAttribute ("manual", manual.load() ? 1 : 0);

    juce::MemoryBlock mb;
    mb.append (memory.data(), sizeof (Params) * 32);
    mb.append (userPatch.data(), 32);
    xml->setAttribute ("mem", juce::Base64::toBase64 (mb.getData(), mb.getSize()));

    copyXmlToBinary (*xml, destData);
}

void MoogProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (! xml || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    juce::MemoryOutputStream mos;
    if (juce::Base64::convertFromBase64 (mos, xml->getStringAttribute ("mem")))
    {
        const size_t need = sizeof (Params) * 32 + 32;
        if (mos.getDataSize() == need)
        {
            std::memcpy (memory.data(), mos.getData(), sizeof (Params) * 32);
            std::memcpy (userPatch.data(), (const char*) mos.getData() + sizeof (Params) * 32, 32);
        }
    }

    currentPatch.store (juce::jlimit (0, 31, xml->getIntAttribute ("cur", 0)));
    manual.store (xml->getIntAttribute ("manual", 0) != 0);
}

juce::AudioProcessorEditor* MoogProcessor::createEditor()
{
    return new MoogEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MoogProcessor();
}