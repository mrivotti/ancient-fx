#include "PluginEditor.h"

using namespace ui;

DelayReverbEditor::DelayReverbEditor (DelayReverbProcessor& p)
    : AudioProcessorEditor (&p),
      titleBox ("ANCIENT FX"),
      presetBox ("", phosphorColour),
      presetAttachment (p.apvts, "preset", presetCombo),
      intensityPage (p.apvts,
                     "INTENSITY",
                     accentColour,
                     { { "feedbackAmt", "Feedback",   accentColour },
                       { "echoAmt",     "Echo",       accentColour },
                       { "pitchAmt",    "Pitch",      accentColour },
                       { "reverbAmt",   "Reverb",     accentColour },
                       { "cloudAmt",    "Cloud",      accentColour },
                       { "driftAmt",    "Drift",      accentColour },
                       { "grainSize",   "Grain Size", accentColour },
                       { "revAmt",      "Reverse",    accentColour } },
                     2),
      mainPage (p.apvts,
                "MAIN",
                phosphorColour,
                { { "mix",       "Mix",       mixColour, false, true },
                  { "intensity", "Intensity", accentColour },
                  { "glitch",    "Glitch",    glitchColour },
                  { "stereo",    "Stereo",    stereoColour },
                  { "tempoSync", "Sync",      tempoColour, false, false, { "OFF", "ON" } } },
                1, true),
      glitchPage (p.apvts,
                  "GLITCH",
                  glitchColour,
                  { { "stutterAmt", "Stutter",        glitchColour },
                    { "gateAmt",    "Gate",           glitchColour },
                    { "crushAmt",   "Crush",          glitchColour },
                    { "stutterLen", "Stutter Length", glitchColour },
                    { "rhythmDepth", "Rhythm",        glitchColour },
                    { "rhythmPattern", "Pattern",     glitchColour, false, false,
                      { "PUMP", "OFFBEAT", "STUTTER", "SYNCOP" } } },
                  2),
      stereoPage (p.apvts,
                  "STEREO",
                  stereoColour,
                  { { "width",   "Width",    stereoColour },
                    { "spread",  "Spread",   stereoColour },
                    { "bounce",  "Bounce",   stereoColour },
                    { "autoPan", "Auto-Pan", stereoColour } },
                  2),
      tempoPage (p.apvts,
                 "SYNC",
                 tempoColour,
                 { { "division", "Division", tempoColour, false, false,
                     { "1/16", "1/8.", "1/8", "1/4", "1/2", "1 BAR" } } },
                 1)
{
    setLookAndFeel (&ancientLook);

    // Preset names come straight from the processor's parameter.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("preset")))
        presetCombo.addItemList (choice->choices, 1);

    // The attachment ran before the items existed, so select the current preset now.
    presetCombo.setSelectedItemIndex (juce::roundToInt (p.apvts.getRawParameterValue ("preset")->load()),
                                      juce::dontSendNotification);

    presetCombo.setColour (juce::ComboBox::backgroundColourId, boxColour.brighter (0.05f));
    presetCombo.setColour (juce::ComboBox::textColourId, textColour);
    presetCombo.setColour (juce::ComboBox::outlineColourId, boxOutline.brighter (0.2f));
    presetCombo.setColour (juce::ComboBox::arrowColourId, phosphorColour);

    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    presetLabel.setFont (mono (14.0f));
    presetLabel.setColour (juce::Label::textColourId, phosphorColour);

    addAndMakeVisible (titleBox);
    addAndMakeVisible (presetBox);
    presetBox.addAndMakeVisible (presetLabel);   // labels sit inside the preset box
    presetBox.addAndMakeVisible (presetCombo);
    addAndMakeVisible (intensityPage);
    addAndMakeVisible (mainPage);
    addAndMakeVisible (glitchPage);
    addAndMakeVisible (stereoPage);
    addAndMakeVisible (tempoPage);
    addAndMakeVisible (scanlines);

    setSize (1240, 640);
}

DelayReverbEditor::~DelayReverbEditor()
{
    setLookAndFeel (nullptr);
}

void DelayReverbEditor::paint (juce::Graphics& g)
{
    g.fillAll (backgroundColour);
}

void DelayReverbEditor::resized()
{
    const int margin = 16;
    const int gap = 12;

    auto area = getLocalBounds().reduced (margin);

    // Top row: title on the left, preset dropdown on the right.
    auto topRow = area.removeFromTop (50);
    titleBox.setBounds (topRow.removeFromLeft (juce::jmin (420, topRow.getWidth() / 2)));
    topRow.removeFromLeft (gap);

    presetBox.setBounds (topRow);
    // The label and dropdown are children of presetBox, so they use its local coordinates.
    auto inner = presetBox.getLocalBounds().reduced (14, 8);
    presetLabel.setBounds (inner.removeFromLeft (80));
    inner.removeFromLeft (8);
    presetCombo.setBounds (inner.withSizeKeepingCentre (juce::jmin (360, inner.getWidth()), inner.getHeight()));

    area.removeFromTop (gap);

    // Five sections side by side, sized by weight: Main, Intensity, Glitch, Stereo, Tempo.
    KnobPage* pages[]   = { &mainPage, &intensityPage, &glitchPage, &stereoPage, &tempoPage };
    const int weights[] = { 1, 2, 2, 2, 2 }; // Main is half the width of the others
    const int numPages  = 5;
    const int totalWeight = 9;
    const int available = area.getWidth() - (numPages - 1) * gap;

    for (int i = 0; i < numPages; ++i)
    {
        const int width = (i == numPages - 1) ? area.getWidth() : available * weights[i] / totalWeight;
        pages[i]->setBounds (area.removeFromLeft (width));

        if (i < numPages - 1)
            area.removeFromLeft (gap);
    }

    scanlines.setBounds (getLocalBounds());
}
