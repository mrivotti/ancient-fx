#pragma once

#include "Theme.h"
#include <functional>

namespace ancient::theme
{
    // The top row every Ancient plugin shares: the title, the skin picker, previous and next preset buttons and the
    // preset drop-down. The owner fills `presets`, and says what a skin change does with onSkinChosen.
    class HeaderBar : public juce::Component
    {
    public:
        static constexpr int height = 44;

        explicit HeaderBar (const juce::String& titleText) : title (titleText)
        {
            for (int i = 0; i < numSkins; ++i)
                skinBox.addItem (juce::String (skins[i].name), i + 1);
            skinBox.setSelectedId (currentSkin + 1, juce::dontSendNotification);
            skinBox.setTooltip ("Skin");
            skinBox.onChange = [this]
            {
                const int index = skinBox.getSelectedId() - 1;
                if (index >= 0 && onSkinChosen)
                    onSkinChosen (index);
            };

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
            addAndMakeVisible (skinBox);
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

        void resized() override
        {
            auto area = getLocalBounds();
            title.setBounds (area.removeFromLeft (300));
            area.removeFromLeft (10);
            skinBox.setBounds (area.removeFromLeft (150).reduced (0, 6));
            area.removeFromLeft (16);
            auto row = area.reduced (0, 6);
            prevButton.setBounds (row.removeFromLeft (34));   // both buttons stay put, so clicking next
            row.removeFromLeft (4);                           // repeatedly never moves the pointer
            nextButton.setBounds (row.removeFromLeft (34));
            row.removeFromLeft (10);
            presets.setBounds (row.removeFromLeft (juce::jmin (320, row.getWidth())));
        }

        std::function<void (int skin)> onSkinChosen;
        juce::ComboBox presets;

    private:
        GlitchTitle title;
        juce::ComboBox skinBox;
        juce::TextButton prevButton { "<" }, nextButton { ">" };
    };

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
