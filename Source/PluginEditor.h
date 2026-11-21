#pragma once

#include "PluginProcessor.h"
#include "AncientUI.h"
#include "Header.h"

// The whole interface in the current skin. Colours are read when the controls are built, so a skin change
// builds a new panel (the editor below owns one).
class DelayReverbPanel : public juce::Component
{
public:
    explicit DelayReverbPanel (DelayReverbProcessor&);
    ~DelayReverbPanel() override;

    static constexpr int designWidth = 1240, designHeight = 640;

    std::function<void (int skin)> onSkinChosen;   // the skin picker was used
    std::function<void (int size)> onFontSizeChosen;   // the font size was changed

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Declared first so it outlives everything that uses it.
    ui::AncientLookAndFeel ancientLook;

    ancient::theme::HeaderBar header;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment presetAttachment;

    ui::KnobPage intensityPage;
    ui::KnobPage mainPage;
    ui::KnobPage glitchPage;
    ui::KnobPage stereoPage;
    ui::KnobPage tempoPage;

    ui::ScanlineOverlay scanlines; // on top of everything

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayReverbPanel)
};

class DelayReverbEditor : public juce::AudioProcessorEditor
{
public:
    explicit DelayReverbEditor (DelayReverbProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void buildPanel();

    DelayReverbProcessor& processor;
    std::unique_ptr<DelayReverbPanel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayReverbEditor)
};
