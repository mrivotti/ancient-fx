#include "PluginEditor.h"

using namespace ui;

DelayReverbPanel::DelayReverbPanel (DelayReverbProcessor& p)
    : header ("ANCIENT FX"),
      presetAttachment (p.apvts, "preset", header.presets),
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
                       { "reverseAmt",      "Reverse",    accentColour } },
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
                      { "PUMP", "OFFBEAT", "STUTTER", "SYNCOP" } },
                    { "freeze",     "Freeze",         glitchColour, true } },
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
        header.presets.addItemList (choice->choices, 1);

    // The attachment ran before the items existed, so select the current preset now.
    header.presets.setSelectedItemIndex (juce::roundToInt (p.apvts.getRawParameterValue ("preset")->load()),
                                         juce::dontSendNotification);

    header.onSkinChosen = [this] (int index) { if (onSkinChosen) onSkinChosen (index); };
    header.onFontSizeChosen = [this] (int index) { if (onFontSizeChosen) onFontSizeChosen (index); };

    addAndMakeVisible (header);
    addAndMakeVisible (intensityPage);
    addAndMakeVisible (mainPage);
    addAndMakeVisible (glitchPage);
    addAndMakeVisible (stereoPage);
    addAndMakeVisible (tempoPage);
    addAndMakeVisible (scanlines);

    setSize (designWidth, designHeight);
}

DelayReverbPanel::~DelayReverbPanel()
{
    setLookAndFeel (nullptr);
}

void DelayReverbPanel::paint (juce::Graphics& g)
{
    ancient::theme::paintBackdrop (g, getLocalBounds().toFloat());
}

void DelayReverbPanel::resized()
{
    const int margin = 16;
    const int gap = 12;

    auto area = getLocalBounds().reduced (margin);

    header.setBounds (area.removeFromTop (ancient::theme::HeaderBar::height));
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

//==============================================================================
DelayReverbEditor::DelayReverbEditor (DelayReverbProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    buildPanel();
    setSize (DelayReverbPanel::designWidth, DelayReverbPanel::designHeight);
}

void DelayReverbEditor::buildPanel()
{
    ancient::theme::ensureSkin();
    panel = std::make_unique<DelayReverbPanel> (processor);
    addAndMakeVisible (*panel);
    panel->setBounds (getLocalBounds());
    panel->onSkinChosen = [this] (int index)
    {
        ancient::theme::changeSkin (this, index, [] (DelayReverbEditor& e) { e.buildPanel(); });
    };
    panel->onFontSizeChosen = [this] (int index)
    {
        ancient::theme::changeFontSize (this, index, [] (DelayReverbEditor& e) { e.buildPanel(); });
    };
}

void DelayReverbEditor::paint (juce::Graphics& g)
{
    g.fillAll (ancient::theme::background);
}

void DelayReverbEditor::resized()
{
    if (panel != nullptr)
        panel->setBounds (getLocalBounds());
}
