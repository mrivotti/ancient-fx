#pragma once

#include "Theme.h"
#include <functional>

namespace ancient::theme
{
    // The content of the settings pop-up. It is its own window, so it carries its own copy of the skin's look.
    class SettingsContent : public juce::Component
    {
    public:
        SettingsContent (std::function<void (int)> onSkin, std::function<void (int)> onFontSize)
        {
            setLookAndFeel (&laf);
            skinLabel.setText ("Skin", juce::dontSendNotification);
            skinLabel.setColour (juce::Label::textColourId, text);
            addAndMakeVisible (skinLabel);

            for (int i = 0; i < numSkins; ++i)
                skinBox.addItem (juce::String (skins[i].name), i + 1);
            skinBox.setSelectedId (currentSkin + 1, juce::dontSendNotification);
            skinBox.setColour (juce::ComboBox::backgroundColourId, box.brighter (0.05f));
            skinBox.setColour (juce::ComboBox::textColourId, text);
            skinBox.setColour (juce::ComboBox::outlineColourId, boxOutline.brighter (0.2f));
            skinBox.setColour (juce::ComboBox::arrowColourId, phosphor);
            skinBox.onChange = [this, onSkin = std::move (onSkin)]
            {
                const int index = skinBox.getSelectedId() - 1;
                if (index < 0)
                    return;
                onSkin (index);   // the interface is rebuilt after this returns, so close the pop-up with it
                if (auto* callout = findParentComponentOfClass<juce::CallOutBox>())
                    callout->dismiss();
            };
            addAndMakeVisible (skinBox);

            fontLabel.setText ("Font", juce::dontSendNotification);
            fontLabel.setColour (juce::Label::textColourId, text);
            addAndMakeVisible (fontLabel);

            for (int i = 0; i < numFontSizes; ++i)
                fontBox.addItem (fontSizeNames[i], i + 1);
            fontBox.setSelectedId (fontSizeIndex + 1, juce::dontSendNotification);
            fontBox.setColour (juce::ComboBox::backgroundColourId, box.brighter (0.05f));
            fontBox.setColour (juce::ComboBox::textColourId, text);
            fontBox.setColour (juce::ComboBox::outlineColourId, boxOutline.brighter (0.2f));
            fontBox.setColour (juce::ComboBox::arrowColourId, phosphor);
            fontBox.onChange = [this, onFontSize = std::move (onFontSize)]
            {
                const int index = fontBox.getSelectedId() - 1;
                if (index < 0)
                    return;
                onFontSize (index);
                if (auto* callout = findParentComponentOfClass<juce::CallOutBox>())
                    callout->dismiss();
            };
            addAndMakeVisible (fontBox);
            setSize (260, 92);
        }

        ~SettingsContent() override
        {
            if (auto* callout = findParentComponentOfClass<juce::CallOutBox>())
                callout->setLookAndFeel (nullptr);   // the box borrowed our look, which goes away with us
            setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            fillSurface (g, b, box.interpolatedWith (amber, 0.07f));
            g.setColour (boxOutline);
            outlineSurface (g, b, 1.0f);
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced (10);
            auto skinRow = r.removeFromTop (32);
            skinLabel.setBounds (skinRow.removeFromLeft (60));
            skinBox.setBounds (skinRow);
            r.removeFromTop (6);
            fontLabel.setBounds (r.removeFromLeft (60));
            fontBox.setBounds (r);
        }

    private:
        LookAndFeel laf;
        juce::Label skinLabel, fontLabel;
        juce::ComboBox skinBox, fontBox;
    };

    // The top row every Ancient plugin shares: the title, previous and next preset buttons, the preset drop-down and
    // a Settings button (which holds the skin picker). The owner fills `presets`, and says what a skin change does with onSkinChosen.
    class HeaderBar : public juce::Component
    {
    public:
        static constexpr int height = 44;

        explicit HeaderBar (const juce::String& titleText) : title (titleText)
        {
            settingsButton.setWantsKeyboardFocus (false);
            settingsButton.setTooltip ("Settings");
            settingsButton.onClick = [this] { showSettings(); };

            for (auto* b : { &prevButton, &nextButton })
            {
                b->setWantsKeyboardFocus (false);
                addAndMakeVisible (*b);
            }
            prevButton.setTooltip ("Previous preset");
            nextButton.setTooltip ("Next preset");
            prevButton.onClick = [this] { step (-1); };
            nextButton.onClick = [this] { step (1); };

            presets.setTooltip ("Preset");

            addAndMakeVisible (title);
            addAndMakeVisible (settingsButton);
            addAndMakeVisible (presets);
        }

        // Moves to the previous or next preset, wrapping round, as if it had been picked in the drop-down.
        void step (int direction)
        {
            const int count = presets.getNumItems();
            if (count > 0)
                presets.setSelectedItemIndex ((presets.getSelectedItemIndex() + direction + count) % count,
                                              juce::sendNotificationSync);
        }

        // The pop-up with the settings; more rows can go in SettingsContent.
        void showSettings()
        {
            auto content = std::make_unique<SettingsContent> (
                [safe = juce::Component::SafePointer<HeaderBar> (this)] (int index)
                {
                    if (safe != nullptr && safe->onSkinChosen)
                        safe->onSkinChosen (index);
                },
                [safe = juce::Component::SafePointer<HeaderBar> (this)] (int index)
                {
                    if (safe != nullptr && safe->onFontSizeChosen)
                        safe->onFontSizeChosen (index);
                });
            // Inside the editor, so the pop-up stays within the plugin window instead of spilling over its edges.
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            auto area = settingsButton.getScreenBounds();
            if (editor != nullptr)
                area = editor->getLocalArea (nullptr, area);
            auto* look = &content->getLookAndFeel();
            auto& box = juce::CallOutBox::launchAsynchronously (std::move (content), area, editor);
            box.setLookAndFeel (look);
        }

        void resized() override
        {
            auto area = getLocalBounds();
            title.setBounds (area.removeFromLeft (300));
            area.removeFromLeft (10);
            settingsButton.setBounds (area.removeFromRight (110).reduced (2, 6));
            area.removeFromRight (8);
            area.removeFromLeft (16);
            auto row = area.reduced (0, 6);
            prevButton.setBounds (row.removeFromLeft (34));   // both buttons stay put, so clicking next
            row.removeFromLeft (4);                           // repeatedly never moves the pointer
            nextButton.setBounds (row.removeFromLeft (34));
            row.removeFromLeft (10);
            presets.setBounds (row.removeFromLeft (juce::jmin (320, row.getWidth())));
        }

        std::function<void (int skin)> onSkinChosen;
        std::function<void (int size)> onFontSizeChosen;
        juce::ComboBox presets;

    private:
        GlitchTitle title;
        juce::TextButton settingsButton { "Settings" };
        juce::TextButton prevButton { "<" }, nextButton { ">" };
    };

    // A font size change rebuilds the interface the same way.
    template <typename Editor, typename Rebuild>
    void changeFontSize (Editor* editor, int index, Rebuild rebuild)
    {
        saveFontSizeChoice (index);
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Editor> (editor), index, rebuild]
        {
            if (safe == nullptr)
                return;
            applyFontSize (index);
            rebuild (*safe);
        });
    }

    // A skin change rebuilds the whole interface, because controls read their colours when they are built.
    // The picker is inside what is replaced, so the swap waits until its callback has returned.
    template <typename Editor, typename Rebuild>
    void changeSkin (Editor* editor, int index, Rebuild rebuild)
    {
        saveSkinChoice (index);
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Editor> (editor), index, rebuild]
        {
            if (safe == nullptr)
                return;
            applySkin (index);
            rebuild (*safe);
        });
    }
}
