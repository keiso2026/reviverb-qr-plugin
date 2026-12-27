#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// GUI (v1.2.0): dark charcoal panel with amber LCD-style displays,
// uppercase letter-spaced labels and red LED indicators - the same
// design language as ReviVerb 480 / 224 (classic hardware reverb
// remote atmosphere, rotary knobs instead of sliders, original
// layout), with an amber accent instead of 480's green / 224's blue
// (approved mockup A2, 2026-12-27: amber, signal-flow knob order).
// No maker / product names of the original hardware appear anywhere
// in the GUI.

// Program / Preset trigger: a plain juce::Button painted as an LCD
// field, NOT a ComboBox. Re-selecting the currently shown preset
// must re-apply it, but a stock ComboBox never fires onChange for
// an unchanged id; and overriding ComboBox::showPopup() latches its
// private menuActive flag so the menu opens exactly once (found in
// a sibling plugin, 2026-12-10). A button carries no popup state:
// every click fires onClick, the editor shows its own PopupMenu
// (which reports every chosen id, including the current preset, and
// 0 on dismiss), and the processor half (requestPresetReapply())
// makes the re-apply land. Keep the two halves together.
class LcdMenuButton final : public juce::Button
{
public:
    explicit LcdMenuButton (const juce::String& captionText)
        : juce::Button ({}), caption (captionText) {}
    void setDisplayedText (const juce::String& text);
    juce::String getDisplayedText() const { return displayedText; }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override;
private:
    juce::String caption;
    juce::String displayedText;
};

// A / B / copy buttons: dark panel buttons; the active A/B slot
// carries a red LED dot (the copy button never does).
class PanelButton final : public juce::Button
{
public:
    explicit PanelButton (const juce::String& buttonText, bool withLed = false)
        : juce::Button (buttonText), led (withLed) { setButtonText (buttonText); }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override;
private:
    bool led;
};

// ON/OFF: red LED with an "ON" caption under it. Toggle state =
// effect on. Clicking drives the bypass parameter (the ~40 ms
// crossfade itself is processor-side and unchanged).
class PowerButton final : public juce::Button
{
public:
    PowerButton() : juce::Button ("ON") { setButtonText ("ON"); }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override;
};

// FREEZE: panel button with an amber lamp (lit amber when Freeze
// is on, dim when off) and a "FREEZE" caption. Toggle state =
// Freeze on; clicking drives the freeze parameter.
class FreezeButton final : public juce::Button
{
public:
    FreezeButton() : juce::Button ("FREEZE") { setButtonText ("FREEZE"); }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override;
};

class RetroVerbQrAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerbQrAudioProcessorEditor (RetroVerbQrAudioProcessor& processor);
    ~RetroVerbQrAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

    // Preset menu path (template pattern): the trigger button's
    // onClick calls openPresetMenu() and nothing else; the async
    // result lands in handlePresetMenuResult() (0 = dismissed,
    // change nothing). Public, with a presenter test hook, so the
    // headless tests can drive the exact menu path and verify the
    // menu opens repeatedly.
    void openPresetMenu();
    void handlePresetMenuResult (int result);
    void applyPresetMenuChoice (int itemId);
    int getPresetMenuOpenCount() const noexcept { return presetMenuOpenCount; }
    using MenuPresenter = std::function<void (juce::PopupMenu, std::function<void (int)>)>;
    void setPresetMenuPresenter (MenuPresenter presenter) { presetMenuPresenter = std::move (presenter); }

    // Program menu: same button + own PopupMenu pattern.
    void openProgramMenu();
    void handleProgramMenuResult (int result);
    int getProgramMenuOpenCount() const noexcept { return programMenuOpenCount; }
    void setProgramMenuPresenter (MenuPresenter presenter) { programMenuPresenter = std::move (presenter); }
private:
    void timerCallback() override;
    int currentPresetMenuId();
    void rebuildPresetMenu();
    void refreshPresetSelectionDisplay();
    void refreshProgramDisplay();
    void refreshValueLabels();
    void saveUserPresetFlow();
    void updateABButtons();

    struct KnobLookAndFeel;
    std::unique_ptr<KnobLookAndFeel> knobLookAndFeel;

    RetroVerbQrAudioProcessor& audioProcessor;
    juce::Label titleLabel, versionLabel;
    LcdMenuButton programBox { "PROGRAM" }, presetBox { "PRESET" };
    FreezeButton freezeButton;
    PanelButton abButtonA { "A", true }, abCopyButton { ">" }, abButtonB { "B", true };
    PowerButton powerButton;
    juce::StringArray userPresetNames;
    juce::StringArray factoryPresetNames; // read from the preset parameter
    juce::StringArray programNames;       // read from the program parameter
    juce::String currentUserPresetName;   // empty = factory selection shown
    int displayedPresetId = 0;
    int presetMenuOpenCount = 0;
    int programMenuOpenCount = 0;
    MenuPresenter presetMenuPresenter, programMenuPresenter;

    struct Knob
    {
        juce::Slider slider;
        juce::Label nameLabel, valueLabel;
        const char* parameterID = nullptr;
    };
    // Signal-flow order (approved mockup A2): Pre-Delay, Decay,
    // Room Size, Density, Width (top row), then Bass Decay,
    // Damping, Low Cut, High Cut, Mix, Output (bottom row).
    Knob knobs[11];
    juce::Rectangle<int> valueBoxBounds[5]; // LCD frames, top row
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> knobAttachments[11];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbQrAudioProcessorEditor)
};
