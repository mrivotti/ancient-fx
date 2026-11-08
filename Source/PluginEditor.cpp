#include "PluginEditor.h"

using namespace ui;

DelayReverbEditor::DelayReverbEditor (DelayReverbProcessor& p)
    : AudioProcessorEditor (&p),
      titleBox ("AncientFx", boxColour.brighter (0.15f), 20.0f),
      presetBox ("", boxColour),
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
                       { "grainSize",   "Grain Size", accentColour } },
                     2),
      mainPage (p.apvts,
                "MAIN",
                mixColour,
                { { "intensity", "Intensity", accentColour },
                  { "glitch",    "Glitch",    glitchColour },
                  { "mix",       "Mix",       mixColour } },
                1),
      glitchPage (p.apvts,
                  "GLITCH",
                  glitchColour,
                  { { "stutterAmt", "Stutter",        glitchColour },
                    { "gateAmt",    "Gate",           glitchColour },
                    { "crushAmt",   "Crush",          glitchColour },
                    { "stutterLen", "Stutter Length", glitchColour } },
                  2),
      stereoPage (p.apvts,
                  "STEREO",
                  stereoColour,
                  { { "width",   "Width",   stereoColour },
                    { "spread",  "Spread",  stereoColour },
                    { "bounce",  "Bounce",  stereoColour },
                    { "autoPan", "Auto-Pan", stereoColour } },
                  2)
{
    // Preset names come straight from the processor's parameter.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("preset")))
        presetCombo.addItemList (choice->choices, 1);

    // The attachment ran before the items existed, so select the current preset now.
    presetCombo.setSelectedItemIndex (juce::roundToInt (p.apvts.getRawParameterValue ("preset")->load()),
                                      juce::dontSendNotification);

    presetCombo.setColour (juce::ComboBox::backgroundColourId, backgroundColour.brighter (0.05f));
    presetCombo.setColour (juce::ComboBox::textColourId, textColour);
    presetCombo.setColour (juce::ComboBox::outlineColourId, boxOutline);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    presetLabel.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    presetLabel.setColour (juce::Label::textColourId, textColour);

    addAndMakeVisible (titleBox);
    addAndMakeVisible (presetBox);
    presetBox.addAndMakeVisible (presetLabel);   // labels sit inside the preset box
    presetBox.addAndMakeVisible (presetCombo);
    addAndMakeVisible (intensityPage);
    addAndMakeVisible (mainPage);
    addAndMakeVisible (glitchPage);
    addAndMakeVisible (stereoPage);

    setSize (1120, 620);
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

    // Title box.
    titleBox.setBounds (area.removeFromTop (46));
    area.removeFromTop (gap);

    // Preset box: label and dropdown inside it.
    auto presetArea = area.removeFromTop (50);
    presetBox.setBounds (presetArea);
    // The label and dropdown are children of presetBox, so they use its local coordinates.
    auto inner = presetBox.getLocalBounds().reduced (14, 8);
    presetLabel.setBounds (inner.removeFromLeft (80));
    inner.removeFromLeft (8);
    presetCombo.setBounds (inner.withSizeKeepingCentre (juce::jmin (360, inner.getWidth()), inner.getHeight()));

    area.removeFromTop (gap);

    // Four sections side by side: Intensity, Main, Glitch, Stereo.
    const int totalWidth = area.getWidth() - 3 * gap;
    const int intensityWidth = totalWidth * 3 / 10;
    const int mainWidth      = totalWidth * 2 / 10;
    const int glitchWidth    = totalWidth * 3 / 10;
    const int stereoWidth    = totalWidth - intensityWidth - mainWidth - glitchWidth;

    intensityPage.setBounds (area.removeFromLeft (intensityWidth));
    area.removeFromLeft (gap);
    mainPage.setBounds (area.removeFromLeft (mainWidth));
    area.removeFromLeft (gap);
    glitchPage.setBounds (area.removeFromLeft (glitchWidth));
    area.removeFromLeft (gap);
    stereoPage.setBounds (area.removeFromLeft (stereoWidth));
}
