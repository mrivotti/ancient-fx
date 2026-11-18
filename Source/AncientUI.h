#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

// The interface is drawn in the current skin (see Theme.h). These names stay as short aliases for its colours,
// and always read the skin that is applied now.
namespace ui
{
    inline const juce::Colour& backgroundColour = ancient::theme::background;
    inline const juce::Colour& boxColour        = ancient::theme::box;
    inline const juce::Colour& boxOutline       = ancient::theme::boxOutline;
    inline const juce::Colour& textColour       = ancient::theme::text;
    inline const juce::Colour& phosphorColour   = ancient::theme::phosphor; // Main section, title
    inline const juce::Colour& accentColour     = ancient::theme::amber;    // Intensity section
    inline const juce::Colour& glitchColour     = ancient::theme::glitch;   // Glitch section
    inline const juce::Colour& stereoColour     = ancient::theme::cyan;     // Stereo section
    inline const juce::Colour& tempoColour      = ancient::theme::purple;   // Sync section
    inline const juce::Colour& mixColour        = ancient::theme::phosphor; // Mix knob

    using AncientLookAndFeel = ancient::theme::LookAndFeel;
    using Box                = ancient::theme::Box;
    using GlitchTitle        = ancient::theme::GlitchTitle;
    using ScanlineOverlay    = ancient::theme::ScanlineOverlay;

    inline juce::Font mono (float size, bool bold = true) { return ancient::theme::mono (size, bold); }

    // One control: a parameter ID, a label, a colour and whether it's a toggle.
    struct KnobSpec
    {
        const char* paramId;
        const char* label;
        juce::Colour colour;
        bool isToggle = false;
        bool isHero = false;   // special styling for a key control, like Mix
        std::vector<juce::String> valueNames = {}; // if set, the knob shows these names instead of numbers
        const char* unit = nullptr;                // if set, the value is shown as a number plus this unit
    };

    // A square cell with corner brackets, holding a labelled knob (or toggle).
    class KnobCell : public juce::Component, private juce::Timer
    {
    public:
        KnobCell (juce::AudioProcessorValueTreeState& apvts, const KnobSpec& spec)
            : accent (spec.colour),
              hero (spec.isHero)
        {
            startTimerHz (20); // keeps the value highlight in step with the knob, including host automation
            label.setText (juce::String (spec.label).toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (mono (12.0f));
            label.setColour (juce::Label::textColourId, hero ? phosphorColour : textColour);
            addAndMakeVisible (label);

            if (spec.isToggle)
            {
                toggle = std::make_unique<juce::ToggleButton>();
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
                slider->setColour (juce::Slider::rotarySliderOutlineColourId, boxOutline);
                slider->setColour (juce::Slider::thumbColourId, textColour);
                slider->setColour (juce::Slider::textBoxTextColourId, textColour);
                slider->setColour (juce::Slider::textBoxBackgroundColourId, backgroundColour);
                slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                slider->textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
                if (! spec.valueNames.empty())
                {
                    const auto names = spec.valueNames;
                    slider->textFromValueFunction = [names] (double v)
                    {
                        const int index = juce::jlimit (0, (int) names.size() - 1, juce::roundToInt (v));
                        return names[(size_t) index];
                    };
                }
                else if (spec.unit != nullptr)
                {
                    const juce::String unit = spec.unit;
                    slider->textFromValueFunction = [unit] (double v) { return juce::String (juce::roundToInt (v)) + " " + unit; };
                }

                sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, spec.paramId, *slider);
                addAndMakeVisible (*slider);
            }
        }

        void paint (juce::Graphics& g) override
        {
            const float v = normalised();
            auto b = getLocalBounds().toFloat().reduced (1.0f);

            // Background glows in the section colour as the value rises.
            ancient::theme::fillSurface (g, b, boxColour.interpolatedWith (accent, 0.04f + 0.30f * v));
            g.setColour (boxOutline.interpolatedWith (accent, 0.15f + 0.6f * v));
            ancient::theme::outlineSurface (g, b, 1.0f);

            if (ancient::theme::skin().radius <= 0.0f)   // brackets suit square corners only
            {
                // Corner brackets in the section colour, brighter at high values.
                g.setColour (accent.withAlpha (0.45f + 0.55f * v));
                const float len = 9.0f;
                const float thick = 2.0f;
                const auto r = b.reduced (3.0f);
    
                g.drawLine (r.getX(), r.getY(), r.getX() + len, r.getY(), thick);
                g.drawLine (r.getX(), r.getY(), r.getX(), r.getY() + len, thick);
                g.drawLine (r.getRight(), r.getY(), r.getRight() - len, r.getY(), thick);
                g.drawLine (r.getRight(), r.getY(), r.getRight(), r.getY() + len, thick);
                g.drawLine (r.getX(), r.getBottom(), r.getX() + len, r.getBottom(), thick);
                g.drawLine (r.getX(), r.getBottom(), r.getX(), r.getBottom() - len, thick);
                g.drawLine (r.getRight(), r.getBottom(), r.getRight() - len, r.getBottom(), thick);
                g.drawLine (r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - len, thick);
            }

            // Hero controls get an extra phosphor frame and tint, so they stand out.
            if (hero)
            {
                g.setColour (phosphorColour.withAlpha (0.10f));
                g.fillRect (b.reduced (5.0f));
                g.setColour (phosphorColour.withAlpha (0.8f));
                g.drawRect (b.reduced (4.0f), 1.5f);
            }

            // Value bar along the bottom edge.
            auto bar = b.reduced (6.0f, 0.0f).withY (b.getBottom() - 6.0f).withHeight (3.0f);
            g.setColour (boxOutline);
            g.fillRect (bar);
            g.setColour (accent);
            g.fillRect (bar.withWidth (bar.getWidth() * v));
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (10, 8);
            label.setBounds (area.removeFromTop (22));
            area.removeFromTop (2);

            if (slider != nullptr)
                slider->setBounds (area);

            if (toggle != nullptr)
            {
                const int side = juce::jmin (64, area.getWidth(), area.getHeight());
                toggle->setBounds (area.withSizeKeepingCentre (side, side));
            }
        }

    private:
        // 0..1 position of the control, whether a knob or a toggle.
        float normalised() const
        {
            if (slider != nullptr)
                return (float) slider->valueToProportionOfLength (slider->getValue());

            if (toggle != nullptr)
                return toggle->getToggleState() ? 1.0f : 0.0f;

            return 0.0f;
        }

        void timerCallback() override
        {
            const float v = normalised();

            if (std::abs (v - lastValue) > 0.0005f)
            {
                lastValue = v;
                repaint();
            }
        }

        juce::Colour accent;
        bool hero;
        float lastValue = -1.0f;
        juce::Label label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ToggleButton> toggle;
        // Attachments are declared after the controls they point to, so they are destroyed first.
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
    };

    // A section: a titled box above a grid of KnobCells.
    class KnobPage : public juce::Component
    {
    public:
        KnobPage (juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& title,
                  juce::Colour titleColour,
                  const std::vector<KnobSpec>& specs,
                  int columnCount,
                  bool isHighlighted = false)
            : titleBox (title, titleColour, 14.0f),
              sectionColour (titleColour),
              columns (columnCount),
              highlighted (isHighlighted)
        {
            addAndMakeVisible (titleBox);

            for (const auto& spec : specs)
            {
                cells.push_back (std::make_unique<KnobCell> (apvts, spec));
                addAndMakeVisible (*cells.back());
            }
        }

        void paint (juce::Graphics& g) override
        {
            // Dim background tinted with the section colour. The highlighted section is a little brighter.
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, boxColour.interpolatedWith (sectionColour, highlighted ? 0.14f : 0.07f));
            g.setColour (highlighted ? phosphorColour.withAlpha (0.7f) : boxOutline);
            ancient::theme::outlineSurface (g, b, highlighted ? 2.0f : 1.0f);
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
        juce::Colour sectionColour;
        std::vector<std::unique_ptr<KnobCell>> cells;
        int columns;
        bool highlighted;
    };
}
