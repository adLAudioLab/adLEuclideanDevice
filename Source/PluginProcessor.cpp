#include "PluginProcessor.h"
#include "PluginEditor.h"

// Catch a disabled/misnamed VST3 MIDI-output CMake flag at compile time.
#if ! defined (JucePlugin_ProducesMidiOutput) || (JucePlugin_ProducesMidiOutput != 1)
 #error "adLEuclideanDevice needs NEEDS_MIDI_OUTPUT TRUE in juce_add_plugin()"
#endif
#include <cmath>

namespace
{
int number (const std::atomic<float>* value) noexcept
{
    return static_cast<int> (std::lround (value->load (std::memory_order_relaxed)));
}
}

juce::String adLEuclideanDeviceAudioProcessor::parameterID (int trackIndex, const char* suffix)
{
    return "t" + juce::String (trackIndex + 1) + "_" + suffix;
}

juce::AudioProcessorValueTreeState::ParameterLayout
adLEuclideanDeviceAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const int notes[] = { 36, 38, 42, 46 };
    const int counts[] = { 4, 5, 7, 3 };
    const int lengths[] = { 16, 16, 12, 8 };
    for (int t = 0; t < adl::kTrackCount; ++t)
    {
        const auto prefix = "Track " + juce::String (t + 1) + " ";
        auto add = [&] (const char* suffix, const juce::String& name,
                       int lo, int hi, int value)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (
                juce::ParameterID { parameterID (t, suffix), 1 },
                prefix + name, lo, hi, value));
        };
        add ("steps", "Steps", 1, 32, lengths[t]);
        add ("hits", "Hits", 0, 32, counts[t]);
        add ("rotation", "Rotation", 0, 31, 0);
        add ("note", "Drum MIDI Note", 0, 127, notes[t]);
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "noteKey"), 1 }, prefix + "Note Key",
            juce::StringArray { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }, notes[t] % 12));
        add ("noteOctave", "Note Octave", -1, 8, notes[t] / 12 - 1);
        add ("chordOctave", "Chord Octave", -1, 8, notes[t] / 12 - 1);
        add ("velocity", "Velocity", 1, 127, 100);
        add ("gate", "Gate %", 5, 95, 50);
        add ("channel", "MIDI Channel", 1, 16, 1);
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { parameterID (t, "mute"), 1 }, prefix + "Mute", false));
        // Rhythmic controls remain common to all three modes.
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "division"), 1 }, prefix + "Division",
            juce::StringArray { "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T", "1/32T" },
            adl::kDefaultDivision));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "mode"), 1 }, prefix + "Mode",
            juce::StringArray { "DRUM", "NOTE", "CHORD" }, adl::kModeDrum));
        juce::StringArray scaleNames;
        for (const auto* name : adl::kScaleNames) scaleNames.add (name);
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "scale"), 1 }, prefix + "Scale",
            scaleNames, adl::kDefaultScale));
        add ("melodyLength", "Melody Length", 1, adl::kMelodyLength, 8);
        const int defaultDegrees[adl::kMelodyLength] = { 1, 3, 5, 3, 1, 5, 4, 2,
                                                          1, 2, 3, 5, 7, 5, 3, 2 };
        for (int n = 0; n < adl::kMelodyLength; ++n)
        {
            const auto suffix = "degree" + juce::String (n + 1);
            layout.add (std::make_unique<juce::AudioParameterInt> (
                juce::ParameterID { parameterID (t, suffix.toRawUTF8()), 1 },
                prefix + "Degree " + juce::String (n + 1),
                1, 15, defaultDegrees[n]));
        }
        add ("chordLength", "Chord Length", 1, adl::kChordLength, 4);
        add ("probability", "Probability %", 0, 100, 100);
        add ("velocityVariation", "Velocity Variation (+/-)", 0, 63, 0);
        add ("voiceVariation", "Chord Voice Variation %", 0, 100, 0);
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "harmonyMode"), 1 }, prefix + "Note Harmony",
            juce::StringArray { "OFF", "TONES", "PASSING" }, adl::kHarmonyOff));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "harmonySource"), 1 }, prefix + "Note Harmony Source",
            juce::StringArray { "T1", "T2", "T3", "T4" }, 3));
        // Composing helpers do not mutate a user's saved chords.
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "chordHarmonyMode"), 1 }, prefix + "Chord Harmony",
            juce::StringArray { "FREE", "TONAL", "HARMONIC" }, adl::kChordHarmonyFree));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "chordKey"), 1 }, prefix + "Chord Key",
            juce::StringArray { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { parameterID (t, "chordScale"), 1 }, prefix + "Chord Scale",
            scaleNames, adl::kDefaultScale));
        const int defaultRoots[4] = { 0, 8, 5, 7 };
        const int defaultQualities[4] = { 6, 5, 12, 4 };
        for (int n = 0; n < adl::kChordLength; ++n)
        {
            const auto prefixId = "chord" + juce::String (n + 1);
            const auto addChord = [&] (const char* suffix, const juce::String& caption,
                                       int lo, int hi, int initial)
            {
                const auto id = prefixId + suffix;
                layout.add (std::make_unique<juce::AudioParameterInt> (
                    juce::ParameterID { parameterID (t, id.toRawUTF8()), 1 },
                    prefix + "Chord " + juce::String (n+1) + " " + caption,
                    lo, hi, initial));
            };
            addChord ("Root", "Root", 0, 11, defaultRoots[n % 4]);
            addChord ("Quality", "Quality", 0, adl::kChordQualityCount - 1,
                      defaultQualities[n % 4]);
            addChord ("Inversion", "Inversion", 0, 6, 0);
            addChord ("Octave", "Octave", -2, 3, 0);
            addChord ("Play", "Play", 0, adl::kChordPlayCount-1, 0);
            addChord ("Spread", "Strum gesture", 0, 100, 50);
            addChord ("ArpRate", "ARP Rate", 0, 5, 1);
            addChord ("ArpLow", "ARP Oct Low", -2, 0, 0);
            addChord ("ArpHigh", "ARP Oct High", 0, 2, 0);
            addChord ("ArpGate", "ARP Gate", 10, 100, 75);
            addChord ("Anchor", "ARP Hold Pulse", 0, 4, 0);
            addChord ("Groove", "ARP Groove", 0, 3, 0);
            addChord ("GrooveIntensity", "ARP Groove Intensity", 0, 100, 55);
        }
    }
    return layout;
}

adLEuclideanDeviceAudioProcessor::adLEuclideanDeviceAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
           .withInput  ("Input", juce::AudioChannelSet::stereo(), true)
           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "ADL_EUCLIDEAN_STATE", createParameterLayout())
{
    for (int i = 0; i < adl::kTrackCount; ++i)
    {
        auto& p = parameterPointers[static_cast<std::size_t> (i)];
        p.steps    = parameters.getRawParameterValue (parameterID (i, "steps"));
        p.hits     = parameters.getRawParameterValue (parameterID (i, "hits"));
        p.rotation = parameters.getRawParameterValue (parameterID (i, "rotation"));
        p.note     = parameters.getRawParameterValue (parameterID (i, "note"));
        p.noteKey  = parameters.getRawParameterValue (parameterID (i, "noteKey"));
        p.noteOctave = parameters.getRawParameterValue (parameterID (i, "noteOctave"));
        p.chordOctave = parameters.getRawParameterValue (parameterID (i, "chordOctave"));
        p.velocity = parameters.getRawParameterValue (parameterID (i, "velocity"));
        p.gate     = parameters.getRawParameterValue (parameterID (i, "gate"));
        p.channel  = parameters.getRawParameterValue (parameterID (i, "channel"));
        p.mute     = parameters.getRawParameterValue (parameterID (i, "mute"));
        p.division = parameters.getRawParameterValue (parameterID (i, "division"));
        p.mode     = parameters.getRawParameterValue (parameterID (i, "mode"));
        p.scale    = parameters.getRawParameterValue (parameterID (i, "scale"));
        p.melodyLength = parameters.getRawParameterValue (parameterID (i, "melodyLength"));
        for (int n = 0; n < adl::kMelodyLength; ++n)
        {
            const auto suffix = "degree" + juce::String (n + 1);
            p.degree[static_cast<std::size_t> (n)] =
                parameters.getRawParameterValue (parameterID (i, suffix.toRawUTF8()));
            jassert (p.degree[static_cast<std::size_t> (n)] != nullptr);
        }
        p.chordLength = parameters.getRawParameterValue (parameterID (i, "chordLength"));
        p.probability = parameters.getRawParameterValue (parameterID (i, "probability"));
        p.velocityVariation = parameters.getRawParameterValue (parameterID (i, "velocityVariation"));
        p.voiceVariation = parameters.getRawParameterValue (parameterID (i, "voiceVariation"));
        p.harmonyMode = parameters.getRawParameterValue (parameterID (i, "harmonyMode"));
        p.harmonySource = parameters.getRawParameterValue (parameterID (i, "harmonySource"));
        p.chordHarmonyMode = parameters.getRawParameterValue (parameterID (i, "chordHarmonyMode"));
        p.chordKey = parameters.getRawParameterValue (parameterID (i, "chordKey"));
        p.chordScale = parameters.getRawParameterValue (parameterID (i, "chordScale"));
        for (int n = 0; n < adl::kChordLength; ++n)
        {
            const auto prefixId = "chord" + juce::String (n+1);
            auto& c = p.chord[static_cast<std::size_t>(n)];
            const auto fetch = [&] (const char* suffix)
            {
                const auto id = prefixId + suffix;
                return parameters.getRawParameterValue (parameterID (i, id.toRawUTF8()));
            };
            c.root = fetch ("Root");
            c.quality = fetch ("Quality");
            c.inversion = fetch ("Inversion");
            c.octave = fetch ("Octave");
            c.play = fetch ("Play");
            c.spread = fetch ("Spread");
            c.arpRate = fetch ("ArpRate");
            c.arpLow = fetch ("ArpLow");
            c.arpHigh = fetch ("ArpHigh");
            c.arpGate = fetch ("ArpGate");
            c.anchor = fetch ("Anchor");
            c.groove = fetch ("Groove");
            c.grooveIntensity = fetch ("GrooveIntensity");
            jassert (c.root && c.quality && c.inversion && c.octave && c.play && c.spread
                     && c.arpRate && c.arpLow && c.arpHigh && c.arpGate && c.anchor
                     && c.groove && c.grooveIntensity);
        }
        jassert (p.chordLength && p.probability && p.velocityVariation && p.voiceVariation
                 && p.harmonyMode && p.harmonySource
                 && p.chordHarmonyMode && p.chordKey && p.chordScale);
        jassert (p.noteKey && p.noteOctave && p.chordOctave);
        jassert (p.steps && p.hits && p.rotation && p.note && p.velocity
                 && p.gate && p.channel && p.mute && p.division && p.mode && p.scale
                 && p.melodyLength);
    }
}

adl::Track adLEuclideanDeviceAudioProcessor::getTrack (int trackIndex) const noexcept
{
    const auto& p = parameterPointers[static_cast<std::size_t> (juce::jlimit (0, 3, trackIndex))];
    adl::Track t;
    t.steps = number (p.steps);
    t.hits = number (p.hits);
    t.rotation = number (p.rotation);
    t.note = number (p.note); // DRUM only
    t.velocity = number (p.velocity);
    t.gate = number (p.gate);
    t.channel = number (p.channel);
    t.mute = number (p.mute) != 0;
    t.division = number (p.division);
    t.noteKey = number (p.noteKey);
    t.noteOctave = number (p.noteOctave);
    t.chordOctave = number (p.chordOctave);
    t.mode = number (p.mode);
    t.scale = number (p.scale);
    t.melodyLength = number (p.melodyLength);
    for (int n = 0; n < adl::kMelodyLength; ++n)
        t.degrees[static_cast<std::size_t> (n)] =
            number (p.degree[static_cast<std::size_t> (n)]);
    t.chordLength = number (p.chordLength);
    t.probability = number (p.probability);
    t.velocityVariation = number (p.velocityVariation);
    t.voiceVariation = number (p.voiceVariation);
    t.harmonyMode = number (p.harmonyMode);
    t.harmonySource = number (p.harmonySource);
    t.chordHarmonyMode = number (p.chordHarmonyMode);
    t.chordKey = number (p.chordKey);
    t.chordScale = number (p.chordScale);
    for (int n = 0; n < adl::kChordLength; ++n)
    {
        const auto& c = p.chord[static_cast<std::size_t>(n)];
        t.chords[static_cast<std::size_t>(n)] =
            { number (c.root), number (c.quality), number (c.inversion),
              number (c.octave), number (c.play), number (c.spread),
              number (c.arpRate), number (c.arpLow), number (c.arpHigh),
              number (c.arpGate), number (c.anchor), number(c.groove),
              number(c.grooveIntensity) };
    }
    return adl::sanitise (t);
}

void adLEuclideanDeviceAudioProcessor::setFullChordPreview(
    int track, int slot, const adl::Chord& chord) noexcept
{
    if(track<0 || track>=adl::kTrackCount || slot<0 || slot>=adl::kChordLength) return;
    const auto c=adl::sanitiseChord(chord);
    const int values[13] = { c.root,c.quality,c.inversion,c.octave,c.play,c.spreadMs,
                             c.arpRate,c.arpLow,c.arpHigh,c.arpGate,c.anchor,
                             c.groove,c.grooveIntensity };
    // Invalidate before writing to avoid publishing incomplete GUI drafts.
    fullPreviewGeneration.fetch_add(1,std::memory_order_acq_rel); // writer active
    fullPreviewToken.store(0,std::memory_order_release);
    chordPreview.store(0,std::memory_order_release);
    for(std::size_t i=0;i<13;++i)
        fullPreviewFields[i].store(values[i],std::memory_order_relaxed);
    fullPreviewToken.store(track*adl::kChordLength+slot+1,std::memory_order_release);
    fullPreviewGeneration.fetch_add(1,std::memory_order_release); // stable
}

void adLEuclideanDeviceAudioProcessor::prepareToPlay (double, int)
{
    engine.reset();
    clearChordPreview();
    displayPlaying.store (false, std::memory_order_relaxed);
    displaySyncOK.store (false, std::memory_order_relaxed);
    for(auto& s:displayChordSlot) s.store(-1,std::memory_order_relaxed);
}

void adLEuclideanDeviceAudioProcessor::releaseResources()
{
    // Never emit MIDI here: host calls this outside a processBlock.
    engine.reset();
    clearChordPreview();
}

bool adLEuclideanDeviceAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

template<typename SampleType>
void adLEuclideanDeviceAudioProcessor::process (juce::AudioBuffer<SampleType>& audio,
                                                 juce::MidiBuffer& midi)
{
    const int samples = audio.getNumSamples();
    // This effect leaves the audio unchanged, and replaces incoming MIDI.
    midi.clear();
    if (samples <= 0) return;

    auto sendMidi = [&] (const juce::MidiMessage& message, int offset)
    {
        midi.addEvent (message, juce::jlimit (0, samples - 1, offset));
    };
    const auto emit = [&] (const adl::MidiEvent& e)
    {
        if (e.type == adl::MidiEvent::Type::noteOn)
        {
            if (e.trackIndex >= 0 && e.trackIndex < adl::kTrackCount && e.velocity > 0)
                trigActivity[static_cast<std::size_t>(e.trackIndex)].fetch_add (1, std::memory_order_relaxed);
            sendMidi (juce::MidiMessage::noteOn (e.channel, e.note,
                                                static_cast<juce::uint8> (e.velocity)),
                      e.sampleOffset);
        }
        else
            sendMidi (juce::MidiMessage::noteOff (e.channel, e.note), e.sampleOffset);
    };
    auto* playHead = getPlayHead();
    if (playHead == nullptr)
    {
        displayPlaying.store (false, std::memory_order_relaxed);
        displaySyncOK.store (false, std::memory_order_relaxed);
        // Flush active notes through the MIDI output even if host timing
        // disappears; otherwise an active gate could remain stuck.
        engine.process (0.0, 120.0, samples, getSampleRate(), false, {}, emit);
        return;
    }
    const auto position = playHead->getPosition();
    const auto bpm = position ? position->getBpm() : juce::Optional<double> {};
    const auto ppq = position ? position->getPpqPosition() : juce::Optional<double> {};
    const bool syncValid = bpm.hasValue() && ppq.hasValue()
                           && std::isfinite (*bpm) && *bpm > 0.0
                           && std::isfinite (*ppq);
    const bool isPlaying = position && position->getIsPlaying();
    displayPlaying.store (isPlaying, std::memory_order_relaxed);
    displaySyncOK.store (syncValid, std::memory_order_relaxed);
    if (ppq.hasValue()) displayPpq.store (*ppq, std::memory_order_relaxed);

    std::array<adl::Track, adl::kTrackCount> settings {};
    for (int i = 0; i < adl::kTrackCount; ++i)
        settings[static_cast<std::size_t> (i)] = getTrack (i);

    // Non-destructive live CHORD/NOTE audition. Read only an atomic; GUI performs
    // guide analysis separately. The host parameters / saved preset stay untouched.
    adl::applyChordPreview(settings, chordPreview.load(std::memory_order_acquire));
    const auto previewBefore=fullPreviewGeneration.load(std::memory_order_acquire);
    const int fullToken=(previewBefore & 1u) == 0u
        ? fullPreviewToken.load(std::memory_order_acquire) : 0;
    if(fullToken > 0)
    {
        const int t=(fullToken-1)/adl::kChordLength;
        const int slot=(fullToken-1)%adl::kChordLength;
        if(t>=0 && t<adl::kTrackCount)
        {
            adl::Chord c;
            c.root=fullPreviewFields[0].load(std::memory_order_relaxed);
            c.quality=fullPreviewFields[1].load(std::memory_order_relaxed);
            c.inversion=fullPreviewFields[2].load(std::memory_order_relaxed);
            c.octave=fullPreviewFields[3].load(std::memory_order_relaxed);
            c.play=fullPreviewFields[4].load(std::memory_order_relaxed);
            c.spreadMs=fullPreviewFields[5].load(std::memory_order_relaxed);
            c.arpRate=fullPreviewFields[6].load(std::memory_order_relaxed);
            c.arpLow=fullPreviewFields[7].load(std::memory_order_relaxed);
            c.arpHigh=fullPreviewFields[8].load(std::memory_order_relaxed);
            c.arpGate=fullPreviewFields[9].load(std::memory_order_relaxed);
            c.anchor=fullPreviewFields[10].load(std::memory_order_relaxed);
            c.groove=fullPreviewFields[11].load(std::memory_order_relaxed);
            c.grooveIntensity=fullPreviewFields[12].load(std::memory_order_relaxed);
            if(fullPreviewGeneration.load(std::memory_order_acquire)==previewBefore)
                settings[static_cast<std::size_t>(t)].chords[static_cast<std::size_t>(slot)] = adl::sanitiseChord(c);
        }
    }
    // The host loop marker is distinct from a manual seek. Tell the core
    // whether a backward PPQ jump was a genuine host loop return.
    adl::TransportLoop loopInfo {};
    if (position && position->getIsLooping())
    {
        loopInfo.enabled = true;
        if (const auto points = position->getLoopPoints())
        {
            loopInfo.startPpq = points->ppqStart;
            loopInfo.endPpq = points->ppqEnd;
        }
    }
    engine.process (ppq.orFallback (0.0), bpm.orFallback (120.0), samples,
                    getSampleRate(), isPlaying && syncValid, settings, emit, loopInfo);
    for(int t=0;t<adl::kTrackCount;++t)
        displayChordSlot[static_cast<std::size_t>(t)].store(
            engine.lastTheoreticalChordSlot(t),std::memory_order_relaxed);

}

void adLEuclideanDeviceAudioProcessor::processBlock (juce::AudioBuffer<float>& audio,
                                                      juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    process (audio, midi);
}

void adLEuclideanDeviceAudioProcessor::processBlock (juce::AudioBuffer<double>& audio,
                                                      juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    process (audio, midi);
}

juce::AudioProcessorEditor* adLEuclideanDeviceAudioProcessor::createEditor()
{
    return new adLEuclideanDeviceAudioProcessorEditor (*this);
}

void adLEuclideanDeviceAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (const auto xml = parameters.copyState().createXml())
    {
        xml->setAttribute ("editorBlack", editorBlack.load());
        xml->setAttribute ("editorWidth", editorWidth.load());
        copyXmlToBinary (*xml, dest);
    }
}

void adLEuclideanDeviceAudioProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml != nullptr && xml->hasTagName (parameters.state.getType().toString()))
    {
        editorBlack.store (xml->getBoolAttribute ("editorBlack", false));
        editorWidth.store (juce::jlimit (896, 1920, xml->getIntAttribute ("editorWidth", 1152)));
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new adLEuclideanDeviceAudioProcessor();
}
