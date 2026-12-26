#pragma once
#include <JuceHeader.h>
#include "QrReverb.h"
#include "ParameterSnapshot.h"

// ReviVerb QR - digital room-simulator reverb in the style of the
// classic early room-simulation systems (sonic model only; original
// implementation, no affiliation with any hardware maker).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs.
//  program   choice Room/Small Room/Hall/Space, default Room. Program
//            sets the tank tuning multipliers in QrReverb.
//  roomSize  30..30000 m3 (log), default 1000. Scales the early
//            reflection spacing and the effective tank decay.
//  decay     0.3..20.0 s (log), default 2.0.
//  preDelay  0..250 ms, default 10.
//  bassDecay 0.5..2.0 x, default 1.0. Low-band decay-time multiplier.
//  damping   2000..16000 Hz (log), default 9000. Feedback lowpass.
//  density   0..100 %, default 85. Diffusion allpass gains.
//  lowCut    20..500 Hz (log), default 60. Input highpass.
//  highCut   4000..20000 Hz (log), default 15000. Wet output lowpass.
//  width     0..100 %, default 100.
//  mix       0..100 %, default 100 (send use, user rule 2026-12-02).
//  output    -24..+12 dB, default 0.
//  freeze    bool, default OFF. Holds the tail indefinitely.
//  preset    choice of 20 factory presets (Init .. Basilica).
//            Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
//            Frozen Space does NOT latch Freeze.
// User presets (v1.1): named snapshots saved as JSON files, shown in
//            the editor's preset menu area as "User: <name>" (see
//            ParameterSnapshot.h). A/B comparison (v1.1): two
//            snapshots auto-kept while editing, persisted in the DAW
//            state. Snapshots cover every parameter EXCEPT the preset
//            selector itself; Freeze and Bypass ARE included (Freeze
//            is part of the saved sound - see ParameterSnapshot.h).
class RetroVerbQrAudioProcessor final : public juce::AudioProcessor
{
public:
    RetroVerbQrAudioProcessor();
    ~RetroVerbQrAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }

    // --- Parameter snapshots (user presets + A/B; message thread) ---
    // Captures / applies the plain values of every parameter except
    // the factory preset selector (Freeze and Bypass included).
    rvqr::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const rvqr::ParameterSnapshot& snapshot);

    // --- A/B comparison ---
    // Switching slots auto-keeps the current edits in the outgoing
    // slot; an uninitialised incoming slot starts as a copy of the
    // current settings, an initialised one is applied.
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    void copyABSlotAToB();
    const rvqr::ParameterSnapshot& getABSlot (int slot) const
    { return slot == 1 ? abSlotB : abSlotA; }

    // --- User presets (file IO; message thread only) ---
    juce::StringArray getUserPresetNames() const { return rvqr::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return rvqr::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return rvqr::deleteUserPreset (name); }

    // GUI preset-menu re-selection: choosing the factory preset
    // that is ALREADY current changes no parameter value, so the
    // processBlock change poll (applyPresetIfChanged) would never
    // re-apply it. The editor calls this right after setting the
    // preset parameter from the menu; the next processBlock then
    // applies that preset once more. (Corrected pattern from the
    // shared template, as built in ReviVerb 140; the editor half
    // is PresetMenuButton + the editor's own PopupMenu - keep the
    // two halves together, never a ComboBox showPopup override.)
    void requestPresetReapply (int index) { pendingPresetReapply.store (index); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID   = "bypass";
    static constexpr const char* programParameterID  = "program";
    static constexpr const char* roomSizeParameterID = "roomSize";
    static constexpr const char* decayParameterID    = "decay";
    static constexpr const char* preDelayParameterID = "preDelay";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* dampingParameterID  = "damping";
    static constexpr const char* densityParameterID  = "density";
    static constexpr const char* lowCutParameterID   = "lowCut";
    static constexpr const char* highCutParameterID  = "highCut";
    static constexpr const char* widthParameterID    = "width";
    static constexpr const char* mixParameterID      = "mix";
    static constexpr const char* outputParameterID   = "output";
    static constexpr const char* freezeParameterID   = "freeze";
    static constexpr const char* presetParameterID   = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* programParameter = nullptr;
    std::atomic<float>* roomSizeParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* densityParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* freezeParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;
    // Editor-requested re-application of the current factory
    // preset; consumed by applyPresetIfChanged(). -1 = none.
    std::atomic<int> pendingPresetReapply { -1 };

    // A/B slots (message-thread owned; the audio thread never reads
    // them - switching applies values through the parameters).
    rvqr::ParameterSnapshot abSlotA, abSlotB;
    int activeABSlot = 0;

    QrReverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    // Pre-Delay dual-tap crossfade (v1.1 fix): the delay time itself
    // is never smoothed (that pitch-bends the signal). When the target
    // changes by more than ~1.5 ms, the old tap and the new tap are
    // crossfaded over 90 ms with both taps held static.
    float preDelayActiveMs = 10.0f;   // current static tap (not fading)
    float preDelayFadeFromMs = 10.0f, preDelayFadeToMs = 10.0f;
    bool preDelayFading = false;
    int preDelayFadePos = 0, preDelayFadeLength = 1;

    // Program-change wet fade (v1.1 fix): when the Program parameter
    // changes, the wet signal dips to zero over 50 ms, the tank
    // tuning is switched at the bottom, then it fades back in over
    // 50 ms. dspProgram is the tuning actually loaded in the reverb.
    int dspProgram = 0, pendingProgram = 0;
    int wetFadePhase = 0; // 0 = idle, 1 = fading out, 2 = fading in
    int wetFadePos = 0, wetFadeLength = 1;
    float wetFadeGain = 1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedRoomSize, smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDensity, smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbQrAudioProcessor)
};
