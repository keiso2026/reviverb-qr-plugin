#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

RetroVerbQrAudioProcessor::RetroVerbQrAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter   = apvts.getRawParameterValue (bypassParameterID);
    programParameter  = apvts.getRawParameterValue (programParameterID);
    roomSizeParameter = apvts.getRawParameterValue (roomSizeParameterID);
    decayParameter    = apvts.getRawParameterValue (decayParameterID);
    preDelayParameter = apvts.getRawParameterValue (preDelayParameterID);
    bassDecayParameter = apvts.getRawParameterValue (bassDecayParameterID);
    dampingParameter  = apvts.getRawParameterValue (dampingParameterID);
    densityParameter  = apvts.getRawParameterValue (densityParameterID);
    lowCutParameter   = apvts.getRawParameterValue (lowCutParameterID);
    highCutParameter  = apvts.getRawParameterValue (highCutParameterID);
    widthParameter    = apvts.getRawParameterValue (widthParameterID);
    mixParameter      = apvts.getRawParameterValue (mixParameterID);
    outputParameter   = apvts.getRawParameterValue (outputParameterID);
    freezeParameter   = apvts.getRawParameterValue (freezeParameterID);
    presetParameter   = apvts.getRawParameterValue (presetParameterID);
}
RetroVerbQrAudioProcessor::~RetroVerbQrAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout RetroVerbQrAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { programParameterID, 1 }, "Program",
        juce::StringArray { "Room", "Small Room", "Hall", "Space" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { roomSizeParameterID, 1 }, "Room Size",
        makeLogRange (30.0f, 30000.0f, 1.0f), 1000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("m3")
            .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " m3"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.3f, 20.0f, 0.01f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { bassDecayParameterID, 1 }, "Bass Decay",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { dampingParameterID, 1 }, "Damping",
        makeLogRange (2000.0f, 16000.0f, 10.0f), 9000.0f, hzAttributes));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { densityParameterID, 1 }, "Density",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 85.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowCutParameterID, 1 }, "Low Cut",
        makeLogRange (20.0f, 500.0f, 1.0f), 60.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highCutParameterID, 1 }, "High Cut",
        makeLogRange (4000.0f, 20000.0f, 10.0f), 15000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { widthParameterID, 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { freezeParameterID, 1 }, "Freeze", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "Natural Vocal", "Piano Room", "Large Hall", "Frozen Space",
                            "Small Vocal Booth", "Drum Room", "Acoustic Guitar", "Strings Hall",
                            "Cathedral", "Dark Ambient", "Bright Air",
                            "Living Room", "Wardrobe", "Oil Tank", "Cave", "Railway Station",
                            "Swimming Pool", "Backyard", "Basilica" }, 0));
    return layout;
}

void RetroVerbQrAudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

//==============================================================================
// Parameter snapshots (user presets + A/B)

namespace
{
// Every parameter except the factory preset selector. Freeze and
// Bypass are included on purpose: Freeze is a sound-defining state
// (a held tail is part of the saved sound), so user presets and A/B
// slots store and restore it - unlike the factory "Frozen Space"
// preset, which deliberately does not latch Freeze.
const char* const snapshotParameterIDs[] = {
    RetroVerbQrAudioProcessor::bypassParameterID,
    RetroVerbQrAudioProcessor::programParameterID,
    RetroVerbQrAudioProcessor::roomSizeParameterID,
    RetroVerbQrAudioProcessor::decayParameterID,
    RetroVerbQrAudioProcessor::preDelayParameterID,
    RetroVerbQrAudioProcessor::bassDecayParameterID,
    RetroVerbQrAudioProcessor::dampingParameterID,
    RetroVerbQrAudioProcessor::densityParameterID,
    RetroVerbQrAudioProcessor::lowCutParameterID,
    RetroVerbQrAudioProcessor::highCutParameterID,
    RetroVerbQrAudioProcessor::widthParameterID,
    RetroVerbQrAudioProcessor::mixParameterID,
    RetroVerbQrAudioProcessor::outputParameterID,
    RetroVerbQrAudioProcessor::freezeParameterID,
};
} // namespace

rvqr::ParameterSnapshot RetroVerbQrAudioProcessor::captureParameterSnapshot()
{
    rvqr::ParameterSnapshot snapshot;
    snapshot.initialised = true;
    for (auto* id : snapshotParameterIDs)
        if (auto* raw = apvts.getRawParameterValue (id))
            snapshot.values[id] = raw->load();
    return snapshot;
}

void RetroVerbQrAudioProcessor::applyParameterSnapshot (const rvqr::ParameterSnapshot& snapshot)
{
    if (! snapshot.initialised)
        return;
    for (auto* id : snapshotParameterIDs)
    {
        const auto it = snapshot.values.find (id);
        if (it != snapshot.values.end())
            setParameterValue (id, it->second);
    }
}

//==============================================================================
// A/B comparison

void RetroVerbQrAudioProcessor::setActiveABSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == activeABSlot)
        return;

    // Auto-keep: the edits made while this slot was active are
    // captured into the outgoing slot before switching.
    auto current = captureParameterSnapshot();
    (activeABSlot == 0 ? abSlotA : abSlotB) = current;
    activeABSlot = slot;

    auto& incoming = (slot == 0 ? abSlotA : abSlotB);
    if (! incoming.initialised)
        incoming = current; // first visit: B starts as a copy of A
    else
        applyParameterSnapshot (incoming);
}

void RetroVerbQrAudioProcessor::copyABSlotAToB()
{
    // Copying is a slot-only operation: it never applies a snapshot,
    // switches the active slot, or changes the live parameters. If A
    // is active, its stored snapshot is first refreshed from the live
    // settings (the same capture used when switching away from A).
    // The same refresh also seeds A when neither slot has been used
    // yet, so B always ends up holding what A currently shows.
    if (activeABSlot == 0 || ! abSlotA.initialised)
        abSlotA = captureParameterSnapshot();

    abSlotB = abSlotA;
}

//==============================================================================
// User presets (file IO on the message thread; see ParameterSnapshot.h)

bool RetroVerbQrAudioProcessor::saveUserPreset (const juce::String& name)
{
    return rvqr::saveUserPreset (name, captureParameterSnapshot());
}

bool RetroVerbQrAudioProcessor::loadUserPreset (const juce::String& name)
{
    rvqr::ParameterSnapshot snapshot;
    if (! rvqr::loadUserPreset (name, snapshot))
        return false;
    applyParameterSnapshot (snapshot);
    return true;
}

void RetroVerbQrAudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0)
    {
        lastPreset = preset;
        pendingPresetReapply.exchange (-1);
        return;
    }
    // An explicit re-apply request for the current preset (the
    // editor's menu re-selection) applies it even though the
    // preset parameter value itself did not change. A request
    // for any other index is stale (the parameter moved on) and
    // is dropped; the normal change path below handles that
    // case, so a preset is still applied exactly once per change.
    const bool reapply = pendingPresetReapply.exchange (-1) == preset;
    if (preset == lastPreset && ! reapply) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults (Freeze OFF included)
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 1000.0f);
            setParameterValue (decayParameterID, 2.0f);
            setParameterValue (preDelayParameterID, 10.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 9000.0f);
            setParameterValue (densityParameterID, 85.0f);
            setParameterValue (lowCutParameterID, 60.0f);
            setParameterValue (highCutParameterID, 15000.0f);
            setParameterValue (widthParameterID, 100.0f);
            setParameterValue (mixParameterID, 100.0f);
            setParameterValue (outputParameterID, 0.0f);
            setParameterValue (freezeParameterID, 0.0f);
            break;
        case 1: // Natural Vocal
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 500.0f);
            setParameterValue (decayParameterID, 1.4f);
            break;
        case 2: // Piano Room
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 2000.0f);
            setParameterValue (decayParameterID, 2.8f);
            setParameterValue (densityParameterID, 90.0f);
            break;
        case 3: // Large Hall
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (decayParameterID, 6.0f);
            setParameterValue (bassDecayParameterID, 1.3f);
            break;
        case 4: // Frozen Space: does NOT latch Freeze (SPEC section 6);
                // the user switches Freeze ON manually.
            setParameterValue (programParameterID, (float) QrReverb::Space);
            setParameterValue (decayParameterID, 12.0f);
            break;
        case 5: // Small Vocal Booth (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::SmallRoom);
            setParameterValue (roomSizeParameterID, 80.0f);
            setParameterValue (decayParameterID, 0.8f);
            setParameterValue (preDelayParameterID, 0.0f);
            setParameterValue (densityParameterID, 90.0f);
            break;
        case 6: // Drum Room (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 300.0f);
            setParameterValue (decayParameterID, 1.1f);
            setParameterValue (bassDecayParameterID, 0.8f);
            setParameterValue (dampingParameterID, 7000.0f);
            break;
        case 7: // Acoustic Guitar (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 800.0f);
            setParameterValue (decayParameterID, 1.8f);
            setParameterValue (preDelayParameterID, 20.0f);
            break;
        case 8: // Strings Hall (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (roomSizeParameterID, 8000.0f);
            setParameterValue (decayParameterID, 4.5f);
            setParameterValue (bassDecayParameterID, 1.2f);
            setParameterValue (densityParameterID, 95.0f);
            break;
        case 9: // Cathedral (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (roomSizeParameterID, 20000.0f);
            setParameterValue (decayParameterID, 9.0f);
            setParameterValue (preDelayParameterID, 40.0f);
            setParameterValue (bassDecayParameterID, 1.5f);
            break;
        case 10: // Dark Ambient (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::Space);
            setParameterValue (roomSizeParameterID, 15000.0f);
            setParameterValue (decayParameterID, 15.0f);
            setParameterValue (dampingParameterID, 4000.0f);
            setParameterValue (highCutParameterID, 8000.0f);
            break;
        case 11: // Bright Air (added v1.1, pending build)
            setParameterValue (programParameterID, (float) QrReverb::SmallRoom);
            setParameterValue (roomSizeParameterID, 150.0f);
            setParameterValue (decayParameterID, 1.2f);
            setParameterValue (dampingParameterID, 14000.0f);
            setParameterValue (highCutParameterID, 18000.0f);
            setParameterValue (densityParameterID, 70.0f);
            break;
        // Space-type presets inspired by the real-space factory
        // concept of the modelled family (real and playful spaces).
        // Names are generic space words and all values are original
        // to this project (added v1.1).
        case 12: // Living Room
            setParameterValue (programParameterID, (float) QrReverb::SmallRoom);
            setParameterValue (roomSizeParameterID, 50.0f);
            setParameterValue (decayParameterID, 0.6f);
            setParameterValue (dampingParameterID, 6000.0f);
            break;
        case 13: // Wardrobe: tiny and soft (clothes absorb the highs)
            setParameterValue (programParameterID, (float) QrReverb::SmallRoom);
            setParameterValue (roomSizeParameterID, 30.0f);
            setParameterValue (decayParameterID, 0.4f);
            setParameterValue (dampingParameterID, 3000.0f);
            setParameterValue (densityParameterID, 90.0f);
            break;
        case 14: // Oil Tank: tiny but hard and bright, so the tail rings long
            setParameterValue (programParameterID, (float) QrReverb::SmallRoom);
            setParameterValue (roomSizeParameterID, 35.0f);
            setParameterValue (decayParameterID, 2.2f);
            setParameterValue (dampingParameterID, 15000.0f);
            setParameterValue (highCutParameterID, 18000.0f);
            setParameterValue (densityParameterID, 100.0f);
            break;
        case 15: // Cave: dark, heavy low end, dense
            setParameterValue (programParameterID, (float) QrReverb::Space);
            setParameterValue (roomSizeParameterID, 5000.0f);
            setParameterValue (decayParameterID, 7.0f);
            setParameterValue (bassDecayParameterID, 1.6f);
            setParameterValue (dampingParameterID, 5000.0f);
            setParameterValue (densityParameterID, 95.0f);
            break;
        case 16: // Railway Station: large hard hall, sparse early spacing
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (roomSizeParameterID, 12000.0f);
            setParameterValue (decayParameterID, 5.5f);
            setParameterValue (preDelayParameterID, 30.0f);
            setParameterValue (densityParameterID, 80.0f);
            break;
        case 17: // Swimming Pool: bright tiled hall
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (roomSizeParameterID, 6000.0f);
            setParameterValue (decayParameterID, 3.5f);
            setParameterValue (dampingParameterID, 12000.0f);
            setParameterValue (highCutParameterID, 17000.0f);
            setParameterValue (densityParameterID, 90.0f);
            break;
        case 18: // Backyard: open air - short, sparse, duller
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 200.0f);
            setParameterValue (decayParameterID, 0.9f);
            setParameterValue (densityParameterID, 50.0f);
            setParameterValue (highCutParameterID, 10000.0f);
            break;
        case 19: // Basilica: the largest space, longest tail
            setParameterValue (programParameterID, (float) QrReverb::Space);
            setParameterValue (roomSizeParameterID, 30000.0f);
            setParameterValue (decayParameterID, 14.0f);
            setParameterValue (preDelayParameterID, 60.0f);
            setParameterValue (bassDecayParameterID, 1.4f);
            break;
        default:
            break;
    }
}

void RetroVerbQrAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate);
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    for (auto* f : { &lowCutFilterL, &lowCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::highpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (lowCutParameter->load());
        f->reset();
    }
    for (auto* f : { &highCutFilterL, &highCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (highCutParameter->load());
        f->reset();
    }

    // v1.1 fix: DSP parameter smoothing lengthened (50 ms, 30 ms for
    // the cuts) -> 120 ms, so fast knob moves no longer step the
    // feedback coefficients and smear the tail. Mix / Output / Bypass
    // keep their short gain smoothing (20 / 20 / 40 ms).
    smoothedRoomSize.reset (sampleRate, 0.12);
    smoothedDecay.reset (sampleRate, 0.12);
    smoothedBassDecay.reset (sampleRate, 0.12);
    smoothedDamping.reset (sampleRate, 0.12);
    smoothedDensity.reset (sampleRate, 0.12);
    smoothedLowCut.reset (sampleRate, 0.12);
    smoothedHighCut.reset (sampleRate, 0.12);
    smoothedWidth.reset (sampleRate, 0.12);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    // Pre-Delay: no time smoothing any more; the dual-tap crossfade
    // state starts parked on the current value.
    preDelayActiveMs = preDelayFadeFromMs = preDelayFadeToMs = preDelayParameter->load();
    preDelayFading = false;
    preDelayFadePos = 0;
    preDelayLine.setDelay ((float) (preDelayActiveMs / 1000.0 * sampleRate));
    // Program wet fade starts idle on the current program.
    dspProgram = pendingProgram = (int) programParameter->load();
    wetFadePhase = 0;
    wetFadeGain = 1.0f;
    smoothedRoomSize.setCurrentAndTargetValue (roomSizeParameter->load());
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedDensity.setCurrentAndTargetValue (densityParameter->load());
    smoothedLowCut.setCurrentAndTargetValue (lowCutParameter->load());
    smoothedHighCut.setCurrentAndTargetValue (highCutParameter->load());
    smoothedWidth.setCurrentAndTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters (dspProgram, roomSizeParameter->load(),
                             decayParameter->load(), dampingParameter->load(),
                             bassDecayParameter->load(), densityParameter->load());
    reverb.setFreeze (freezeParameter->load() > 0.5f);
    lastPreset = -1;
    setLatencySamples (0);
}

void RetroVerbQrAudioProcessor::releaseResources() {}

bool RetroVerbQrAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double RetroVerbQrAudioProcessor::getTailLengthSeconds() const
{
    if (freezeParameter->load() > 0.5f)
        return 100.0; // Freeze holds the tail indefinitely (SPEC section 3)
    const float roomScale = 0.6f + 0.4f * std::pow (juce::jlimit (30.0f, 30000.0f, roomSizeParameter->load()) / 1000.0f, 1.0f / 3.0f);
    return (double) (decayParameter->load() * roomScale) + (double) preDelayParameter->load() / 1000.0 + 0.05;
}

void RetroVerbQrAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    smoothedRoomSize.setTargetValue (roomSizeParameter->load());
    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedDamping.setTargetValue (dampingParameter->load());
    smoothedBassDecay.setTargetValue (bassDecayParameter->load());
    smoothedDensity.setTargetValue (densityParameter->load());
    smoothedLowCut.setTargetValue (lowCutParameter->load());
    smoothedHighCut.setTargetValue (highCutParameter->load());
    smoothedRoomSize.skip (numSamples);
    smoothedDecay.skip (numSamples);
    smoothedDamping.skip (numSamples);
    smoothedBassDecay.skip (numSamples);
    smoothedDensity.skip (numSamples);
    smoothedLowCut.skip (numSamples);
    smoothedHighCut.skip (numSamples);
    reverb.updateParameters (dspProgram,
                             smoothedRoomSize.getCurrentValue(),
                             smoothedDecay.getCurrentValue(),
                             smoothedDamping.getCurrentValue(),
                             smoothedBassDecay.getCurrentValue(),
                             smoothedDensity.getCurrentValue());
    reverb.setFreeze (freezeParameter->load() > 0.5f);

    // Program change -> wet fade (v1.1 fix): dip the wet signal,
    // switch the tank tuning at the bottom, fade back in. If the
    // user flips back to the loaded program mid-fade-out, just fade
    // back in without switching.
    {
        const int targetProgram = (int) programParameter->load();
        if (wetFadePhase == 0 && targetProgram != dspProgram)
        {
            pendingProgram = targetProgram;
            wetFadePhase = 1;
            wetFadePos = 0;
            wetFadeLength = juce::jmax (1, (int) (0.05 * currentSampleRate));
        }
        else if (wetFadePhase == 1 && targetProgram == dspProgram)
        {
            wetFadePhase = 2;
            wetFadePos = wetFadeLength - wetFadePos; // symmetric return
        }
        else if (wetFadePhase != 0)
        {
            pendingProgram = targetProgram;
        }
    }

    // Pre-Delay target (v1.1 fix): start / retarget the dual-tap
    // crossfade when the target moves by more than ~1.5 ms. The tap
    // positions themselves never glide.
    {
        const float targetMs = preDelayParameter->load();
        if (! preDelayFading && std::abs (targetMs - preDelayActiveMs) > 1.5f)
        {
            preDelayFadeFromMs = preDelayActiveMs;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
            preDelayFadeLength = juce::jmax (1, (int) (0.09 * currentSampleRate));
            preDelayFading = true;
        }
        else if (preDelayFading && std::abs (targetMs - preDelayFadeToMs) > 0.01f)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            preDelayFadeFromMs = preDelayFadeFromMs + (preDelayFadeToMs - preDelayFadeFromMs) * alpha;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
        }
    }
    const float lowCutHz  = smoothedLowCut.getCurrentValue();
    const float highCutHz = smoothedHighCut.getCurrentValue();
    lowCutFilterL.setCutoffFrequency (lowCutHz);
    lowCutFilterR.setCutoffFrequency (lowCutHz);
    highCutFilterL.setCutoffFrequency (highCutHz);
    highCutFilterR.setCutoffFrequency (highCutHz);

    smoothedWidth.setTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    const float preDelayFromSamples = (float) (preDelayFadeFromMs / 1000.0 * currentSampleRate);
    const float preDelayToSamples = (float) (preDelayFadeToMs / 1000.0 * currentSampleRate);
    const float preDelayActiveSamples = (float) (preDelayActiveMs / 1000.0 * currentSampleRate);

    for (int n = 0; n < numSamples; ++n)
    {
        const float width = smoothedWidth.getNextValue();
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state stays
        // live and un-bypassing never produces a click or a cold start.
        const float filteredL = lowCutFilterL.processSample (0, dryL);
        const float filteredR = lowCutFilterR.processSample (0, dryR);
        const float tankIn = (filteredL + filteredR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        float delayed = 0.0f;
        if (preDelayFading)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            const float oldTap = preDelayLine.popSample (0, preDelayFromSamples, false);
            const float newTap = preDelayLine.popSample (0, preDelayToSamples, true);
            delayed = oldTap * (1.0f - alpha) + newTap * alpha;
            if (++preDelayFadePos >= preDelayFadeLength)
            {
                preDelayFading = false;
                preDelayActiveMs = preDelayFadeToMs;
            }
        }
        else
        {
            delayed = preDelayLine.popSample (0, preDelayActiveSamples, true);
        }

        // Wet fade for program changes: advance the dip / return and
        // switch the tank tuning at the bottom of the dip.
        if (wetFadePhase == 1)
        {
            wetFadeGain = 1.0f - (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 0.0f;
                dspProgram = pendingProgram;
                reverb.updateParameters (dspProgram,
                                         smoothedRoomSize.getCurrentValue(),
                                         smoothedDecay.getCurrentValue(),
                                         smoothedDamping.getCurrentValue(),
                                         smoothedBassDecay.getCurrentValue(),
                                         smoothedDensity.getCurrentValue());
                wetFadePhase = 2;
                wetFadePos = 0;
            }
        }
        else if (wetFadePhase == 2)
        {
            wetFadeGain = (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 1.0f;
                wetFadePhase = 0;
            }
        }

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);
        wetL *= wetFadeGain;
        wetR *= wetFadeGain;
        wetL = highCutFilterL.processSample (0, wetL);
        wetR = highCutFilterR.processSample (0, wetR);

        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * width;
        wetL = mid + side;
        wetR = mid - side;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* RetroVerbQrAudioProcessor::createEditor()
{ return new RetroVerbQrAudioProcessorEditor (*this); }

void RetroVerbQrAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        // A/B slots ride along as a child tree of the APVTS state so
        // they survive DAW save / reopen. v1.0.0 states simply never
        // wrote this child (see setStateInformation).
        juce::ValueTree abState ("ABState");
        abState.setProperty ("activeSlot", activeABSlot, nullptr);
        abState.setProperty ("slotA", rvqr::snapshotToJSONString (abSlotA), nullptr);
        abState.setProperty ("slotB", rvqr::snapshotToJSONString (abSlotB), nullptr);
        state.addChild (abState, -1, nullptr);

        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerbQrAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        // Read the A/B child (if any) before handing the tree to the
        // APVTS. Missing child = v1.0.0 state: slots stay empty.
        auto abChild = tree.getChildWithName ("ABState");
        abSlotA = {};
        abSlotB = {};
        activeABSlot = 0;
        if (abChild.isValid())
        {
            abSlotA = rvqr::snapshotFromJSONString (abChild.getProperty ("slotA", "").toString());
            abSlotB = rvqr::snapshotFromJSONString (abChild.getProperty ("slotB", "").toString());
            activeABSlot = juce::jlimit (0, 1, (int) abChild.getProperty ("activeSlot", 0));
        }
        apvts.replaceState (tree);
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerbQrAudioProcessor(); }
