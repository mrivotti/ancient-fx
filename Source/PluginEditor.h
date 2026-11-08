#pragma once

#include "PluginProcessor.h"

namespace ui
{
    inline const juce::Colour backgroundColour { 0xff16161c };
    inline const juce::Colour boxColour       { 0xff262631 };
    inline const juce::Colour boxOutline      { 0xff3a3a48 };
    inline const juce::Colour accentColour    { 0xff3fb27f };
    inline const juce::Colour glitchColour    { 0xffe0508a };
    inline const juce::Colour mixColour       { 0xff4f8fe0 };
    inline const juce::Colour stereoColour    { 0xff9b6fe0 };
    inline const juce::Colour textColour      { 0xffe8e8ee };

    // A rounded box with optional centred text. Used for titles, and as a background for other controls.
    class Box : public juce::Component
    {
    public:
        Box (const juce::String& text, juce::Colour fill, float fontSize = 15.0f)
            : boxText (text), fillColour (fill), textSize (fontSize)
        {
        }

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (fillColour);
            g.fillRoundedRectangle (bounds, 8.0f);
            g.setColour (boxOutline);
            g.drawRoundedRectangle (bounds, 8.0f, 1.0f);

            if (boxText.isNotEmpty())
            {
                g.setColour (textColour);
                g.setFont (juce::FontOptions (textSize, juce::Font::bold));
                g.drawText (boxText, getLocalBounds(), juce::Justification::centred);
            }
        }

    private:
        juce::String boxText;
        juce::Colour fillColour;
        float textSize;
    };

    // One control on a page: a parameter ID, a label, a colour and whether it's a toggle.
    struct KnobSpec
    {
        const char* paramId;
        const char* label;
        juce::Colour colour;
        bool isToggle = false;
    };

    // A labelled rotary knob (or toggle) bound to a parameter, inside its own box.
    class KnobCell : public juce::Component
    {
    public:
        KnobCell (juce::AudioProcessorValueTreeState& apvts, const KnobSpec& spec)
        {
            label.setText (spec.label, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
            label.setColour (juce::Label::textColourId, textColour);
            addAndMakeVisible (label);

            if (spec.isToggle)
            {
                toggle = std::make_unique<juce::ToggleButton> ("On");
                toggle->setColour (juce::ToggleButton::textColourId, textColour);
                toggle->setColour (juce::ToggleButton::tickColourId, spec.colour);
                buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, spec.paramId, *toggle);
                addAndMakeVisible (*toggle);
            }
            else
            {
                slider = std::make_unique<juce::Slider> (juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
                slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
                slider->setColour (juce::Slider::rotarySliderFillColourId, spec.colour);
                slider->setColour (juce::Slider::rotarySliderOutlineColourId, backgroundColour.brighter (0.2f));
                slider->setColour (juce::Slider::thumbColourId, textColour);
                slider->setColour (juce::Slider::textBoxTextColourId, textColour);
                slider->setColour (juce::Slider::textBoxBackgroundColourId, backgroundColour);
                slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                slider->textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
                sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, spec.paramId, *slider);
                addAndMakeVisible (*slider);
            }
        }

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (boxColour);
            g.fillRoundedRectangle (bounds, 8.0f);
            g.setColour (boxOutline);
            g.drawRoundedRectangle (bounds, 8.0f, 1.0f);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (8, 6);
            label.setBounds (area.removeFromTop (22));
            area.removeFromTop (2);

            if (slider != nullptr)
                slider->setBounds (area);

            if (toggle != nullptr)
                toggle->setBounds (area.withSizeKeepingCentre (110, 30));
        }

    private:
        juce::Label label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ToggleButton> toggle;
        // Attachments are declared after the controls they point to, so they are destroyed first.
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
    };

    // A section: a titled box above a grid of KnobCells, each in its own box.
    class KnobPage : public juce::Component
    {
    public:
        KnobPage (juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& title,
                  juce::Colour titleColour,
                  const std::vector<KnobSpec>& specs,
                  int columnCount)
            : titleBox (title, titleColour.darker (0.35f), 14.0f), columns (columnCount)
        {
            addAndMakeVisible (titleBox);

            for (const auto& spec : specs)
            {
                cells.push_back (std::make_unique<KnobCell> (apvts, spec));
                addAndMakeVisible (*cells.back());
            }
        }

        void resized() override
        {
            const int gap = 8;
            auto area = getLocalBounds();

            titleBox.setBounds (area.removeFromTop (34));
            area.removeFromTop (gap);

            const int rows = (int) std::ceil ((double) cells.size() / (double) columns);
            const int cellWidth  = (area.getWidth() + gap) / columns;
            const int cellHeight = (area.getHeight() + gap) / juce::jmax (1, rows);

            for (size_t i = 0; i < cells.size(); ++i)
            {
                const int row = (int) i / columns;
                const int col = (int) i % columns;

                cells[i]->setBounds (area.getX() + col * cellWidth,
                                     area.getY() + row * cellHeight,
                                     cellWidth - gap,
                                     cellHeight - gap);
            }
        }

    private:
        Box titleBox;
        std::vector<std::unique_ptr<KnobCell>> cells;
        int columns;
    };
}

class DelayReverbEditor : public juce::AudioProcessorEditor
{
public:
    explicit DelayReverbEditor (DelayReverbProcessor&);
    ~DelayReverbEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Title and preset row, each in its own box.
    ui::Box titleBox;
    ui::Box presetBox;          // background for the preset row
    juce::Label presetLabel;
    juce::ComboBox presetCombo;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment presetAttachment;

    ui::KnobPage intensityPage;
    ui::KnobPage mainPage;
    ui::KnobPage glitchPage;
    ui::KnobPage stereoPage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayReverbEditor)
};
