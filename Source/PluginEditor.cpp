#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 680x380, padding 16 -> inner 648x348, y 16..364):
//   title            y 16..46   (30): title label centred in the
//                        remaining width; from the right: A/B label
//                        28 + gap 4 + A button 26 + gap 4 + copy
//                        button 28 + gap 4 + B button 26 (= 120), so
//                        the title label gets 648 - 120 = 528
//   gap 6
//   selector row     y 52..80   (28): Program label 56 + gap 4 +
//                        combo 128, gap 8, Preset label 42 + gap 4 +
//                        preset menu button 148, slack 90,
//                        FREEZE toggle 96, ON toggle 72
//                        (56+4+128 + 8 + 42+4+148 + 90 + 96 + 72
//                         = 648; the slack is where the separate
//                         User button sat before user presets moved
//                         into the preset menu itself)
//   gap 10
//   row A            y 90..240  (150): Decay 156 + gap 12 + Room Size 156
//                        + gap 12 + Mix / Output / Width 3 x 104
//                        (156+12+156+12+312 = 648 exactly; each column:
//                        label 20 + slider 130, text boxes 90 or 84 wide
//                        fit the 156 / 104 wide columns)
//   gap 6
//   row B            y 246..344 (98): Pre-Delay / Bass Decay / Damping /
//                        Density / Low Cut / High Cut, 6 x 108 wide
//                        (6*108 = 648 exactly; each: label 18 + slider 80,
//                        text boxes 78 wide fit the 108 wide columns)
//   version label    y 364..378, right-aligned, in the bottom strip below
//                        the content area (ends 344), so it can never
//                        overlap a knob.
// Preset menu item IDs: factory presets 1..20 (matching the Preset
// parameter choices in order), user presets 100 + index into
// userPresetNames, delete-submenu entries 200 + index, and:
namespace
{
constexpr int userPresetIdBase = 100;
constexpr int deleteUserPresetIdBase = 200;
constexpr int saveUserPresetId = 1000;
const juce::StringArray factoryPresetNames {
    "Init", "Natural Vocal", "Piano Room", "Large Hall", "Frozen Space",
    "Small Vocal Booth", "Drum Room", "Acoustic Guitar", "Strings Hall",
    "Cathedral", "Dark Ambient", "Bright Air",
    "Living Room", "Wardrobe", "Oil Tank", "Cave", "Railway Station",
    "Swimming Pool", "Backyard", "Basilica"
};
} // namespace

RetroVerbQrAudioProcessorEditor::RetroVerbQrAudioProcessorEditor (RetroVerbQrAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("ReviVerb QR", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    programLabel.setText ("Program", juce::dontSendNotification);
    programLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    programLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (programLabel);
    for (const auto& name : { "Room", "Small Room", "Hall", "Space" })
        programBox.addItem (name, programBox.getNumItems() + 1);
    addAndMakeVisible (programBox);
    programAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerbQrAudioProcessor::programParameterID, programBox);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    // Plain button trigger (see PresetMenuButton in the header):
    // onClick -> openPresetMenu(), no latched popup state anywhere,
    // so the menu opens on every click and re-selecting the shown
    // preset re-applies it. Factory presets, "User: <name>" user
    // presets and the Save/Delete actions all live in that one
    // menu (shared-template form).
    presetBox.onClick = [this] { openPresetMenu(); };

    // A/B comparison: separate A and B buttons with a copy arrow
    // between them (the ReviVerb 480 arrangement). The active slot's
    // button is lit; switching auto-keeps the outgoing slot's edits
    // (see processor). Colours stay at the QR TextButton defaults.
    abLabel.setText ("A/B", juce::dontSendNotification);
    abLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    abLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (abLabel);
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    addAndMakeVisible (abButtonA);
    addAndMakeVisible (abButtonB);

    // Copy A -> B sits between the slot buttons. It only copies the
    // stored snapshot; it does not switch slots or change the sound.
    abCopyButton.setButtonText (">");
    abCopyButton.setTitle ("Copy A to B");
    abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();

    // Freeze: the signature control of this style. Amber lamp-style toggle.
    freezeToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    freezeToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffffb84d));
    freezeToggle.setToggleState (apvts.getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f,
                                 juce::dontSendNotification);
    freezeToggle.onClick = [this]
    {
        const bool on = freezeToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbQrAudioProcessor::freezeParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 1.0f : 0.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (freezeToggle);

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbQrAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    setupRotarySlider (roomSizeSlider.slider, roomSizeSlider.label, "Room Size", 90, 20);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 20);
    setupRotarySlider (widthSlider.slider, widthSlider.label, "Width", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 78, 16);
    setupRotarySlider (bassDecaySlider.slider, bassDecaySlider.label, "Bass Decay", 78, 16);
    setupRotarySlider (dampingSlider.slider, dampingSlider.label, "Damping", 78, 16);
    setupRotarySlider (densitySlider.slider, densitySlider.label, "Density", 78, 16);
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "Low Cut", 78, 16);
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "High Cut", 78, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::decayParameterID, decaySlider.slider);
    roomSizeAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::roomSizeParameterID, roomSizeSlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::outputParameterID, outputSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::widthParameterID, widthSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    bassDecayAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::bassDecayParameterID, bassDecaySlider.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::dampingParameterID, dampingSlider.slider);
    densityAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::densityParameterID, densitySlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::highCutParameterID, highCutSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (680, 380);
    startTimerHz (10);
}
RetroVerbQrAudioProcessorEditor::~RetroVerbQrAudioProcessorEditor() { stopTimer(); }

void RetroVerbQrAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void RetroVerbQrAudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive)
        abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive)
        abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}

//==============================================================================
// Preset menu: the 20 factory presets, then "User: <name>" items
// below a separator, then Save / Delete actions - all in the one
// menu, exactly like the shared template.

void RetroVerbQrAudioProcessorEditor::openPresetMenu()
{
    // The editor's own preset menu, with the currently shown item
    // ticked. A PopupMenu reports every chosen id - including the
    // currently shown preset - and reports 0 when dismissed, so
    // re-selecting applies and cancelling changes nothing. Reached
    // from a plain button click with no ComboBox menuActive latch
    // in between (see the header), so it runs on every click.
    userPresetNames = audioProcessor.getUserPresetNames();
    juce::PopupMenu menu;
    const int currentId = currentPresetMenuId();
    for (int i = 0; i < factoryPresetNames.size(); ++i)
        menu.addItem (i + 1, factoryPresetNames[i], true, currentId == i + 1);

    if (! userPresetNames.isEmpty())
    {
        menu.addSeparator();
        for (int i = 0; i < userPresetNames.size(); ++i)
            menu.addItem (userPresetIdBase + i, "User: " + userPresetNames[i], true,
                          currentId == userPresetIdBase + i);
    }

    menu.addSeparator();
    menu.addItem (saveUserPresetId, "Save Current as User Preset...");
    if (! userPresetNames.isEmpty())
    {
        juce::PopupMenu deleteMenu;
        for (int i = 0; i < userPresetNames.size(); ++i)
            deleteMenu.addItem (deleteUserPresetIdBase + i, userPresetNames[i]);
        menu.addSubMenu ("Delete User Preset", deleteMenu);
    }

    ++presetMenuOpenCount;
    juce::Component::SafePointer<RetroVerbQrAudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handlePresetMenuResult (result);
    };
    if (presetMenuPresenter != nullptr)
        presetMenuPresenter (menu, callback);   // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox), callback);
}

void RetroVerbQrAudioProcessorEditor::handlePresetMenuResult (int result)
{
    if (result == 0)
        return;   // dismissed: change nothing
    displayedPresetId = result;
    applyPresetMenuChoice (result);
    refreshPresetSelectionDisplay();
}

int RetroVerbQrAudioProcessorEditor::currentPresetMenuId()
{
    if (currentUserPresetName.isNotEmpty())
    {
        const int idx = userPresetNames.indexOf (currentUserPresetName);
        if (idx >= 0)
            return userPresetIdBase + idx;
        currentUserPresetName.clear(); // the file vanished; fall back
    }
    const int preset = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::presetParameterID)->load();
    return juce::jlimit (0, factoryPresetNames.size() - 1, preset) + 1;
}

void RetroVerbQrAudioProcessorEditor::rebuildPresetMenu()
{
    // The menu items live only in openPresetMenu()'s PopupMenu (the
    // trigger button holds no item list), so rebuilding just
    // refreshes the user preset names and the display.
    userPresetNames = audioProcessor.getUserPresetNames();
    refreshPresetSelectionDisplay();
}

void RetroVerbQrAudioProcessorEditor::refreshPresetSelectionDisplay()
{
    displayedPresetId = currentPresetMenuId();
    juce::String text;
    if (displayedPresetId >= userPresetIdBase
        && displayedPresetId < userPresetIdBase + userPresetNames.size())
        text = "User: " + userPresetNames[displayedPresetId - userPresetIdBase];
    else if (displayedPresetId >= 1 && displayedPresetId <= factoryPresetNames.size())
        text = factoryPresetNames[displayedPresetId - 1];
    presetBox.setDisplayedText (text);
}

void RetroVerbQrAudioProcessorEditor::applyPresetMenuChoice (int id)
{
    if (id >= 1 && id <= factoryPresetNames.size())
    {
        currentUserPresetName.clear();
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerbQrAudioProcessor::presetParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1)));
            param->endChangeGesture();
            // If this preset was already current, setting the
            // parameter changed nothing, so the processor's change
            // poll would never re-apply it; the explicit request
            // makes the re-selection land. When the value DID
            // change, the request is consumed harmlessly and the
            // preset is still applied exactly once.
            audioProcessor.requestPresetReapply (id - 1);
        }
        return;
    }

    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size())
    {
        const auto name = userPresetNames[id - userPresetIdBase];
        if (audioProcessor.loadUserPreset (name))
            currentUserPresetName = name;
        else
            juce::AlertWindow::showMessageBoxAsync (
                juce::AlertWindow::WarningIcon, "User Preset",
                "Could not load the user preset \"" + name + "\".");
        refreshPresetSelectionDisplay();
        return;
    }

    if (id >= deleteUserPresetIdBase
        && id < deleteUserPresetIdBase + userPresetNames.size())
    {
        const auto name = userPresetNames[id - deleteUserPresetIdBase];
        if (audioProcessor.deleteUserPreset (name))
        {
            if (currentUserPresetName == name)
                currentUserPresetName.clear();
            rebuildPresetMenu();
        }
        else
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::AlertWindow::WarningIcon, "User Preset",
                "Could not delete the user preset \"" + name + "\".");
            refreshPresetSelectionDisplay();
        }
        return;
    }

    if (id == saveUserPresetId)
    {
        saveUserPresetFlow();
        return;
    }

    refreshPresetSelectionDisplay();
}

void RetroVerbQrAudioProcessorEditor::saveUserPresetFlow()
{
    juce::Component::SafePointer<RetroVerbQrAudioProcessorEditor> safeThis (this);
    auto* window = new juce::AlertWindow ("Save User Preset",
                                          "Enter a name for the current settings:",
                                          juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", "");
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [safeThis, window] (int buttonResult)
        {
            if (safeThis == nullptr || buttonResult != 1)
                return;
            const auto name = rvqr::sanitiseUserPresetName (
                window->getTextEditorContents ("name"));
            if (name.isEmpty())
                return;
            if (safeThis->audioProcessor.userPresetExists (name))
            {
                auto* confirm = new juce::AlertWindow (
                    "User Preset",
                    "A user preset named \"" + name + "\" already exists. Overwrite it?",
                    juce::AlertWindow::QuestionIcon);
                confirm->addButton ("Overwrite", 1, juce::KeyPress (juce::KeyPress::returnKey));
                confirm->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
                confirm->enterModalState (true, juce::ModalCallbackFunction::create (
                    [safeThis, name] (int confirmResult)
                    {
                        if (safeThis != nullptr && confirmResult == 1
                            && safeThis->audioProcessor.saveUserPreset (name))
                        {
                            safeThis->currentUserPresetName = name;
                            safeThis->rebuildPresetMenu();
                        }
                    }), true);
                return;
            }
            if (safeThis->audioProcessor.saveUserPreset (name))
            {
                safeThis->currentUserPresetName = name;
                safeThis->rebuildPresetMenu();
            }
        }), true);
}

void RetroVerbQrAudioProcessorEditor::timerCallback()
{
    updateABButtons();
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    const bool frozen = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f;
    if (freezeToggle.getToggleState() != frozen)
        freezeToggle.setToggleState (frozen, juce::dontSendNotification);
    if (currentUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
}

void RetroVerbQrAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void RetroVerbQrAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 x 348, y 16..364

    auto titleRow = area.removeFromTop (30);
    abButtonB.setBounds (titleRow.removeFromRight (26));
    titleRow.removeFromRight (4);
    abCopyButton.setBounds (titleRow.removeFromRight (28));
    titleRow.removeFromRight (4);
    abButtonA.setBounds (titleRow.removeFromRight (26));
    titleRow.removeFromRight (4);
    abLabel.setBounds (titleRow.removeFromRight (28));
    titleLabel.setBounds (titleRow);
    area.removeFromTop (6);

    // Selector row (28 high): Program 56+4+128, gap 8, Preset
    // 42+4+148, slack 90, FREEZE 96, ON 72 (= 648 exactly).
    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (72));
    freezeToggle.setBounds (selectorRow.removeFromRight (96));
    programLabel.setBounds (selectorRow.removeFromLeft (56));
    selectorRow.removeFromLeft (4);
    programBox.setBounds (selectorRow.removeFromLeft (128));
    selectorRow.removeFromLeft (8);
    presetLabel.setBounds (selectorRow.removeFromLeft (42));
    selectorRow.removeFromLeft (4);
    presetBox.setBounds (selectorRow.removeFromLeft (148));
    area.removeFromTop (10);

    // Row A (150 high): Decay 156 + gap 12 + Room Size 156 + gap 12 +
    // Mix / Output / Width 3 x 104 (= 648 exactly).
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (156);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    {
        auto column = rowA.removeFromLeft (156);
        roomSizeSlider.label.setBounds (column.removeFromTop (20));
        roomSizeSlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 312 / 3 = 104
    for (auto* item : { &mixSlider, &outputSlider, &widthSlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 6 knobs across the full width (6 x 108 = 648).
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 6; // 648 / 6 = 108
    for (auto* item : { &preDelaySlider, &bassDecaySlider, &dampingSlider, &densitySlider, &lowCutSlider, &highCutSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
