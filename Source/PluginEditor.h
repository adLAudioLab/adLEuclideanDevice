#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class adLEuclideanDeviceAudioProcessorEditor final
    : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit adLEuclideanDeviceAudioProcessorEditor (adLEuclideanDeviceAudioProcessor&);
    ~adLEuclideanDeviceAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    class TrackRow final : public juce::Component
    {
    public:
        TrackRow (adLEuclideanDeviceAudioProcessor&, int);
        ~TrackRow() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();
    private:
        void openChordEditor (int slot);
        adLEuclideanDeviceAudioProcessor& processor;
        int trackIndex = 0;
        juce::Label heading, modeLabel, scaleLabel, lengthLabel;
        juce::Label chordKeyLabel, chordScaleLabel, noteKeyLabel;
        juce::ComboBox noteKeyChoice;
        juce::ComboBox chordHarmonyChoice, chordKeyChoice, chordScaleChoice;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
            chordHarmonyAttachment, chordKeyAttachment, chordScaleAttachment, noteKeyAttachment;
        juce::Label probabilityLabel, velocityVariationLabel, voiceVariationLabel, divisionLabel;
        juce::Label noteHarmonyLabel, noteSourceLabel;
        juce::ComboBox noteHarmonyChoice, noteSourceChoice;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
            noteHarmonyAttachment, noteSourceAttachment;
        std::array<juce::Label, 7> labels;
        std::array<juce::Slider, 7> sliders;
        std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 7> attachments;
        juce::ComboBox modeChoice, scaleChoice, divisionChoice;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
            modeAttachment, scaleAttachment, divisionAttachment;
        juce::Slider melodyLengthControl, chordLengthControl;
        juce::Slider noteOctaveControl, chordOctaveControl;
        juce::Slider probabilityControl, velocityVariationControl, voiceVariationControl;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
            melodyLengthAttachment, chordLengthAttachment, probabilityAttachment,
            velocityVariationAttachment, voiceVariationAttachment,
            noteOctaveAttachment, chordOctaveAttachment;
        std::unique_ptr<juce::LookAndFeel> degreeLookAndFeel;
        std::unique_ptr<juce::LookAndFeel> compactNumberLookAndFeel;
        std::unique_ptr<juce::LookAndFeel> chordSlotLookAndFeel;
        std::unique_ptr<juce::LookAndFeel> vfdLookAndFeel;
        std::array<juce::Label, adl::kMelodyLength> degreeLabels, noteLabels;
        std::array<juce::Slider, adl::kMelodyLength> degreeControls;
        std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,
                   adl::kMelodyLength> degreeAttachments;
        std::array<juce::TextButton, adl::kChordLength> chordButtons;
        std::array<juce::Label, adl::kChordLength> chordIndices;
        juce::ToggleButton mute { "MUTE" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment;
        int shownMode = -1, shownLength = -1, shownDrumNote = -1, shownNoteRoot = -1,
            shownScale = -1, shownHarmonyMode = -1;
        std::array<int, adl::kMelodyLength> shownDegrees {};
        std::array<adl::Chord, adl::kChordLength> shownChords {};
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackRow)
    };
    adLEuclideanDeviceAudioProcessor& processor;
    bool black = false;
    void applyTheme();
    juce::Image facadeBackground;
    std::array<unsigned, adl::kTrackCount> lastTrig {};
    std::array<double, adl::kTrackCount> trigUntil {};
    juce::Component logicalCanvas;
    juce::Label title, subtitle, syncStatus;
    std::unique_ptr<juce::LookAndFeel> tooltipLookAndFeel;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::array<std::unique_ptr<TrackRow>, adl::kTrackCount> rows;
    juce::AffineTransform layoutTransform() const;
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (adLEuclideanDeviceAudioProcessorEditor)
};
