#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Visual theme: an old, bugged, glitching CRT terminal.
namespace ui
{
    inline const juce::Colour backgroundColour { 0xff070a06 };
    inline const juce::Colour boxColour        { 0xff0f1810 };
    inline const juce::Colour boxOutline       { 0xff2d4d36 };
    inline const juce::Colour textColour       { 0xffc8ffd4 };
    inline const juce::Colour phosphorColour   { 0xff7dff9a }; // Main section, title
    inline const juce::Colour accentColour     { 0xffffb13b }; // Intensity section (amber)
    inline const juce::Colour glitchColour     { 0xffff3d6b }; // Glitch section (red)
    inline const juce::Colour stereoColour     { 0xff38f0ff }; // Stereo section (cyan)
    inline const juce::Colour tempoColour      { 0xffb47aff }; // Sync section (purple)
    inline const juce::Colour mixColour        { 0xff7dff9a }; // Mix knob (phosphor)

    inline juce::Font mono (float size, bool bold = true)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                              size,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    // Look and feel: tick-mark knobs with block pointers and monospace text.
    class AncientLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        AncientLookAndFeel()
        {
            setColour (juce::ComboBox::backgroundColourId, boxColour.brighter (0.05f));
            setColour (juce::ComboBox::textColourId, textColour);
            setColour (juce::ComboBox::outlineColourId, boxOutline.brighter (0.2f));
            setColour (juce::ComboBox::arrowColourId, phosphorColour);

            setColour (juce::PopupMenu::backgroundColourId, boxColour);
            setColour (juce::PopupMenu::textColourId, textColour);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, phosphorColour.withAlpha (0.25f));
            setColour (juce::PopupMenu::highlightedTextColourId, textColour);
        }

        juce::Font getComboBoxFont (juce::ComboBox&) override { return mono (14.0f); }
        juce::Font getPopupMenuFont() override { return mono (14.0f); }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);

            // Ring of ticks, lit up to the current value.
            const int ticks = 28;
            for (int t = 0; t < ticks; ++t)
            {
                const float p = (float) t / (float) (ticks - 1);
                const float a = startAngle + p * (endAngle - startAngle);
                const bool lit = p <= sliderPos + 0.001f;

                g.setColour (lit ? accent : boxOutline.brighter (0.4f));
                g.drawLine (juce::Line<float> (centre.getPointOnCircumference (radius * 0.80f, a),
                                               centre.getPointOnCircumference (radius, a)),
                            lit ? 2.5f : 1.5f);
            }

            // Pixel-style pointer and centre block.
            g.setColour (accent);
            g.drawLine (juce::Line<float> (centre, centre.getPointOnCircumference (radius * 0.6f, angle)), 3.0f);
            g.fillRect (juce::Rectangle<float> (6.0f, 6.0f).withCentre (centre));
        }

        // On/off switch: a square-edged track with a sliding block, lit in the section colour when on.
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                               bool highlighted, bool /*down*/) override
        {
            const bool on = button.getToggleState();
            const auto accent = button.findColour (juce::ToggleButton::tickColourId);
            const auto b = button.getLocalBounds().toFloat().reduced (2.0f);

            // Track: glows faintly when on.
            g.setColour (on ? accent.withAlpha (0.18f) : backgroundColour);
            g.fillRect (b);
            g.setColour (on ? accent : boxOutline.brighter (highlighted ? 0.6f : 0.3f));
            g.drawRect (b, 2.0f);

            // Block slides between the left (off) and right (on) halves.
            const float pad = 4.0f;
            const float half = b.getWidth() * 0.5f;
            auto block = juce::Rectangle<float> (b.getX() + (on ? half : 0.0f), b.getY(), half, b.getHeight())
                             .reduced (pad);

            if (on)
            {
                g.setColour (accent.withAlpha (0.25f));
                g.fillRect (block.expanded (2.0f));
            }

            g.setColour (on ? accent : boxOutline.brighter (0.4f));
            g.fillRect (block);

            // Labels: the lit side is dark text on the block, the other side is dim text.
            g.setFont (mono (12.0f));
            auto offHalf = b.withWidth (half);
            auto onHalf  = b.withTrimmedLeft (half);
            g.setColour (on ? textColour.withAlpha (0.35f) : backgroundColour);
            g.drawText ("OFF", offHalf, juce::Justification::centred, false);
            g.setColour (on ? backgroundColour : textColour.withAlpha (0.35f));
            g.drawText ("ON", onHalf, juce::Justification::centred, false);
        }
    };

    // A square box with a double border and optional centred text. Also used as a background for controls.
    class Box : public juce::Component
    {
    public:
        Box (const juce::String& text, juce::Colour accent, float fontSize = 15.0f)
            : boxText (text), accentColour (accent), textSize (fontSize)
        {
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (boxColour);
            g.fillRect (b);
            g.setColour (boxOutline);
            g.drawRect (b, 1.0f);
            g.setColour (accentColour.withAlpha (0.55f));
            g.drawRect (b.reduced (4.0f), 1.0f);

            if (boxText.isNotEmpty())
            {
                g.setColour (accentColour);
                g.setFont (mono (textSize));
                g.drawText (boxText, getLocalBounds(), juce::Justification::centred);
            }
        }

    private:
        juce::String boxText;
        juce::Colour accentColour;
        float textSize;
    };

    // The main title, with occasional glitch frames: colour split and sliced bands.
    class GlitchTitle : public juce::Component, private juce::Timer
    {
    public:
        explicit GlitchTitle (const juce::String& text) : titleText (text)
        {
            startTimerHz (18);
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (boxColour);
            g.fillRect (b);
            g.setColour (boxOutline);
            g.drawRect (b, 1.0f);
            g.setColour (phosphorColour.withAlpha (0.55f));
            g.drawRect (b.reduced (4.0f), 1.0f);

            const auto area = getLocalBounds();
            g.setFont (mono (28.0f));

            // Base text.
            g.setColour (phosphorColour);
            g.drawText (titleText, area, juce::Justification::centred);

            if (glitchFrames > 0)
            {
                // Colour split: red and cyan ghosts.
                g.setColour (glitchColour.withAlpha (0.8f));
                g.drawText (titleText, area.translated (-4, 0), juce::Justification::centred);
                g.setColour (stereoColour.withAlpha (0.8f));
                g.drawText (titleText, area.translated (4, 0), juce::Justification::centred);

                // Sliced bands shifted sideways.
                for (int k = 0; k < 3; ++k)
                {
                    const int bandY = random.nextInt (juce::jmax (1, area.getHeight()));
                    const int bandH = 3 + random.nextInt (6);
                    const int dx    = random.nextInt (juce::Range<int> (-16, 17));

                    g.saveState();
                    g.reduceClipRegion (juce::Rectangle<int> (area.getX(), area.getY() + bandY, area.getWidth(), bandH));
                    g.setColour (textColour);
                    g.drawText (titleText, area.translated (dx, 0), juce::Justification::centred);
                    g.restoreState();
                }
            }
        }

    private:
        void timerCallback() override
        {
            if (glitchFrames > 0)
                --glitchFrames;
            else if (random.nextFloat() < 0.07f)
                glitchFrames = 2 + random.nextInt (4);

            repaint();
        }

        juce::String titleText;
        int glitchFrames = 0;
        juce::Random random;
    };

    // Scanlines, a vignette and a faint flicker, drawn over everything. Ignores the mouse.
    class ScanlineOverlay : public juce::Component, private juce::Timer
    {
    public:
        ScanlineOverlay()
        {
            setInterceptsMouseClicks (false, false);
            startTimerHz (12);
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds();

            // Vignette: darker towards the corners.
            juce::ColourGradient vignette (juce::Colours::transparentBlack, b.getCentre().toFloat(),
                                           juce::Colours::black.withAlpha (0.55f), b.getBottomRight().toFloat(),
                                           true);
            g.setGradientFill (vignette);
            g.fillRect (b);

            // Scanlines, flickering slightly.
            g.setColour (juce::Colours::black.withAlpha (flicker));
            for (int y = 0; y < b.getHeight(); y += 3)
                g.fillRect (0, y, b.getWidth(), 1);

            // Occasional rolling bar, like a bad CRT refresh.
            if (random.nextFloat() < 0.04f)
            {
                g.setColour (phosphorColour.withAlpha (0.05f));
                g.fillRect (0, random.nextInt (juce::jmax (1, b.getHeight())), b.getWidth(), 8);
            }
        }

    private:
        void timerCallback() override
        {
            flicker = 0.10f + 0.07f * random.nextFloat();
            repaint();
        }

        float flicker = 0.14f;
        juce::Random random;
    };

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
            g.setColour (boxColour.interpolatedWith (accent, 0.04f + 0.30f * v));
            g.fillRect (b);
            g.setColour (boxOutline.interpolatedWith (accent, 0.15f + 0.6f * v));
            g.drawRect (b, 1.0f);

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
                toggle->setBounds (area.withSizeKeepingCentre (120, 36));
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
            g.setColour (boxColour.interpolatedWith (sectionColour, highlighted ? 0.14f : 0.07f));
            g.fillRect (b);
            g.setColour (highlighted ? phosphorColour.withAlpha (0.7f) : boxOutline);
            g.drawRect (b, highlighted ? 2.0f : 1.0f);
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
