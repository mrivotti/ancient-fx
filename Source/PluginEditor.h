#pragma once

#include "PluginProcessor.h"
#include "AncientUI.h"

class DelayReverbEditor : public juce::AudioProcessorEditor
{
public:
    explicit DelayReverbEditor (DelayReverbProcessor&);
    ~DelayReverbEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Declared first so it outlives everything that uses it.
    ui::AncientLookAndFeel ancientLook;

    ui::GlitchTitle titleBox;
    ui::Box presetBox;          // background for the preset row
    juce::Label presetLabel;
    juce::ComboBox presetCombo;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment presetAttachment;

    ui::KnobPage intensityPage;
    ui::KnobPage mainPage;
    ui::KnobPage glitchPage;
    ui::KnobPage stereoPage;
    ui::KnobPage tempoPage;

    ui::ScanlineOverlay scanlines; // on top of everything

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayReverbEditor)
};
