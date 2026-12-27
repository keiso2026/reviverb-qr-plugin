#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 720x420, approved mockup A2 2026-12-27: amber
// accent, signal-flow knob order; same geometry language as
// ReviVerb 480 / 224; all coordinates absolute):
//   title            y 12..44, centred, letter-spaced uppercase
//   selector row     y 58..92 (34): Program LCD 36..236 (200),
//                    gap 10, Preset LCD 246..426 (180), gap 10,
//                    FREEZE 436..516 (80), gap 8, A 524..562 (38)
//                    + 6 + copy ">" 568..596 (28) + 6 + B 602..640
//                    (38), ON LED centred x 668 (power button
//                    bounds 640..696, y 52..112). The LCD boxes are
//                    narrower than 224's to fit FREEZE in the row;
//                    long preset names shrink to fit (see
//                    LcdMenuButton::paintButton).
//   top row (5)      labels y 114..134, knob centres y 188
//                    (slider bounds 104x104, body r 36 + ticks to
//                    r 48 -> y 140..236, clear of the labels),
//                    value LCD boxes y 248..270 (92 wide);
//                    centres x 84 / 222 / 360 / 498 / 636
//                    (step 138: "PRE-DELAY" / "ROOM SIZE" at 12 px
//                    letter-spaced are ~85 px, value boxes 92)
//   bottom row (6)   labels y 284..302, knob centres y 340
//                    (slider bounds 84x84, ticks to r 41 ->
//                    y 299..381), value text y 382..400;
//                    centres x 70 / 188 / 306 / 424 / 542 / 660
//                    (step 118: "BASS DECAY" at 11 px
//                    letter-spaced is ~95 px, no clipping)
//   version label    bottom-right y 402..416, right edge x 694
//                    (clear of the corner screw at x 706 and of
//                    the Output value text ending y 400)

namespace
{
const juce::Colour panelTop    { 0xff26282c };
const juce::Colour panelBottom { 0xff18191c };
const juce::Colour panelBorder { 0xff464a50 };
const juce::Colour labelColour { 0xffc4c8ce };
const juce::Colour lcdBg       { 0xff1c160a };
const juce::Colour lcdAmber    { 0xffffb84d };
const juce::Colour lcdAmberDim { 0xffb07f33 };
const juce::Colour ledRed      { 0xffff4637 };
const juce::Colour buttonFill  { 0xff282a2e };
const juce::Colour buttonFillOn { 0xff3a3e44 };
const juce::Colour buttonEdge  { 0xff60646a };

juce::Font trackedFont (float size, int style, float kerning)
{
    juce::Font font (juce::FontOptions (size, style));
    font.setExtraKerningFactor (kerning);
    return font;
}

juce::Font monoFont (float size)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          size, juce::Font::bold));
}
} // namespace

//==============================================================================
// LCD-style menu trigger (Program / Preset)
void LcdMenuButton::setDisplayedText (const juce::String& newText)
{
    if (displayedText != newText)
    {
        displayedText = newText;
        repaint();
    }
}

void LcdMenuButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (lcdBg);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colour (0xff05070a));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (highlighted || down ? 0.16f : 0.07f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 3.0f, 1.0f);

    // Small caption on the left, value in large mono type after it.
    g.setColour (lcdAmberDim);
    g.setFont (trackedFont (10.0f, juce::Font::plain, 0.18f));
    g.drawText (caption, getLocalBounds().withX (12).withWidth (64),
                juce::Justification::centredLeft, false);

    auto valueArea = getLocalBounds().withX (78).withRight (getWidth() - 8);
    float size = 16.0f;
    while (size > 9.0f
           && juce::GlyphArrangement::getStringWidth (monoFont (size), displayedText)
                  > (float) valueArea.getWidth())
        size -= 0.5f;
    g.setColour (highlighted || down ? lcdAmber.brighter (0.25f) : lcdAmber);
    g.setFont (monoFont (size));
    g.drawFittedText (displayedText, valueArea, juce::Justification::centredLeft, 1, 0.7f);
}

//==============================================================================
// A / B / copy panel buttons
void PanelButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat();
    const bool on = getToggleState();
    g.setColour (on ? buttonFillOn : (highlighted || down ? buttonFill.brighter (0.12f) : buttonFill));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (buttonEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    auto textArea = getLocalBounds();
    if (led && on)
    {
        const float cx = 11.0f, cy = bounds.getCentreY();
        g.setColour (ledRed.withAlpha (0.25f));
        g.fillEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour (ledRed);
        g.fillEllipse (cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
        textArea = textArea.withX (12);
    }
    g.setColour (on ? juce::Colours::white : labelColour);
    g.setFont (juce::FontOptions (13.5f, juce::Font::plain));
    g.drawText (getButtonText(), textArea, juce::Justification::centred, false);
}

//==============================================================================
// ON/OFF LED button
void PowerButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool on = getToggleState();
    const float cx = (float) getWidth() * 0.5f, cy = 20.0f;
    if (on)
    {
        g.setColour (ledRed.withAlpha (0.22f));
        g.fillEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f);
        g.setColour (ledRed);
    }
    else
    {
        g.setColour (highlighted || down ? juce::Colour (0xff5a2a26) : juce::Colour (0xff3a2320));
    }
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour (juce::Colour (0xff0c0d0e));
    g.drawEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f, 1.0f);

    g.setColour (on ? labelColour : labelColour.withAlpha (0.45f));
    g.setFont (trackedFont (10.5f, juce::Font::plain, 0.15f));
    g.drawText ("ON", getLocalBounds().withY (34).withHeight (16),
                juce::Justification::centred, false);
}

//==============================================================================
// FREEZE button: amber lamp (lit when on, dim when off) + caption
void FreezeButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat();
    const bool on = getToggleState();
    g.setColour (on ? buttonFillOn : (highlighted || down ? buttonFill.brighter (0.12f) : buttonFill));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (buttonEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    const float cx = 13.0f, cy = bounds.getCentreY();
    if (on)
    {
        g.setColour (lcdAmber.withAlpha (0.25f));
        g.fillEllipse (cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
        g.setColour (lcdAmber);
    }
    else
    {
        g.setColour (juce::Colour (0xff5a4632));
    }
    g.fillEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f);
    g.setColour (juce::Colour (0xff0c0d0e));
    g.drawEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.0f);

    g.setColour (on ? juce::Colours::white : labelColour);
    g.setFont (trackedFont (10.5f, juce::Font::plain, 0.04f));
    g.drawText ("FREEZE", getLocalBounds().withX (18), juce::Justification::centred, false);
}

//==============================================================================
// Knob rendering: dark body, tick marks, amber value arc, white
// pointer line (mockup A2).
struct RetroVerbQrAudioProcessorEditor::KnobLookAndFeel final : public juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override
    {
        const auto centre = juce::Point<float> ((float) x + (float) width * 0.5f,
                                                (float) y + (float) height * 0.5f);
        const float outerR = (float) juce::jmin (width, height) * 0.5f;
        const float bodyR = outerR * 0.69f;
        const float arcR = bodyR + 4.0f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto pointAt = [&centre] (float radius, float a)
        {
            return juce::Point<float> (centre.x + radius * std::cos (a - juce::MathConstants<float>::halfPi),
                                       centre.y + radius * std::sin (a - juce::MathConstants<float>::halfPi));
        };

        // Tick marks
        g.setColour (juce::Colour (0xff787d84));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = rotaryStartAngle
                          + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
            g.drawLine (juce::Line<float> (pointAt (bodyR + 7.0f, a), pointAt (bodyR + 12.0f, a)), 1.0f);
        }

        // Arc track + value arc
        const float arcWidth = juce::jmax (2.0f, outerR * 0.055f);
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                             rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff3a3d42));
        g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        if (sliderPos > 0.005f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                                 rotaryStartAngle, angle, true);
            g.setColour (lcdAmber);
            g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // Body
        g.setColour (juce::Colour (0xff34373c));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (juce::Colour (0xff5a5f66));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);
        const float innerR = bodyR * 0.78f;
        g.setColour (juce::Colour (0xff3e4147));
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour (juce::Colour (0xff282a2e));
        g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // Knurl dots around the rim
        g.setColour (juce::Colour (0xff1e1f22));
        for (int i = 0; i < 24; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 24.0f;
            const auto p = pointAt (bodyR * 0.9f, a);
            g.fillEllipse (p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
        }

        // Pointer line
        g.setColour (juce::Colour (0xfff0f2f5));
        g.drawLine (juce::Line<float> (pointAt (bodyR * 0.35f, angle),
                                       pointAt (bodyR * 0.72f, angle)),
                    juce::jmax (2.5f, outerR * 0.055f));
    }
};

//==============================================================================
RetroVerbQrAudioProcessorEditor::RetroVerbQrAudioProcessorEditor (RetroVerbQrAudioProcessor& p)
    : AudioProcessorEditor (&p),
      knobLookAndFeel (std::make_unique<KnobLookAndFeel>()),
      audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    // Menu item names come from the choice parameters themselves,
    // so the menus can never drift from the processor's lists.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (RetroVerbQrAudioProcessor::presetParameterID)))
        factoryPresetNames = choice->choices;
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (RetroVerbQrAudioProcessor::programParameterID)))
        programNames = choice->choices;

    titleLabel.setText ("REVIVERB QR", juce::dontSendNotification);
    titleLabel.setFont (trackedFont (19.0f, juce::Font::bold, 0.16f));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe8ebee));
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    // LCD menu triggers: plain buttons, own PopupMenus (see header).
    programBox.setTitle ("Program");
    programBox.onClick = [this] { openProgramMenu(); };
    addAndMakeVisible (programBox);
    presetBox.setTitle ("Preset");
    presetBox.onClick = [this] { openPresetMenu(); };
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    refreshProgramDisplay();

    // FREEZE: amber-lamp toggle left of the A/B buttons. Toggle
    // state is display-only, synced from the parameter by the
    // timer; clicking toggles the freeze parameter.
    freezeButton.setTitle ("Freeze");
    freezeButton.setTooltip ("Freeze");
    freezeButton.setToggleState (
        apvts.getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f,
        juce::dontSendNotification);
    freezeButton.onClick = [this]
    {
        const bool currentlyOn = audioProcessor.getValueTreeState()
            .getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f;
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerbQrAudioProcessor::freezeParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (currentlyOn ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
        freezeButton.setToggleState (! currentlyOn, juce::dontSendNotification);
    };
    addAndMakeVisible (freezeButton);

    // A/B comparison buttons: the active slot carries the red LED.
    // Switching auto-keeps the edits of the slot being left
    // (processor side).
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    addAndMakeVisible (abButtonA);
    addAndMakeVisible (abButtonB);

    // Copy A -> B sits between the slot buttons (" > " ASCII at
    // 28 px: the arrow glyph rendered as "..." in the DAW). It only
    // copies the stored snapshot; it does not switch slots or
    // change the sound.
    abCopyButton.setTitle ("Copy A to B");
    abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();

    powerButton.setTitle ("ON/OFF");
    powerButton.setToggleState (
        apvts.getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f,
        juce::dontSendNotification);
    powerButton.onClick = [this]
    {
        // Toggle from the parameter's current state (the button's
        // own toggle state is display-only, synced by the timer).
        const bool currentlyOn = audioProcessor.getValueTreeState()
            .getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerbQrAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (currentlyOn ? 1.0f : 0.0f));
            param->endChangeGesture();
        }
        powerButton.setToggleState (! currentlyOn, juce::dontSendNotification);
    };
    addAndMakeVisible (powerButton);

    struct KnobSetup { const char* name; const char* parameterID; };
    // Signal-flow order (approved mockup A2): top row Pre-Delay ->
    // Decay -> Room Size -> Density -> Width (input timing, tail
    // length and room size, texture, spread); bottom row Bass
    // Decay / Damping (tail shaping) bottom-left, Low/High Cut
    // centre, Mix / Output bottom-right (series rule).
    const KnobSetup setups[11] = {
        { "PRE-DELAY", RetroVerbQrAudioProcessor::preDelayParameterID },
        { "DECAY",     RetroVerbQrAudioProcessor::decayParameterID },
        { "ROOM SIZE", RetroVerbQrAudioProcessor::roomSizeParameterID },
        { "DENSITY",   RetroVerbQrAudioProcessor::densityParameterID },
        { "WIDTH",     RetroVerbQrAudioProcessor::widthParameterID },
        { "BASS DECAY", RetroVerbQrAudioProcessor::bassDecayParameterID },
        { "DAMPING",   RetroVerbQrAudioProcessor::dampingParameterID },
        { "LOW CUT",   RetroVerbQrAudioProcessor::lowCutParameterID },
        { "HIGH CUT",  RetroVerbQrAudioProcessor::highCutParameterID },
        { "MIX",       RetroVerbQrAudioProcessor::mixParameterID },
        { "OUTPUT",    RetroVerbQrAudioProcessor::outputParameterID },
    };
    for (int i = 0; i < 11; ++i)
    {
        auto& knob = knobs[i];
        knob.parameterID = setups[i].parameterID;
        knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.slider.setLookAndFeel (knobLookAndFeel.get());
        knob.slider.setTitle (setups[i].name);
        knob.slider.onValueChange = [this] { refreshValueLabels(); };
        addAndMakeVisible (knob.slider);

        knob.nameLabel.setText (setups[i].name, juce::dontSendNotification);
        knob.nameLabel.setFont (trackedFont (i < 5 ? 12.0f : 11.0f, juce::Font::plain, 0.12f));
        knob.nameLabel.setColour (juce::Label::textColourId, labelColour);
        knob.nameLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob.nameLabel);

        knob.valueLabel.setFont (monoFont (i < 5 ? 13.0f : 12.0f));
        knob.valueLabel.setColour (juce::Label::textColourId, lcdAmber);
        knob.valueLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob.valueLabel);

        knobAttachments[i] = std::make_unique<SliderAttachment> (apvts, setups[i].parameterID, knob.slider);
    }
    refreshValueLabels();

    // Version from the project definition (CMake project VERSION
    // via ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (10.5f));
    versionLabel.setJustificationType (juce::Justification::centredRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colour (0xff8c9198));
    addAndMakeVisible (versionLabel);

    setSize (720, 420);
    startTimerHz (15);
}

RetroVerbQrAudioProcessorEditor::~RetroVerbQrAudioProcessorEditor()
{
    stopTimer();
    for (auto& knob : knobs)
        knob.slider.setLookAndFeel (nullptr);
}

void RetroVerbQrAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerButton.getToggleState() != effectOn)
        powerButton.setToggleState (effectOn, juce::dontSendNotification);
    const bool frozen = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f;
    if (freezeButton.getToggleState() != frozen)
        freezeButton.setToggleState (frozen, juce::dontSendNotification);

    // Keep the A/B LED, the program display and the factory preset
    // display in sync with changes that did not come from this
    // editor (automation, state load). While a user preset is
    // shown it owns the preset display.
    updateABButtons();
    refreshProgramDisplay();
    if (currentUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
    refreshValueLabels();
}

void RetroVerbQrAudioProcessorEditor::refreshValueLabels()
{
    auto& apvts = audioProcessor.getValueTreeState();
    for (auto& knob : knobs)
    {
        // parameterID is still null for knobs not set up yet (the
        // first attachment already fires onValueChange during
        // construction).
        if (knob.parameterID == nullptr)
            continue;
        if (auto* param = apvts.getParameter (knob.parameterID))
        {
            const auto text = param->getCurrentValueAsText();
            if (knob.valueLabel.getText() != text)
                knob.valueLabel.setText (text, juce::dontSendNotification);
        }
    }
}

void RetroVerbQrAudioProcessorEditor::refreshProgramDisplay()
{
    const int index = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::programParameterID)->load();
    if (index >= 0 && index < programNames.size())
        programBox.setDisplayedText (programNames[index].toUpperCase());
}

//==============================================================================
// Preset menu (template pattern): the 20 factory presets (ids
// 1..20, driven through the preset parameter exactly as before),
// user presets (ids 100+index, applied from their JSON files),
// delete submenu (ids 200+index) and the save action (id 1000) -
// all in the one menu, unchanged from v1.1.0. The editor's own
// PopupMenu reports every chosen id - including the currently
// shown preset - and 0 when dismissed, so re-selecting re-applies
// and cancelling changes nothing.

namespace
{
constexpr int userPresetIdBase = 100;
constexpr int deleteUserPresetIdBase = 200;
constexpr int saveUserPresetId = 1000;
} // namespace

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
    presetBox.setDisplayedText (text.toUpperCase());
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

//==============================================================================
// Program menu: same pattern; choosing a program drives the
// program parameter exactly as the old ComboBox attachment did
// (the wet-fade on program change is processor-side, unchanged).
void RetroVerbQrAudioProcessorEditor::openProgramMenu()
{
    juce::PopupMenu menu;
    const int current = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::programParameterID)->load();
    for (int i = 0; i < programNames.size(); ++i)
        menu.addItem (i + 1, programNames[i], true, current == i);
    ++programMenuOpenCount;
    juce::Component::SafePointer<RetroVerbQrAudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handleProgramMenuResult (result);
    };
    if (programMenuPresenter != nullptr)
        programMenuPresenter (menu, callback); // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&programBox), callback);
}

void RetroVerbQrAudioProcessorEditor::handleProgramMenuResult (int result)
{
    if (result < 1 || result > programNames.size())
        return; // dismissed: change nothing
    if (auto* param = audioProcessor.getValueTreeState()
            .getParameter (RetroVerbQrAudioProcessor::programParameterID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) (result - 1)));
        param->endChangeGesture();
    }
    refreshProgramDisplay();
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

void RetroVerbQrAudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive)
        abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive)
        abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}

void RetroVerbQrAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (panelTop, 0.0f, 0.0f,
                                   panelBottom, 0.0f, bounds.getHeight(), false);
    g.setGradientFill (gradient);
    g.fillRect (bounds);

    // Subtle brushed-metal vertical lines
    g.setColour (juce::Colours::white.withAlpha (0.015f));
    for (int x = 0; x < getWidth(); x += 3)
        g.drawVerticalLine (x, 0.0f, bounds.getHeight());

    g.setColour (panelBorder);
    g.drawRect (bounds.reduced (0.5f), 1.0f);

    // Corner screws
    for (auto centre : { juce::Point<float> (14.0f, 14.0f),
                         juce::Point<float> ((float) getWidth() - 14.0f, 14.0f),
                         juce::Point<float> (14.0f, (float) getHeight() - 14.0f),
                         juce::Point<float> ((float) getWidth() - 14.0f, (float) getHeight() - 14.0f) })
    {
        g.setColour (juce::Colour (0xff2c2e32));
        g.fillEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xff60646a));
        g.drawEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f, 1.0f);
        g.setColour (juce::Colour (0xff141517));
        g.drawLine (centre.x - 3.0f, centre.y, centre.x + 3.0f, centre.y, 1.0f);
    }

    // LCD frames behind the top-row value labels
    for (const auto& box : valueBoxBounds)
    {
        if (box.isEmpty())
            continue;
        const auto fb = box.toFloat();
        g.setColour (lcdBg);
        g.fillRoundedRectangle (fb, 3.0f);
        g.setColour (juce::Colour (0xff05070a));
        g.drawRoundedRectangle (fb.reduced (0.5f), 3.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawRoundedRectangle (fb.reduced (1.5f), 2.0f, 1.0f);
    }
}

void RetroVerbQrAudioProcessorEditor::resized()
{
    titleLabel.setBounds (0, 12, getWidth(), 32);

    programBox.setBounds (36, 58, 200, 34);
    presetBox.setBounds (246, 58, 180, 34);
    freezeButton.setBounds (436, 58, 80, 34);
    abButtonA.setBounds (524, 58, 38, 34);
    abCopyButton.setBounds (568, 58, 28, 34);
    abButtonB.setBounds (602, 58, 38, 34);
    powerButton.setBounds (640, 52, 56, 60);

    const int rowACentres[5] = { 84, 222, 360, 498, 636 };
    for (int i = 0; i < 5; ++i)
    {
        const int cx = rowACentres[i];
        knobs[i].nameLabel.setBounds (cx - 69, 114, 138, 20);
        knobs[i].slider.setBounds (cx - 52, 136, 104, 104);
        valueBoxBounds[i] = { cx - 46, 248, 92, 22 };
        knobs[i].valueLabel.setBounds (valueBoxBounds[i]);
    }

    const int rowBCentres[6] = { 70, 188, 306, 424, 542, 660 };
    for (int i = 0; i < 6; ++i)
    {
        const int cx = rowBCentres[i];
        auto& knob = knobs[5 + i];
        knob.nameLabel.setBounds (cx - 59, 284, 118, 18);
        knob.slider.setBounds (cx - 42, 298, 84, 84);
        knob.valueLabel.setBounds (cx - 46, 382, 92, 18);
    }

    versionLabel.setBounds (getWidth() - 80, getHeight() - 18, 54, 14);
}
