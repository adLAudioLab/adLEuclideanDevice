#pragma once
#include <JuceHeader.h>
#include "EuclideanCore.h"
#include <array>
#include <atomic>
#include <cstdint>

class adLEuclideanDeviceAudioProcessor final : public juce::AudioProcessor
{
public:
    adLEuclideanDeviceAudioProcessor();
    ~adLEuclideanDeviceAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    adl::Track getTrack (int trackIndex) const noexcept;
    double getDisplayPpq() const noexcept { return displayPpq.load (std::memory_order_relaxed); }
    bool getDisplayPlaying() const noexcept { return displayPlaying.load (std::memory_order_relaxed); }
    int getDisplayChordSlot(int track) const noexcept
    {
        return track>=0 && track<adl::kTrackCount
            ? displayChordSlot[static_cast<std::size_t>(track)].load(std::memory_order_relaxed) : -1;
    }
    bool getDisplaySyncOK() const noexcept { return displaySyncOK.load (std::memory_order_relaxed); }

    static juce::String parameterID (int trackIndex, const char* suffix);
    // Transient GUI audition, not an APVTS parameter and never saved in presets.
    // 0 disables preview; nonzero overrides ONE CHORD slot in the audio thread's local copy.
    void setChordPreview(std::uint64_t word) noexcept { chordPreview.store(word, std::memory_order_release); }
    void clearChordPreview() noexcept
    {
        fullPreviewGeneration.fetch_add(1,std::memory_order_acq_rel);
        fullPreviewToken.store(0, std::memory_order_release);
        chordPreview.store(0, std::memory_order_release);
        fullPreviewGeneration.fetch_add(1,std::memory_order_release);
    }
    // Preview the complete chord, including interpretation, without changing
    // APVTS and without allocations on the audio thread.
    void setFullChordPreview(int track, int slot, const adl::Chord& chord) noexcept;

    std::array<std::atomic<unsigned>, adl::kTrackCount> trigActivity {};
    std::atomic<bool> editorBlack { false };
    std::atomic<int> editorWidth { 1152 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    struct ParameterPointers
    {
        std::atomic<float>* steps {};
        std::atomic<float>* hits {};
        std::atomic<float>* rotation {};
        std::atomic<float>* note {}; // DRUM MIDI note
        std::atomic<float>* noteKey {};
        std::atomic<float>* noteOctave {};
        std::atomic<float>* chordOctave {};
        std::atomic<float>* velocity {};
        std::atomic<float>* gate {};
        std::atomic<float>* channel {};
        std::atomic<float>* mute {};
        std::atomic<float>* division {};
        std::atomic<float>* mode {};
        std::atomic<float>* scale {};
        std::atomic<float>* melodyLength {};
        std::array<std::atomic<float>*, adl::kMelodyLength> degree {};
        std::atomic<float>* chordLength {};
        std::atomic<float>* probability {};
        std::atomic<float>* velocityVariation {};
        std::atomic<float>* voiceVariation {};
        std::atomic<float>* harmonyMode {};
        std::atomic<float>* harmonySource {};
        std::atomic<float>* chordHarmonyMode {};
        std::atomic<float>* chordKey {};
        std::atomic<float>* chordScale {};
        struct ChordPointers
        {
            std::atomic<float>* root {};
            std::atomic<float>* quality {};
            std::atomic<float>* inversion {};
            std::atomic<float>* octave {};
            std::atomic<float>* play {};
            std::atomic<float>* spread {};
            std::atomic<float>* arpRate {};
            std::atomic<float>* arpLow {};
            std::atomic<float>* arpHigh {};
            std::atomic<float>* arpGate {};
            std::atomic<float>* anchor {};
            std::atomic<float>* groove {};
            std::atomic<float>* grooveIntensity {};
        };
        std::array<ChordPointers, adl::kChordLength> chord {};
    };
    std::array<ParameterPointers, adl::kTrackCount> parameterPointers {};
    adl::Engine engine;
    std::atomic<std::uint64_t> chordPreview {0};
    // GUI writes these atomics before publishing the slot token. Audio thread
    // reads only atomic values; partial GUI updates are harmless transients.
    std::array<std::atomic<int>,13> fullPreviewFields {};
    std::atomic<std::uint32_t> fullPreviewGeneration {0};
    std::atomic<int> fullPreviewToken {0};
    std::atomic<double> displayPpq { 0.0 };
    std::array<std::atomic<int>,adl::kTrackCount> displayChordSlot {};
    std::atomic<bool> displayPlaying { false };
    std::atomic<bool> displaySyncOK { false };

    template<typename SampleType>
    void process (juce::AudioBuffer<SampleType>&, juce::MidiBuffer&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (adLEuclideanDeviceAudioProcessor)
};
