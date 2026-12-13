#pragma once

// Pure C++17 Euclidean/MIDI scheduling core. No JUCE dependency.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <chrono>
#include <random>
#include <vector>

namespace adl
{
constexpr int kTrackCount = 4;
constexpr int kMelodyLength = 16; // capacity, displayed in one row
constexpr int kModeDrum = 0;
constexpr int kModeNote = 1;
constexpr int kModeChord = 2;
constexpr int kChordLength = 16;
// NOTE harmonisation is opt-in: OFF retains the authored melody.
constexpr int kHarmonyOff = 0;
constexpr int kHarmonyChordTones = 1;
constexpr int kHarmonyChordPassing = 2; // preserve stepwise approach notes between chord tones
// CHORD composing assistants: these never overwrite saved chords by changing mode.
constexpr int kChordHarmonyFree = 0;
constexpr int kChordHarmonyDiatonic = 1;
constexpr int kChordHarmonyFifths = 2;

// GUIDE is evaluated ONLY on the GUI thread, never in processBlock.
// Colour and harmonic intention are soft preferences, never hard exclusions.
enum class GuideIntent { colour, tension, resolution, transition, surprise };
enum class GuideColour { epure, enveloppant, flottant, trouble };
constexpr int kGuideColumns = 3; // CLASSIQUE, CREATIF, AUDACIEUX
constexpr int kGuideRows = 2;
constexpr int kGuidePageSize = kGuideColumns * kGuideRows;
constexpr int kGuideMaxPages = 4;


constexpr int kScaleCount = 10;
constexpr int kDefaultScale = 2; // Natural minor

// The "degree" numbers are one-based and continue into higher octaves.
// Musical scales are defined by semitone offsets from the selected MIDI root.
struct Scale
{
    int size;
    std::array<int, 12> semitones;
};
constexpr std::array<const char*, kScaleCount> kScaleNames {
    "Chromatic", "Major", "Natural minor", "Harmonic minor", "Dorian",
    "Phrygian", "Mixolydian", "Major pentatonic", "Minor pentatonic", "Blues"
};
constexpr std::array<Scale, kScaleCount> kScales {{
    { 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11} },
    {  7, {0, 2, 4, 5, 7, 9, 11} },
    {  7, {0, 2, 3, 5, 7, 8, 10} },
    {  7, {0, 2, 3, 5, 7, 8, 11} },
    {  7, {0, 2, 3, 5, 7, 9, 10} },
    {  7, {0, 1, 3, 5, 7, 8, 10} },
    {  7, {0, 2, 4, 5, 7, 9, 10} },
    {  5, {0, 2, 4, 7, 9} },
    {  5, {0, 3, 5, 7, 10} },
    {  6, {0, 3, 5, 6, 7, 10} }
}};

inline int midiForDegree (int root, int scaleIndex, int degree) noexcept
{
    const auto& scale = kScales[static_cast<std::size_t> (
        std::clamp (scaleIndex, 0, kScaleCount - 1))];
    const int zeroBased = std::clamp (degree, 1, 15) - 1;
    return std::clamp (root + 12 * (zeroBased / scale.size)
                       + scale.semitones[static_cast<std::size_t> (zeroBased % scale.size)],
                       0, 127);
}

// Quarter-note PPQ (1 PPQ = 1 quarter note). Division choice is
// an index. Both DRUM and NOTE default to a sixteenth-note step.
constexpr int kDefaultDivision = 2;
constexpr int kDivisionCount = 8;
constexpr std::array<double, kDivisionCount> kDivisionPpq {
    1.0,       // 0: 1/4    quarter note
    0.5,       // 1: 1/8    eighth note
    0.25,      // 2: 1/16   sixteenth note
    0.125,     // 3: 1/32   thirty-second note
    2.0 / 3.0, // 4: 1/4T   quarter-note triplet
    1.0 / 3.0, // 5: 1/8T   eighth-note triplet
    1.0 / 6.0, // 6: 1/16T  sixteenth-note triplet
    1.0 / 12.0 // 7: 1/32T  thirty-second-note triplet
};
constexpr double kStepPpq = 0.25; // convenient shorthand for 1/16
inline double stepPpq (int division) noexcept
{
    return kDivisionPpq[static_cast<std::size_t> (
        std::clamp (division, 0, kDivisionCount - 1))];
}

inline int wrap (std::int64_t value, int length) noexcept
{
    if (length <= 0) return 0;
    const auto rest = value % length;
    return static_cast<int> (rest < 0 ? rest + length : rest);
}

// Chord quality is a list of intervals above its root; each voicing preserves
// these pitch classes, even when individual notes move by one octave.
struct ChordQuality
{
    const char* name;
    int size;
    std::array<int, 7> intervals;
};
constexpr std::array<ChordQuality, 23> kChordQualities {{
    {"maj", 3, {0,4,7}}, {"m", 3, {0,3,7}},
    {"dim", 3, {0,3,6}}, {"aug", 3, {0,4,8}},
    {"7", 4, {0,4,7,10}}, {"maj7", 4, {0,4,7,11}},
    {"m7", 4, {0,3,7,10}}, {"m7b5", 4, {0,3,6,10}},
    {"dim7", 4, {0,3,6,9}}, {"mMaj7", 4, {0,3,7,11}},
    {"9", 5, {0,4,7,10,14}}, {"maj9", 5, {0,4,7,11,14}},
    {"m9", 5, {0,3,7,10,14}}, {"7b9", 5, {0,4,7,10,13}},
    {"7#9", 5, {0,4,7,10,15}}, {"11", 6, {0,4,7,10,14,17}},
    {"m11", 6, {0,3,7,10,14,17}}, {"13", 7, {0,4,7,10,14,17,21}},
    {"m13", 7, {0,3,7,10,14,17,21}}, {"sus2", 3, {0,2,7}},
    {"sus4", 3, {0,5,7}}, {"7sus4", 4, {0,5,7,10}},
    {"add9", 4, {0,4,7,14}}
}};
constexpr int kChordQualityCount = static_cast<int> (kChordQualities.size());
struct Chord
{
    int root = 0;       // semitone offset relative to CHORD KEY (C=0 at KEY C)
    int quality = 6;    // minor 7
    int inversion = 0;  // rotate that many lower voices one octave upward
    int octave = 0;     // relative to track's base MIDI octave
    int play = 0;        // 0 BLOCK, 1/2 STRUM, 3..10 true repeating ARP
    int spreadMs = 50;   // STRUM gesture 0 BREF .. 50 NATUREL .. 100 LONG
    int arpRate = 1;     // 1/16 default; 0 1/8, 1 1/16, 2 1/32, then triplets
    int arpLow = 0;      // extra octaves below the real voicing: -2..0
    int arpHigh = 0;     // extra octaves above the real voicing: 0..+2
    int arpGate = 75;    // fraction of each ARP subdivision (10..100 %)
    int anchor = 0;      // HOLD=0; PULSE every 8,4,2,1 arp subdivisions
    int groove = 0;      // 0 DROIT, 1 ACCENTS, 2 AERE, 3 EVOLUTIF
    int grooveIntensity = 55; // 0..100, zero is always transparent
};
// Chord.play: 0 BLOCK, 1 STRUM UP, 2 STRUM DOWN,
// 3 ARP UP, 4 DOWN, 5 UP/DOWN, 6 RANDOM, 7 DUAL,
// 8 BASS+UP, 9 BASS+RANDOM, 10 TOP+UP.
constexpr int kChordPlayCount = 11;
constexpr std::array<double, 6> kArpRatesPpq {{
    0.5, 0.25, 0.125, 1.0/3.0, 1.0/6.0, 1.0/12.0
}};
inline double strumDurationMs (int noteCount, int gesture) noexcept
{
    const double g = std::clamp(gesture, 0, 100);
    // STRUM GESTURE is deliberately NOT a uniform milliseconds-per-string
    // control: it scales one accelerating (slow-to-fast) strumming motion.
    // 4-note calibration: BREF = 23 ms,
    // NATUREL = 50 ms, LONG = 120 ms.
    // For different chord sizes, preserve the rough per-string scale.
    const double forFour = g <= 50.0 ? 23.0 + 27.0 * g / 50.0
                                       : 50.0 + 70.0 * (g - 50.0) / 50.0;
    return forFour * static_cast<double>(std::max(0,noteCount - 1)) / 3.0;
}
inline double strumOffsetFraction (int index, int count) noexcept
{
    if (count <= 1 || index <= 0) return 0.0;
    double sum = 0.0, partial = 0.0;
    for (int i=0; i<count-1; ++i)
    {
        const double weight = std::pow(0.70, i);
        sum += weight;
        if (i < index) partial += weight;
    }
    return partial / sum;
}
// ARP groove never changes the PPQ rate or chord-note order. It only shapes
// attack presence, velocity and duration; the harmonic HIT and PROB remain
// independent. EVOLUTIF cycles through four complementary 8-pulse patterns on
// successive occurrences of the same chord slot (and within longer phrases).
struct ArpGroovePulse
{
    bool attack = true;
    int velocityDelta = 0;
    int gatePercent = 75;
};
inline ArpGroovePulse arpGroovePulse (int groove, int intensity,
                                     std::uint64_t subdivision,
                                     std::uint64_t occurrence,
                                     int baseGate) noexcept
{
    const int amount = std::clamp(intensity,0,100);
    ArpGroovePulse out { true, 0, std::clamp(baseGate,10,100) };
    if (groove == 0 || amount == 0) return out;
    const int n = static_cast<int>(subdivision % 8ull);
    const int phase = groove == 3
        ? static_cast<int>((occurrence + subdivision / 8ull) % 4ull) : 0;
    const int accentIndex = (n + (groove == 3 ? phase * 2 : 0)) % 8;
    const int accents[8] = { 17, -8, 4, -12, 13, -6, 6, -10 };
    out.velocityDelta = accents[accentIndex] * amount / 100;
    const int articulation[8] = { 14, -18, 2, -12, 10, -12, 4, -16 };
    out.gatePercent = std::clamp(baseGate + articulation[accentIndex] * amount / 100,10,100);
    if (groove == 2)
    {
        out.attack = !(amount >= 40 && (n == 3 || n == 7))
                  && !(amount >= 85 && n == 1);
    }
    else if (groove == 3)
    {
        // A small, intentional space whose position changes with every
        // recurrence. At high intensity an additional space appears.
        const int rest = (phase * 2 + 3) % 8;
        out.attack = !(amount >= 45 && n == rest)
                  && !(amount >= 85 && n == (rest + 4) % 8);
    }
    return out;
}

// A suggestion is explicit (never applied on mode change). The familiar
// FREE progression remains exactly as authored until the user presses APPLY.
struct ChordSuggestion
{
    Chord chord {};
    bool valid = false;
};

// Seven-note scales retain the original exact seventh/triad matching.
// Pentatonic and blues melodies use a seven-note tonal parent for CHORD
// suggestions; this does NOT alter the melodic scale or its degrees.
// Chromatic uses the major parent as a deterministic KEY-based fallback.
inline int harmonicParentScale (int scaleIndex) noexcept
{
    if (scaleIndex == 8 || scaleIndex == 9) return 2; // minor pentatonic / blues
    return 1; // major pentatonic / chromatic
}
inline int harmonicParentDegree (int scaleIndex, int degree) noexcept
{
    const auto& source = kScales[static_cast<std::size_t>(scaleIndex)];
    const auto& parent = kScales[static_cast<std::size_t>(harmonicParentScale(scaleIndex))];
    const int pitch = source.semitones[static_cast<std::size_t>(wrap(degree,source.size))];
    // The blues b5 is an ornament; anchor it to the perfect fifth.
    if (scaleIndex == 9 && pitch == 6) return 4;
    int best = 0, distance = 13;
    for (int i=0; i<7; ++i)
    {
        const int delta = std::abs(parent.semitones[static_cast<std::size_t>(i)]-pitch);
        if (delta < distance) { distance=delta; best=i; }
    }
    return best;
}
inline ChordSuggestion diatonicSuggestion (int key, int scaleIndex, int degree) noexcept
{
    if (scaleIndex < 0 || scaleIndex >= kScaleCount) return {};
    const auto& source = kScales[static_cast<std::size_t>(scaleIndex)];
    const bool sevenNote = source.size == 7;
    const auto& scale = sevenNote ? source : kScales[static_cast<std::size_t>(harmonicParentScale(scaleIndex))];
    const int d = sevenNote ? wrap(degree,7) : harmonicParentDegree(scaleIndex,degree);
    const int base = scale.semitones[static_cast<std::size_t>(d)];
    const auto offset = [&] (int degreeOffset)
    {
        const int index = d + degreeOffset;
        return scale.semitones[static_cast<std::size_t>(index % 7)] + 12 * (index / 7) - base;
    };
    const int third = offset (2), fifth = offset (4), seventh = offset (6);
    const auto matching = [&] (int count)
    {
        for (int q=0; q<kChordQualityCount; ++q)
        {
            const auto& quality = kChordQualities[static_cast<std::size_t>(q)];
            if (quality.size != count) continue;
            if (quality.intervals[1] != third || quality.intervals[2] != fifth) continue;
            if (count == 4 && quality.intervals[3] != seventh) continue;
            return q;
        }
        return -1;
    };
    int quality = matching (4);
    if (quality < 0) quality = matching (3);
    if (quality < 0) return {};
    Chord result;
    result.root = wrap (key + base, 12);
    result.quality = quality;
    return { result, true };
}

// Fifth-degree ordering is used for seven-note scales.
inline ChordSuggestion chordHarmonySuggestion (int mode, int key, int scale,
                                                int slot) noexcept
{
    if (mode == kChordHarmonyFree) return {};
    static constexpr std::array<int,7> fifthDegrees {{1,4,0,3,6,2,5}};
    const int degree = mode == kChordHarmonyFifths
        ? fifthDegrees[static_cast<std::size_t>(wrap(slot, 7))] :
          (scale >= 0 && scale < kScaleCount ? wrap(slot,kScales[static_cast<std::size_t>(scale)].size) : wrap(slot,7));
    return diatonicSuggestion (key, scale, degree);
}

// Seven predictable tonal choices. The first uses the slot-based
// suggestion; remaining choices follow the parent scale in ascending degree.
// This is intentionally independent of the contextual HARMONIC GUIDE ranking.
struct DiatonicChoices
{
    std::array<ChordSuggestion, 7> items {};
    std::array<int, 7> degrees {};
    int count = 0;
};
inline DiatonicChoices diatonicChoices (int key, int scaleIndex, int slot) noexcept
{
    DiatonicChoices result;
    if (scaleIndex < 0 || scaleIndex >= kScaleCount) return result;
    const int parent = kScales[static_cast<std::size_t>(scaleIndex)].size == 7
        ? scaleIndex : harmonicParentScale(scaleIndex);
    const auto primary = chordHarmonySuggestion(kChordHarmonyDiatonic,key,scaleIndex,slot);
    if (primary.valid)
    {
        result.items[0] = primary;
        const auto& scale = kScales[static_cast<std::size_t>(parent)];
        for (int degree=0;degree<7;++degree)
            if (wrap(key+scale.semitones[static_cast<std::size_t>(degree)],12)==primary.chord.root)
            { result.degrees[0]=degree; break; }
        result.count=1;
    }
    for (int degree=0;degree<7;++degree)
    {
        const auto candidate=diatonicSuggestion(key,parent,degree);
        if (!candidate.valid) continue;
        bool duplicate=false;
        for (int i=0;i<result.count;++i)
            if (result.items[static_cast<std::size_t>(i)].chord.root==candidate.chord.root)
                duplicate=true;
        if (duplicate) continue;
        result.items[static_cast<std::size_t>(result.count)]=candidate;
        result.degrees[static_cast<std::size_t>(result.count)]=degree;
        ++result.count;
    }
    return result;
}

inline Chord sanitiseChord (Chord c) noexcept
{
    c.root = std::clamp (c.root, 0, 11);
    c.quality = std::clamp (c.quality, 0, kChordQualityCount - 1);
    c.inversion = std::clamp (c.inversion, 0, 6);
    // +4 is required internally for a KEY transposition crossing B -> C;
    // per-slot controls still expose the original -2..+3 range.
    c.octave = std::clamp (c.octave, -2, 4);
    c.play = std::clamp (c.play, 0, kChordPlayCount - 1);
    c.spreadMs = std::clamp (c.spreadMs, 0, 100);
    c.arpRate = std::clamp (c.arpRate, 0, 5);
    c.arpLow = std::clamp (c.arpLow, -2, 0);
    c.arpHigh = std::clamp (c.arpHigh, 0, 2);
    c.arpGate = std::clamp (c.arpGate, 10, 100);
    c.anchor = std::clamp (c.anchor, 0, 4);
    c.groove = std::clamp (c.groove, 0, 3);
    c.grooveIntensity = std::clamp (c.grooveIntensity, 0, 100);
    return c;
}
struct ChordNotes
{
    std::array<int, 7> pitches {};
    int size = 0;
};
inline ChordNotes chordPitches (int baseNote, Chord raw) noexcept
{
    const auto c = sanitiseChord (raw);
    const auto& quality = kChordQualities[static_cast<std::size_t>(c.quality)];
    const int root = (std::clamp (baseNote, 0, 127) / 12) * 12 + c.root + c.octave * 12;
    ChordNotes result;
    result.size = quality.size;
    int lowest = 128, highest = -1;
    for (int i = 0; i < quality.size; ++i)
    {
        const int octaveShift = i < (c.inversion % quality.size) ? 12 : 0;
        const int pitch = root + quality.intervals[static_cast<std::size_t>(i)] + octaveShift;
        result.pitches[static_cast<std::size_t>(i)] = pitch;
        lowest = std::min (lowest, pitch);
        highest = std::max (highest, pitch);
    }
    // Never clamp individual chord notes to 0/127: that would change their
    // pitch classes and destroy the requested harmony near MIDI boundaries.
    // Move the *entire* voicing by octaves to keep all of its notes playable.
    int shift = 0;
    while (highest + shift > 127) shift -= 12;
    while (lowest + shift < 0) shift += 12;
    for (int i = 0; i < result.size; ++i)
        result.pitches[static_cast<std::size_t>(i)] += shift;
    for (int i = 1; i < result.size; ++i)
        for (int j = i; j > 0 && result.pitches[static_cast<std::size_t>(j)]
                            < result.pitches[static_cast<std::size_t>(j - 1)]; --j)
            std::swap (result.pitches[static_cast<std::size_t>(j)], result.pitches[static_cast<std::size_t>(j - 1)]);
    return result;
}

// Production RNG: fresh draws for every actual Euclidean hit, INCLUDING when
// the host loops back to the same PPQ. No decision is derived from step or PPQ.
// A dedicated independent per-track stream handles PROB. The existing
// position-based VEL VAR / VOICE VAR behaviour is intentionally preserved.
// Test-only explicit seeds make probability regression tests reproducible.
inline std::uint64_t mix64 (std::uint64_t v) noexcept
{
    v += 0x9e3779b97f4a7c15ull;
    v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ull;
    v = (v ^ (v >> 27)) * 0x94d049bb133111ebull;
    return v ^ (v >> 31);
}
// Position-based variation stream for velocity and voicing.
inline int stepVariationPercent(std::int64_t step,int track,int stream,int voice=0) noexcept
{
    const auto value=mix64(0xA4D1E0C1DEAD2026ull
        ^ (static_cast<std::uint64_t>(step) * 0xD6E8FEB86659FD93ull)
        ^ (static_cast<std::uint64_t>(track+1) << 48)
        ^ (static_cast<std::uint64_t>(stream+1) << 32)
        ^ static_cast<std::uint64_t>(voice+1));
    return static_cast<int>(value%100ull);
}
inline std::uint64_t newRuntimeRandomSeed()
{
    std::random_device entropy;
    const auto now = static_cast<std::uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return mix64(now ^ (static_cast<std::uint64_t>(entropy()) << 32)
                     ^ static_cast<std::uint64_t>(entropy()));
}

struct Track
{
    int steps = 16;
    int hits = 4;
    int rotation = 0;
    int note = 36; // DRUM MIDI note only
    int noteKey = 0; // NOTE tonic pitch class, C=0 .. B=11
    int noteOctave = 2; // NOTE register, MIDI 60 = C4
    int chordOctave = 2; // CHORD register, separate from NOTE and DRUM
    int velocity = 100;
    int gate = 50; // percentage of a single step, 5..95
    int channel = 1;
    bool mute = false;
    int division = kDefaultDivision; // step duration, selected independently
    int mode = kModeDrum; // DRUM: fixed MIDI note; NOTE: melodic degrees
    int scale = kDefaultScale;
    int melodyLength = 8; // independently adjustable 1..16, number of played degrees
    std::array<int, kMelodyLength> degrees {{ 1, 3, 5, 3, 1, 5, 4, 2,
                                               1, 2, 3, 5, 7, 5, 3, 2 }};
    int chordLength = 4; // independently adjustable, not linked to STEPS/HITS
    std::array<Chord, kChordLength> chords {};
    int probability = 100;      // Probability of triggering the whole Euclidean event
    int velocityVariation = 0;  // +/- max MIDI velocity units; 0 disables variation
    int voiceVariation = 0;     // CHORD only: percent chance to octave-shift one voice
    int harmonyMode = kHarmonyOff;  // NOTE: OFF / match SOURCE chord tones
    int harmonySource = 3;         // 0..3 (TRACK 4 by default); silent when OFF
    int chordHarmonyMode = kChordHarmonyFree; // CHORD: FREE / DIATONIC / FIFTHS GUIDE
    int chordKey = 0;               // CHORD composing key, independent of voicing octave
    int chordScale = kDefaultScale; // CHORD scale, independent of NOTE scale

};

// Chords are stored relative to CHORD KEY.  Changing KEY transposes the
// entire progression without rewriting 16 chord parameter blocks, qualities,
// inversions or octaves. The popup presents absolute sounding root names.
inline Chord soundingChord (const Track& raw, Chord stored) noexcept
{
    const int transposedRoot = stored.root + raw.chordKey;
    // Preserve the register when a transposed root crosses B -> C.
    // E.g. Bb3 + four semitones is D4, not D3.
    stored.octave += transposedRoot / 12;
    stored.root = wrap (transposedRoot, 12);
    return stored;
}
inline int storedRootForKey (int absolutePitchClass, int key) noexcept
{
    return wrap (absolutePitchClass - key, 12);
}

inline Track sanitise (Track t) noexcept
{
    t.steps = std::clamp (t.steps, 1, 32);
    t.hits = std::clamp (t.hits, 0, t.steps);
    t.rotation = wrap (t.rotation, t.steps);
    t.note = std::clamp (t.note, 0, 127);
    t.noteKey = std::clamp (t.noteKey, 0, 11);
    t.noteOctave = std::clamp (t.noteOctave, -1, 8);
    t.chordOctave = std::clamp (t.chordOctave, -1, 8);
    t.velocity = std::clamp (t.velocity, 1, 127);
    t.gate = std::clamp (t.gate, 5, 95);
    t.channel = std::clamp (t.channel, 1, 16);
    t.division = std::clamp (t.division, 0, kDivisionCount - 1);
    t.mode = std::clamp (t.mode, kModeDrum, kModeChord);
    t.scale = std::clamp (t.scale, 0, kScaleCount - 1);
    t.melodyLength = std::clamp (t.melodyLength, 1, kMelodyLength);
    for (auto& degree : t.degrees) degree = std::clamp (degree, 1, 15);
    t.chordLength = std::clamp (t.chordLength, 1, kChordLength);
    for (auto& chord : t.chords) chord = sanitiseChord (chord);
    t.probability = std::clamp (t.probability, 0, 100);
    t.velocityVariation = std::clamp (t.velocityVariation, 0, 63);
    t.voiceVariation = std::clamp (t.voiceVariation, 0, 100);
    t.harmonyMode = std::clamp (t.harmonyMode, kHarmonyOff, kHarmonyChordPassing);
    t.harmonySource = std::clamp (t.harmonySource, 0, kTrackCount - 1);
    t.chordHarmonyMode = std::clamp (t.chordHarmonyMode, kChordHarmonyFree, kChordHarmonyFifths);
    t.chordKey = std::clamp (t.chordKey, 0, 11);
    t.chordScale = std::clamp (t.chordScale, 0, kScaleCount-1);
    return t;
}

// Each guide result is calculated on the GUI thread when the harmonic context,
// intention or colour changes. No VST parameters are changed by the guide.
// Positions inside a page: [CLASSIQUE x2, CREATIF x2, AUDACIEUX x2].
struct GuidePages
{
    std::array<ChordSuggestion, kGuidePageSize * kGuideMaxPages> items {};
    int pageCount = 0;
    ChordSuggestion at (int page, int column, int row) const noexcept
    {
        if (page < 0 || page >= pageCount || column < 0 || column >= kGuideColumns ||
            row < 0 || row >= kGuideRows) return {};
        return items[static_cast<std::size_t>(page*kGuidePageSize+column*kGuideRows+row)];
    }
};

// A single atomic word encodes the non-destructive MIDI preview. 0 is OFF.
// Only the root and quality are auditioned: original inversion, register and
// articulation stay unchanged. pack/unpack is shared by the GUI and audio code.
inline std::uint64_t packChordPreview (int track, int slot, int storedRoot, int quality) noexcept
{
    return static_cast<std::uint64_t>(std::clamp(track, 0, kTrackCount-1) + 1)
         | (static_cast<std::uint64_t>(std::clamp(slot,0,kChordLength-1)) << 4)
         | (static_cast<std::uint64_t>(std::clamp(storedRoot,0,11)) << 9)
         | (static_cast<std::uint64_t>(std::clamp(quality,0,kChordQualityCount-1)) << 13);
}
inline void applyChordPreview (std::array<Track,kTrackCount>& tracks, std::uint64_t word) noexcept
{
    const int track=static_cast<int>(word & 15)-1;
    if(track < 0 || track >= kTrackCount) return;
    const int slot=static_cast<int>((word >> 4) & 31);
    if(slot >= kChordLength) return;
    auto& chord=tracks[static_cast<std::size_t>(track)].chords[static_cast<std::size_t>(slot)];
    chord.root=static_cast<int>((word >> 9) & 15);
    chord.quality=static_cast<int>((word >> 13) & 31);
}

// The labels CLASSIQUE / CREATIF / AUDACIEUX are relative to the progression.
// Chromaticism, alterations and existing harmonic vocabulary contribute softly.
// Every one of the 23 chord qualities is considered for each of 12 roots.
inline GuidePages harmonicGuidePages (Track raw, int slot, GuideIntent intent,
                                      GuideColour colour = GuideColour::flottant)
{
    const auto cfg = sanitise (raw);
    const int index = wrap(slot,cfg.chordLength);
    const auto prev = soundingChord(cfg,cfg.chords[static_cast<std::size_t>(wrap(index-1,cfg.chordLength))]);
    const auto next = soundingChord(cfg,cfg.chords[static_cast<std::size_t>(wrap(index+1,cfg.chordLength))]);
    const auto original = soundingChord(cfg,cfg.chords[static_cast<std::size_t>(index)]);
    const bool hasNeighbours=cfg.chordLength>1;
    const auto mask = [] (Chord c) noexcept
    {
        const auto& q=kChordQualities[static_cast<std::size_t>(c.quality)];
        unsigned m=0;
        for(int n=0;n<q.size;++n) m |= 1u << wrap(c.root+q.intervals[static_cast<std::size_t>(n)],12);
        return m;
    };
    const auto common=[](unsigned a,unsigned b) noexcept
    {
        unsigned c=a&b; int result=0;
        while(c){result+=static_cast<int>(c&1u);c>>=1u;}
        return result;
    };
    const auto distance=[](unsigned a,unsigned b) noexcept
    {
        int total=0, notes=0;
        for(int pc=0;pc<12;++pc) if(a & (1u<<pc))
        {
            int best=6;
            for(int other=0;other<12;++other) if(b & (1u<<other))
            {const int diff=std::abs(pc-other); best=std::min(best,std::min(diff,12-diff));}
            total+=best; ++notes;
        }
        // Average voice-leading cost, independent of chord size.
        return notes>0 ? (total*12)/(notes) : 72;
    };
    const auto scaleMask=[&]() noexcept
    {
        unsigned m=0;
        const auto& sc=kScales[static_cast<std::size_t>(cfg.chordScale)];
        for(int i=0;i<sc.size;++i)
            m |= 1u << wrap(cfg.chordKey+sc.semitones[static_cast<std::size_t>(i)],12);
        return m;
    }();
    const unsigned pMask=mask(prev), nMask=mask(next);
    const bool priorDominant=prev.quality==4 || prev.quality==10 || prev.quality==13 ||
                             prev.quality==14 || prev.quality==17;
    struct Candidate
    {
        Chord chord {};
        int harmonic=0;
        int audacity=0;
        unsigned tones=0;
    };
    std::array<Candidate,12*kChordQualityCount> candidates {};
    std::size_t count=0;
    for(int root=0;root<12;++root)
        for(int qi=0;qi<kChordQualityCount;++qi)
        {
            if(root==original.root && qi==original.quality) continue; // ORIGINAL has its own button
            const auto& q=kChordQualities[static_cast<std::size_t>(qi)];
            Candidate c; c.chord.root=root; c.chord.quality=qi; c.tones=mask(c.chord);
            const int inside=common(c.tones,scaleMask);
            const int outside=q.size-inside;
            const int outsidePercent=(100*outside)/q.size;
            const bool suspended=qi==19 || qi==20 || qi==21;
            const bool diminished=qi==2 || qi==7 || qi==8;
            const bool augmented=qi==3;
            const bool dominant=qi==4 || qi==10 || qi==13 || qi==14 || qi==17;
            const bool altered=qi==3 || qi==7 || qi==8 || qi==9 || qi==13 || qi==14;
            const int stepFrom=wrap(root-prev.root,12);
            const int stepTo=wrap(next.root-root,12);
            const int sharedPrev=common(pMask,c.tones), sharedNext=common(c.tones,nMask);
            const int stepCost=(distance(pMask,c.tones)+distance(c.tones,nMask))/2;
            int affinity=0;
            switch(colour)
            {
                case GuideColour::epure:
                    affinity=(q.size<=3 ? 49 : q.size==4 ? 16 : -12)
                             + (suspended ? 12 : 0) + (qi==22 ? 22 : 0); break;
                case GuideColour::enveloppant:
                    affinity=(q.size==4 ? 38 : q.size==5 ? 47 : q.size>=6 ? 39 : 7)
                             + ((qi==5 || qi==6 || qi==11 || qi==12) ? 24 : 0); break;
                case GuideColour::flottant:
                    affinity=(suspended ? 64 : 0) + (qi==22 ? 30 : 0)
                             + ((qi==16 || qi==19 || qi==20) ? 22 : 0)
                             + (qi==5 || qi==11 ? 14 : 0); break;
                case GuideColour::trouble:
                    affinity=(altered ? 43 : 0) + (diminished || augmented ? 29 : 0)
                             + (qi==9 || qi==13 || qi==14 ? 30 : 0); break;
            }
            const int scaleFit=33 - outsidePercent/3;
            int score=0;
            switch(intent)
            {
                case GuideIntent::colour:
                    // Character first. KEY/scale are hints, not a presumed tonic.
                    score=affinity*2 + scaleFit/2;
                    if(root==original.root) score+=24; // allow changing quality on the same root
                    if(root==cfg.chordKey) score+=6; // deliberately weak tonal preference
                    if(hasNeighbours) score+=(sharedPrev+sharedNext)*3-stepCost/3;
                    break;
                case GuideIntent::tension:
                    // A genuine target: applied or substitute dominant to NEXT.
                    score=(dominant ? 41 : diminished ? 34 : augmented ? 28 : 9);
                    if(hasNeighbours && stepTo==5 && dominant) score+=105;
                    if(hasNeighbours && stepTo==11 && dominant) score+=87; // tritone substitute
                    if(hasNeighbours && stepTo==1 && diminished) score+=77;
                    if(hasNeighbours && stepTo==5 && qi==20) score+=43; // suspended V
                    if(hasNeighbours && (stepFrom==5 || stepFrom==7)) score+=15;
                    score+=std::min(3,outside)*9 + (altered ? 13 : 0);
                    score+=affinity/5;
                    break;
                case GuideIntent::resolution:
                    // Responsive to PREVIOUS chord, not forced to the global KEY.
                    score=scaleFit + (diminished ? -42 : augmented ? -40 : dominant ? -23 : 33);
                    if(hasNeighbours && stepFrom==5 && priorDominant) score+=106;
                    if(hasNeighbours && stepFrom==1 && prev.quality==8) score+=72;
                    if(hasNeighbours && stepFrom==7 && priorDominant) score+=34;
                    if(hasNeighbours) score+=sharedPrev*7 - distance(pMask,c.tones)/3;
                    if(qi==0 || qi==1 || qi==5 || qi==6 || qi==11 || qi==12) score+=27;
                    if(altered) score-=27; // a landing should normally ease friction
                    if(root==cfg.chordKey) score+=9; // key is not automatically the destination
                    score-=outsidePercent/3;
                    break;
                case GuideIntent::transition:
                    score=(sharedPrev+sharedNext)*18-stepCost*2;
                    score+=scaleFit;
                    if(q.size>5) score-=12; // no automatic bias for dense overlap
                    score+=affinity/7;
                    break;
                case GuideIntent::surprise:
                    // Surprise must retain a connection to the sequence.
                    score=(outsidePercent>=20 && outsidePercent<=60 ? 52 : outsidePercent>60 ? 20 : 6);
                    if(hasNeighbours && (stepFrom==1 || stepFrom==11 || stepFrom==6 || stepFrom==4 || stepFrom==8)) score+=30;
                    score+=(sharedPrev+sharedNext)*9-stepCost/2;
                    if(altered || suspended) score+=22;
                    if(root==cfg.chordKey) score-=10;
                    score+=affinity/9;
                    break;
            }
            // Learn from the whole authored cycle, not just the adjacent chords.
            // Encourage variation but avoid assuming the first chord is tonic.
            int sameRoot=0, sameQuality=0;
            for(int n=0;n<cfg.chordLength;++n) if(n!=index)
            {
                const auto other=soundingChord(cfg,cfg.chords[static_cast<std::size_t>(n)]);
                if(root==other.root) ++sameRoot;
                if(qi==other.quality) ++sameQuality;
            }
            score-=std::min(sameRoot,3)*9;
            score-=std::min(sameQuality,3)*4;
            if(intent==GuideIntent::colour) score+=affinity;
            // Audacity is relative to the current scale and progression.
            c.audacity=outsidePercent/3 + (altered?24:0) + (diminished?14:0)
                       + (augmented?12:0) + (q.size>=6?17:q.size==5?9:0)
                       + (hasNeighbours ? std::min(33,stepCost/2) : 0)
                       + (hasNeighbours && root!=prev.root && root!=next.root ? 7 : 0)
                       - (suspended && outside==0 ? 8 : 0);
            c.harmonic=score;
            candidates[count++]=c;
        }
    // Each column is its own *relative* ranking of the same global catalogue.
    // An agreement between categories may produce the same chord in different
    // scoring lists, but the actual displayed proposals are unique.
    std::array<std::array<Candidate,8>,kGuideColumns> selected {};
    std::array<std::array<int,8>,kGuideColumns> selectedScores {};
    std::array<int,kGuideColumns> counts {};
    std::array<std::array<bool,kChordQualityCount>,12> taken {};
    std::array<int,12> rootUse {};
    std::array<int,kChordQualityCount> qualityUse {};
    const auto roleScore=[] (const Candidate& c,int role) noexcept
    {
        if(role==0) return c.harmonic - c.audacity*2;
        if(role==1) return c.harmonic - std::abs(c.audacity-52)*2;
        return c.harmonic + std::min(c.audacity,110) - std::abs(c.audacity-87);
    };
    // Round-robin preserves the balance: two per column on each page.
    for(int row=0;row<8;++row)
        for(int role=0;role<kGuideColumns;++role)
        {
            int choice=-1, best=std::numeric_limits<int>::min();
            for(std::size_t i=0;i<count;++i)
            {
                const auto& c=candidates[i];
                const int root=c.chord.root, q=c.chord.quality;
                if(taken[static_cast<std::size_t>(root)][static_cast<std::size_t>(q)]) continue;
                int points=roleScore(c,role)-rootUse[static_cast<std::size_t>(root)]*20
                                        -qualityUse[static_cast<std::size_t>(q)]*16;
                // Prevent five nearly identical alternatives within one page.
                if(row%2==1 && selected[static_cast<std::size_t>(role)][static_cast<std::size_t>(row-1)].chord.root==root)
                    points-=30;
                // Within ONE six-chord page, repeated qualities are less useful
                // than a genuinely different harmonic structure. Soft penalty only.
                int sameQualityInPage=0, sameRootInPage=0;
                const int pageStart=(row/2)*2;
                for(int otherRole=0;otherRole<kGuideColumns;++otherRole)
                    for(int otherRow=pageStart;otherRow<=row && otherRow<8;++otherRow)
                    {
                        if(otherRow==row && otherRole>=role) continue;
                        const auto& prior=selected[static_cast<std::size_t>(otherRole)]
                                                  [static_cast<std::size_t>(otherRow)];
                        if(prior.chord.quality==q) ++sameQualityInPage;
                        if(prior.chord.root==root) ++sameRootInPage;
                    }
                points-=sameQualityInPage*100 + sameRootInPage*33;
                if(points>best){best=points;choice=static_cast<int>(i);}
            }
            if(choice<0) continue;
            const auto c=candidates[static_cast<std::size_t>(choice)];
            selected[static_cast<std::size_t>(role)][static_cast<std::size_t>(row)]=c;
            selectedScores[static_cast<std::size_t>(role)][static_cast<std::size_t>(row)]=best;
            ++counts[static_cast<std::size_t>(role)];
            taken[static_cast<std::size_t>(c.chord.root)][static_cast<std::size_t>(c.chord.quality)]=true;
            ++rootUse[static_cast<std::size_t>(c.chord.root)];
            ++qualityUse[static_cast<std::size_t>(c.chord.quality)];
        }
    GuidePages result;
    // Variable 2..4 pages according to the relevance of the later candidates.
    // All six must be available on a page. No empty placeholders.
    int pages=std::min({kGuideMaxPages, counts[0]/2, counts[1]/2, counts[2]/2});
    while(pages>2)
    {
        bool weak=false;
        for(int role=0;role<kGuideColumns;++role)
            if(selectedScores[static_cast<std::size_t>(role)][static_cast<std::size_t>((pages-1)*2)] <
               selectedScores[static_cast<std::size_t>(role)][0]-75) weak=true;
        if(!weak) break;
        --pages;
    }
    result.pageCount=pages;
    for(int page=0;page<pages;++page)
        for(int role=0;role<kGuideColumns;++role)
            for(int row=0;row<kGuideRows;++row)
                result.items[static_cast<std::size_t>(page*kGuidePageSize+role*kGuideRows+row)] =
                    {selected[static_cast<std::size_t>(role)][static_cast<std::size_t>(page*2+row)].chord,true};
    return result;
}

// Returns up to four distinct harmonic suggestions.
inline std::array<ChordSuggestion,4> harmonicGuide (Track raw,int slot,GuideIntent intent)
{
    const auto pages=harmonicGuidePages(raw,slot,intent);
    std::array<ChordSuggestion,4> result{};
    std::array<bool,12> used{};
    int n=0;
    for(int page=0;page<pages.pageCount && n<4;++page)
        for(int col=0;col<kGuideColumns && n<4;++col)
            for(int row=0;row<kGuideRows && n<4;++row)
            {
                const auto s=pages.at(page,col,row);
                if(!s.valid || used[static_cast<std::size_t>(s.chord.root)]) continue;
                result[static_cast<std::size_t>(n++)]=s;
                used[static_cast<std::size_t>(s.chord.root)]=true;
            }
    return result;
}

inline bool isHit (std::int64_t globalStep, Track raw) noexcept
{
    const auto t = sanitise (raw);
    if (t.hits == 0) return false;
    if (t.hits == t.steps) return true;
    const int index = wrap (globalStep - t.rotation, t.steps);
    // Bucket test: exactly 'hits' events, distributed as evenly as possible.
    return (index * t.hits) % t.steps < t.hits;
}

// This pure positional ordinal remains useful for timeline seeks and for
// theoretical (non-playing) analysis. During transport playback the Engine
// maintains a separate advancing ordinal across host loop returns.
inline std::int64_t hitOrdinal (std::int64_t globalStep, Track raw) noexcept
{
    const auto t = sanitise (raw);
    if (globalStep < 0 || t.hits == 0) return 0;
    const auto fullCycles = globalStep / t.steps;
    const auto within = wrap (globalStep, t.steps);
    std::int64_t count = fullCycles * static_cast<std::int64_t> (t.hits);
    for (int i = 0; i < within; ++i)
        if (isHit (i, t)) ++count;
    return count;
}

inline int noteRootMidi (const Track& t) noexcept
{
    return 12 * (t.noteOctave + 1) + t.noteKey;
}

inline int chordBaseMidi (const Track& t) noexcept
{
    return 12 * (t.chordOctave + 1);
}

inline int outputNote (std::int64_t globalStep, Track raw) noexcept
{
    const auto t = sanitise (raw);
    if (t.mode == kModeDrum) return t.note;
    const auto degreeIndex = wrap (hitOrdinal (globalStep, t), t.melodyLength);
    return midiForDegree (noteRootMidi (t), t.scale,
                          t.degrees[static_cast<std::size_t> (degreeIndex)]);
}

// Keep the original melodic note as the register reference and move it to
// the nearest pitch belonging to the active chord quality. The chord's
// inversion/voicing does NOT change the harmonic pitch-class set.
inline int nearestChordTone (int note, Chord raw) noexcept
{
    const auto chord = sanitiseChord (raw);
    const auto& quality = kChordQualities[static_cast<std::size_t>(chord.quality)];
    const int target = std::clamp (note, 0, 127);
    int best = target;
    int bestDistance = 128;
    for (int pitch = 0; pitch <= 127; ++pitch)
    {
        bool isTone = false;
        for (int i = 0; i < quality.size; ++i)
            if (pitch % 12 == (chord.root + quality.intervals[static_cast<std::size_t>(i)]) % 12)
            {
                isTone = true;
                break;
            }
        if (!isTone) continue;
        const int distance = std::abs (pitch - target);
        if (distance < bestDistance || (distance == bestDistance && pitch < best))
        {
            bestDistance = distance;
            best = pitch;
        }
    }
    return best;
}

// Keep an authored passing note only if its immediate melodic neighbours are
// chord tones and the line moves monotonically by one or two semitones on
// either side. Otherwise use the same nearest-tone mapping as TONES.
// This works from the saved melody (never from previously emitted notes),
// so seeks, PROB omissions and the audio block size cannot alter the result.
inline int harmonyPitchForSlot (int original, Track raw, int melodySlot,
                                Chord activeChord) noexcept
{
    const auto cfg = sanitise (raw);
    if (cfg.harmonyMode == kHarmonyOff) return original;
    const int anchor = nearestChordTone (original, activeChord);
    if (cfg.harmonyMode != kHarmonyChordPassing || anchor == original)
        return anchor;
    if (cfg.melodyLength < 3) return anchor;

    const int index = wrap (melodySlot, cfg.melodyLength);
    const auto noteAt = [&] (int slot) noexcept
    {
        return midiForDegree (noteRootMidi (cfg), cfg.scale,
                    cfg.degrees[static_cast<std::size_t>(wrap (slot, cfg.melodyLength))]);
    };
    const int prev = noteAt (index - 1), next = noteAt (index + 1);
    const bool stepwiseUp = prev < original && original < next &&
                            original - prev <= 2 && next - original <= 2;
    const bool stepwiseDown = prev > original && original > next &&
                              prev - original <= 2 && original - next <= 2;
    if ((stepwiseUp || stepwiseDown) &&
        nearestChordTone (prev, activeChord) == prev &&
        nearestChordTone (next, activeChord) == next)
        return original;
    return anchor;
}

// A PASSING note is a melodic ornament, not a new harmonic anchor.  The
// interval-only check above is deliberately unchanged for pure slot previews;
// live MIDI additionally evaluates *when* the note will actually sound.
// NOTE/CHORD sequences still advance on theoretical HITS, regardless of PROB.
// These tests only read the Euclidean grids, and never consume random state.
inline bool chordHitBetween (double afterPpq, double throughPpq,
                             Track rawSource) noexcept
{
    const auto source = sanitise(rawSource);
    if (source.mode != kModeChord || source.hits == 0 ||
        !(throughPpq > afterPpq)) return false;
    const double period = stepPpq(source.division);
    const auto first = std::max<std::int64_t>(0,
        static_cast<std::int64_t>(std::floor(afterPpq / period + 1.0e-8)) + 1);
    const auto last = static_cast<std::int64_t>(
        std::floor(throughPpq / period + 1.0e-8));
    if (last < first) return false;
    // hitOrdinal counts all hits STRICTLY preceding a step.  Thus this
    // difference tests a whole interval efficiently without scanning steps.
    return hitOrdinal(last + 1, source) != hitOrdinal(first, source);
}

// For PASSING, only keep a non-chord tone if the audible NOTE event is a
// relatively brief, weak-position connection between two NOTE hits contained
// in the same theoretical CHORD phrase.  In particular, strong beats at
// integer multiples of two quarter notes (beats 1 and 3 in 4/4) are anchored
// to chord tones. The 4/4 accent heuristic is intentionally conservative;
// it is not a ban on chromatic lines, and OFF always preserves authored notes.
// PREVIEW: harmonyPitchForSlot() above remains a purely harmonic (no-time)
// lookup; this function is the authoritative scheduled-MIDI decision.
inline int harmonyPitchForEvent (int original, Track rawNote, int melodySlot,
                                 Chord chord, double eventPpq,
                                 Track rawSource) noexcept
{
    const auto note = sanitise(rawNote);
    const int melodic = harmonyPitchForSlot(original, note, melodySlot, chord);
    if (note.harmonyMode != kHarmonyChordPassing || melodic != original)
        return melodic; // OFF/TONES, already a chord tone, or no valid passing
    const int chordTone = nearestChordTone(original, chord);
    if (chordTone == original) return original;
    if (!std::isfinite(eventPpq) || eventPpq < 0.0) return chordTone;

    // Strong metric positions and a new CHORD hit are harmonically important.
    if (std::abs(eventPpq / 2.0 - std::round(eventPpq / 2.0)) < 1.0e-7)
        return chordTone;
    if (chordHitBetween(eventPpq - 1.0e-7, eventPpq, rawSource))
        return chordTone;

    // The original NOTE's note-on is on the Euclidean grid.  Find its nearest
    // theoretical neighbouring HITS; omitted notes still count as neighbours.
    const double notePeriod = stepPpq(note.division);
    const auto realStep = eventPpq / notePeriod;
    const auto step = static_cast<std::int64_t>(std::llround(realStep));
    if (std::abs(realStep - static_cast<double>(step)) > 1.0e-6 ||
        !isHit(step, note)) return chordTone;
    std::int64_t prev = -1, next = -1;
    for (int n=1; n<=note.steps && (prev<0 || next<0); ++n)
    {
        if (prev<0 && step>=n && isHit(step-n,note)) prev=step-n;
        if (next<0 && isHit(step+n,note)) next=step+n;
    }
    if (prev<0 || next<0) return chordTone;
    const double previousPpq = static_cast<double>(prev)*notePeriod;
    const double followingPpq = static_cast<double>(next)*notePeriod;
    const double noteGatePpq = notePeriod*static_cast<double>(note.gate)/100.0;
    // A long, isolated or legato dissonance loses its passing-note role.
    if (followingPpq-eventPpq > 1.0+1.0e-8 ||
        noteGatePpq > 0.5+1.0e-8 ||
        eventPpq+noteGatePpq >= followingPpq-1.0e-8)
        return chordTone;
    // A neighbour belonging to a different theoretical chord cannot be used
    // to justify a passing note, including when that chord is muted by PROB.
    if (chordHitBetween(previousPpq, followingPpq, rawSource))
        return chordTone;
    return original;
}

// Returns the theoretical chord at an absolute musical position, ignoring
// MUTE and PROB. An omitted chord must never shift the NOTE progression.
// The source division and CHORD LENGTH may differ from NOTE's entirely.
inline int theoreticalChordIndex (double ppq, Track raw) noexcept
{
    const auto chordTrack = sanitise (raw);
    if (chordTrack.mode != kModeChord || chordTrack.hits == 0 ||
        !std::isfinite(ppq) || ppq < 0.0)
        return -1;
    const double divisionPpq = stepPpq (chordTrack.division);
    const auto step = static_cast<std::int64_t>(std::floor(ppq / divisionPpq + 1.0e-9));
    // A non-empty 32-step Euclidean cycle always contains at least one hit.
    for (int back = 0; back < chordTrack.steps && step - back >= 0; ++back)
    {
        const auto candidate = step - back;
        if (isHit(candidate, chordTrack))
            return wrap(hitOrdinal(candidate, chordTrack), chordTrack.chordLength);
    }
    return -1; // Before the source's very first hit
}

inline int harmonisedNote (int original, double ppq, Track noteTrack,
                           const std::array<Track,kTrackCount>& allTracks) noexcept
{
    const auto cfg = sanitise(noteTrack);
    if (cfg.mode != kModeNote || cfg.harmonyMode == kHarmonyOff)
        return original;
    const auto source = sanitise(allTracks[static_cast<std::size_t>(cfg.harmonySource)]);
    const int chordIndex = theoreticalChordIndex(ppq, source);
    if (chordIndex < 0) return original; // Invalid/non-CHORD/empty source: safe FREE fallback
    const auto noteStep = static_cast<std::int64_t>(
        std::floor(ppq / stepPpq(cfg.division) + 1.0e-9));
    const int melodySlot = wrap(hitOrdinal(noteStep, cfg), cfg.melodyLength);
    return harmonyPitchForEvent(original, cfg, melodySlot,
                               soundingChord(source, source.chords[static_cast<std::size_t>(chordIndex)]),
                               ppq, source);
}

// Host cycle information is optional. When available, it distinguishes a
// genuine repeat boundary from a manual seek while playback is running.
struct TransportLoop
{
    bool enabled = false;
    double startPpq = 0.0;
    double endPpq = 0.0; // If <= startPpq, host did not supply cycle points.
};

struct MidiEvent
{
    enum class Type { noteOn, noteOff };
    Type type {};
    int sampleOffset = 0;
    int channel = 1;
    int note = 36;
    int velocity = 0;
    int trackIndex = 0;
};

class Engine
{
public:
    Engine() : Engine(newRuntimeRandomSeed()) {}
    // Explicit seed is for offline unit testing, not for regular plugin playback.
    explicit Engine(std::uint64_t seed) noexcept
    {
        for (int track=0; track<kTrackCount; ++track)
        {
            randomState[static_cast<std::size_t>(track)] =
                mix64(seed ^ (0x9e3779b97f4a7c15ull * static_cast<std::uint64_t>(track+1)));
            arpRandomState[static_cast<std::size_t>(track)] =
                mix64(seed ^ (0xbf58476d1ce4e5b9ull * static_cast<std::uint64_t>(track+1)));
        }
    }
    int lastTheoreticalChordSlot(int track) const noexcept
    {
        return track>=0 && track<kTrackCount
            ? currentTheoreticalChordSlots[static_cast<std::size_t>(track)] : -1;
    }
    void reset() noexcept
    {
        clearScheduled();
        expectedNextPpq = 0.0;
        haveExpected = false;
        wasPlaying = false;
        haveSequenceOrdinal.fill(false);
        currentTheoreticalChordSlots.fill(-1);
        for (auto& a : arpStates) a.active=false;
    }

    template<typename Callback>
    void process (double startPpq, double bpm, int numSamples, double sampleRate,
                  bool playing, const std::array<Track, kTrackCount>& tracks,
                  Callback&& send, TransportLoop loop = {})
    {
        auto flushAll = [&] (int offset)
        {
            for (int t = 0; t < kTrackCount; ++t)
            {
                for (auto& voice : scheduled[static_cast<std::size_t>(t)])
                {
                    if (voice.state == 2)
                        send (MidiEvent { MidiEvent::Type::noteOff, offset,
                                          voice.channel, voice.note, 0, t });
                    voice.state = 0;
                }
            }
        };
        if (! playing || numSamples <= 0 || ! std::isfinite (startPpq)
            || ! std::isfinite (bpm) || bpm <= 0.0
            || ! std::isfinite (sampleRate) || sampleRate <= 0.0)
        {
            flushAll (0);
            haveExpected = false;
            wasPlaying = false;
            haveSequenceOrdinal.fill(false);
            currentTheoreticalChordSlots.fill(-1);
            for (auto& a : arpStates) a.active=false;
            return;
        }
        const double ppqPerSample = bpm / (60.0 * sampleRate);
        const double endPpq = startPpq + ppqPerSample * numSamples;
        const double jumpTolerance = std::max (2.5 * ppqPerSample, 1.0e-7);
        const bool transportJump = haveExpected
            && std::abs(startPpq - expectedNextPpq) > jumpTolerance;
        // A loop is a backwards transport jump near the host's cycle markers.
        // Do not mistake an arbitrary backward seek for a repeat if markers are provided.
        bool loopReturn = false;
        if (wasPlaying && transportJump && loop.enabled
            && startPpq < expectedNextPpq - jumpTolerance)
        {
            if (std::isfinite(loop.startPpq) && std::isfinite(loop.endPpq)
                && loop.endPpq > loop.startPpq)
            {
                const double boundaryTolerance = std::min(0.20, std::max(
                    0.03, 4.0 * ppqPerSample * numSamples));
                loopReturn = std::abs(expectedNextPpq - loop.endPpq) <= boundaryTolerance
                    && std::abs(startPpq - loop.startPpq) <= boundaryTolerance;
            }
            else
            {
                // Fallback if the host reports looping but no cycle points.
                loopReturn = true;
            }
        }
        if (!wasPlaying || transportJump)
        {
            for (auto& a : arpStates) a.active=false;
            flushAll (0);
        } // Keep loop-boundary MIDI note-offs safe.
        if (!wasPlaying || (transportJump && !loopReturn))
        {
            haveSequenceOrdinal.fill(false); // Stop/seek reanchors to host PPQ.
            currentTheoreticalChordSlots.fill(-1);
        }
        wasPlaying = true;
        haveExpected = true;
        expectedNextPpq = endPpq;

        // Calculate all four progression offsets before processing any track.
        // A NOTE may follow a CHORD track later in the array; both must see
        // the same transport iteration without depending on iteration order.
        std::array<Track,kTrackCount> currentTracks {};
        std::array<std::int64_t,kTrackCount> ordinalOffset {};
        for (int t = 0; t < kTrackCount; ++t)
        {
            const auto index = static_cast<std::size_t>(t);
            const auto cfg = sanitise(tracks[index]);
            currentTracks[index] = cfg;
            const auto division = stepPpq(cfg.division);
            const auto first = std::max<std::int64_t>(0,
                static_cast<std::int64_t>(std::ceil((startPpq - 1.0e-9) / division)));
            const auto expectedOrdinal = hitOrdinal(first, cfg);
            const bool changed = cfg.steps != lastSequenceSteps[index]
                || cfg.hits != lastSequenceHits[index]
                || cfg.rotation != lastSequenceRotation[index]
                || cfg.division != lastSequenceDivision[index];
            if (!haveSequenceOrdinal[index] || changed)
            {
                nextSequenceOrdinal[index] = expectedOrdinal;
                haveSequenceOrdinal[index] = true;
            }
            ordinalOffset[index] = nextSequenceOrdinal[index] - expectedOrdinal;
            lastSequenceSteps[index] = cfg.steps;
            lastSequenceHits[index] = cfg.hits;
            lastSequenceRotation[index] = cfg.rotation;
            lastSequenceDivision[index] = cfg.division;
        }

        auto offsetOf = [&] (double eventPpq)
        {
            return std::clamp (static_cast<int> (std::llround ((eventPpq - startPpq) / ppqPerSample)),
                               0, numSamples - 1);
        };
        for (int t = 0; t < kTrackCount; ++t)
        {
            const auto cfg = currentTracks[static_cast<std::size_t>(t)];
            auto& voices = scheduled[static_cast<std::size_t>(t)];
            auto& arp = arpStates[static_cast<std::size_t>(t)];
            if (lastMode[static_cast<std::size_t>(t)] != -1 &&
                (cfg.mode != lastMode[static_cast<std::size_t>(t)] ||
                 cfg.mute != lastMute[static_cast<std::size_t>(t)] ||
                 cfg.channel != lastChannel[static_cast<std::size_t>(t)] ||
                 cfg.division != lastDivision[static_cast<std::size_t>(t)] ||
                 cfg.note != lastDrumNote[static_cast<std::size_t>(t)] ||
                 cfg.noteKey != lastNoteKey[static_cast<std::size_t>(t)] ||
                 cfg.noteOctave != lastNoteOctave[static_cast<std::size_t>(t)] ||
                 cfg.chordOctave != lastChordOctave[static_cast<std::size_t>(t)] ||
                 cfg.scale != lastScale[static_cast<std::size_t>(t)] ||
                 cfg.melodyLength != lastMelodyLength[static_cast<std::size_t>(t)] ||
                 cfg.chordLength != lastChordLength[static_cast<std::size_t>(t)] ||
                 cfg.harmonyMode != lastHarmonyMode[static_cast<std::size_t>(t)] ||
                 cfg.harmonySource != lastHarmonySource[static_cast<std::size_t>(t)]))
            {
                for (auto& v : voices)
                {
                    if (v.state == 2)
                        send (MidiEvent { MidiEvent::Type::noteOff, 0, v.channel, v.note, 0, t });
                    v.state = 0;
                }
                arp.active = false;
            }
            lastMode[static_cast<std::size_t>(t)] = cfg.mode;
            lastMute[static_cast<std::size_t>(t)] = cfg.mute;
            lastChannel[static_cast<std::size_t>(t)] = cfg.channel;
            lastDivision[static_cast<std::size_t>(t)] = cfg.division;
            lastDrumNote[static_cast<std::size_t>(t)] = cfg.note;
            lastNoteKey[static_cast<std::size_t>(t)] = cfg.noteKey;
            lastNoteOctave[static_cast<std::size_t>(t)] = cfg.noteOctave;
            lastChordOctave[static_cast<std::size_t>(t)] = cfg.chordOctave;
            lastScale[static_cast<std::size_t>(t)] = cfg.scale;
            lastMelodyLength[static_cast<std::size_t>(t)] = cfg.melodyLength;
            lastChordLength[static_cast<std::size_t>(t)] = cfg.chordLength;
            lastHarmonyMode[static_cast<std::size_t>(t)] = cfg.harmonyMode;
            lastHarmonySource[static_cast<std::size_t>(t)] = cfg.harmonySource;

            const double duration = stepPpq (cfg.division);
            const auto firstStep = static_cast<std::int64_t> (
                std::ceil ((startPpq - 1.0e-9) / duration));
            const auto lastStep = static_cast<std::int64_t> (
                std::ceil ((endPpq - 1.0e-9) / duration)) - 1;

            auto schedule = [&] (int note, int velocity, double onPpq, double offPpq)
            {
                for (auto& v : voices)
                    if (v.state == 0)
                    {
                        v = { 1, cfg.channel, note, velocity, onPpq, offPpq };
                        return;
                    }
            };
            // Generate only the portion of a running ARP needed in this block.
            // Notes between HITs persist across processBlock callbacks; one HIT
            // (audible or not) ends the phrase. RATE is host PPQ, not hit spacing.
            auto generateArpUntil = [&] (double limit)
            {
                int guard = 0;
                while (arp.active && arp.nextPpq < limit - 1.0e-9 && guard++ < 2048)
                {
                    const int count = arp.noteCount;
                    if (count < 1) { arp.active = false; break; }
                    const auto i = arp.index;
                    int first = 0, second = -1;
                    if (arp.play == 3 || arp.play == 8 || arp.play == 10) first = static_cast<int>(i % count);
                    else if (arp.play == 4) first = count - 1 - static_cast<int>(i % count);
                    else if (arp.play == 5)
                    {
                        const int period = std::max(1, 2 * count - 2);
                        const int p = static_cast<int>(i % period);
                        first = p < count ? p : period - p;
                    }
                    else if (arp.play == 6 || arp.play == 9)
                    {
                        first = static_cast<int>(nextArpRandom(t) % static_cast<std::uint64_t>(count));
                        if (count > 1 && first == arp.lastRandom) first = (first+1) % count;
                        arp.lastRandom = first;
                    }
                    else if (arp.play == 7)
                    {
                        first = static_cast<int>(i % count);
                        second = (first + 1) % count;
                    }
                    const auto groovePulse = arpGroovePulse(arp.groove,
                        arp.grooveIntensity,i,arp.occurrence,arp.gate);
                    const double off = arp.nextPpq + arp.ratePpq * groovePulse.gatePercent / 100.0;
                    if (groovePulse.attack)
                    {
                        const int vel=std::clamp(arp.velocity+groovePulse.velocityDelta,1,127);
                        schedule(arp.notes[static_cast<std::size_t>(first)],vel,arp.nextPpq,off);
                        if (second >= 0 && second != first)
                            schedule(arp.notes[static_cast<std::size_t>(second)],
                                     std::max(1,vel-3),arp.nextPpq,off);
                    }
                    if (arp.play >= 8)
                    {
                        const int every = arp.anchor == 0 ? 0 : (1 << (4 - arp.anchor));
                        if (i == 0 || (every > 0 && i % every == 0))
                        {
                            // HOLD sustains to the next theoretical hit; PULSE
                            // releases before its next programmed retrigger.
                            const double anchorOff = every == 0 ? arp.nextHitPpq
                                : std::min(arp.nextHitPpq,
                                           arp.nextPpq + arp.ratePpq * every * 0.90);
                            schedule(arp.anchorNote,arp.velocity,arp.nextPpq,anchorOff);
                        }
                    }
                    arp.nextPpq += arp.ratePpq;
                    ++arp.index;
                }
            };
            auto endChordPhrase = [&] (double at)
            {
                arp.active=false;
                // Cut pending strum or arp attacks and send NOTE OFF at the
                // theoretical harmony boundary, even if PROB silences it.
                for (auto& v : voices)
                {
                    if (v.state == 1 && v.onPpq >= at - 1.0e-9)
                        v.state = 0;
                    else if (v.state != 0 && v.offPpq > at)
                        v.offPpq = at;
                }
            };
            auto beginArp = [&] (const Chord& chord, const ChordNotes& chordNotes,
                                 int velocity, double at, std::int64_t step,
                                 std::int64_t ordinal)
            {
                arp = {};
                arp.active=true;
                arp.play=chord.play;
                arp.ratePpq=kArpRatesPpq[static_cast<std::size_t>(chord.arpRate)];
                arp.nextPpq=at;
                arp.gate=chord.arpGate;
                arp.velocity=velocity;
                arp.anchor=chord.anchor;
                arp.groove=chord.groove;
                arp.grooveIntensity=chord.grooveIntensity;
                arp.occurrence=static_cast<std::uint64_t>(std::max<std::int64_t>(0, ordinal / cfg.chordLength));
                // Determine the next theoretical HIT independently of PROB.
                arp.nextHitPpq=at+duration*cfg.steps;
                for (int ahead=1; ahead<=cfg.steps; ++ahead)
                    if (isHit(step+ahead,cfg))
                    { arp.nextHitPpq=static_cast<double>(step+ahead)*duration; break; }
                std::array<int, 35> expanded{};
                int size=0;
                for (int oct=chord.arpLow; oct<=chord.arpHigh; ++oct)
                    for (int n=0; n<chordNotes.size; ++n)
                    {
                        const int note=chordNotes.pitches[static_cast<std::size_t>(n)] + 12*oct;
                        if (note>=0 && note<=127) expanded[static_cast<std::size_t>(size++)]=note;
                    }
                std::sort(expanded.begin(),expanded.begin()+size);
                // Remove duplicate MIDI notes (possible when upper extensions
                // overlap octave-expanded chord voices).
                size=static_cast<int>(std::unique(expanded.begin(),expanded.begin()+size)-expanded.begin());
                if (size==0) { arp.active=false; return; }
                arp.anchorNote=chord.play==10 ? expanded[static_cast<std::size_t>(size-1)] : expanded[0];
                for (int n=0;n<size;++n)
                {
                    if (chord.play>=8 && expanded[static_cast<std::size_t>(n)]==arp.anchorNote) continue;
                    arp.notes[static_cast<std::size_t>(arp.noteCount++)]=expanded[static_cast<std::size_t>(n)];
                }
                // Single-note chords remain playable even in anchor modes.
                if (arp.noteCount==0) arp.notes[static_cast<std::size_t>(arp.noteCount++)]=arp.anchorNote;
            };
            for (auto step = std::max<std::int64_t> (0, firstStep); step <= lastStep; ++step)
            {
                const double tickPpq = static_cast<double>(step) * duration;
                if (tickPpq < startPpq - 1.0e-9 || tickPpq >= endPpq - 1.0e-9)
                    continue;
                if (!isHit(step, cfg)) continue;
                if (cfg.mode==kModeChord)
                {
                    generateArpUntil(tickPpq);
                    endChordPhrase(tickPpq);
                }
                // Advance on EVERY theoretical Euclidean hit, regardless of
                // MUTE or a failed PROB draw. Never derive this live index from
                // a repeating host PPQ: it must continue across the host loops.
                const auto ordinal = nextSequenceOrdinal[static_cast<std::size_t>(t)]++;
                if (cfg.mode==kModeChord)
                    currentTheoreticalChordSlots[static_cast<std::size_t>(t)] =
                        wrap(ordinal,cfg.chordLength);
                if (cfg.mute) continue;
                // PROB has an independent new random draw per audible-eligible
                // hit. It does not affect 'ordinal' or any other track's phase.
                if (cfg.probability == 0 || (cfg.probability < 100 && nextRandomPercent(t) >= cfg.probability)) continue;
                // VEL VAR / VOICE VAR use PPQ-based streams; PROB uses fresh draws.
                int velocity = cfg.velocity;
                if (cfg.velocityVariation > 0)
                {
                    const int range = cfg.velocityVariation;
                    const int delta = stepVariationPercent(step,t,1) * (2 * range + 1) / 100 - range;
                    velocity = std::clamp (cfg.velocity + delta, 1, 127);
                }
                const double gatePpq = duration * static_cast<double>(cfg.gate) / 100.0;
                if (cfg.mode != kModeChord)
                {
                    const auto melodySlot = wrap(ordinal, cfg.melodyLength);
                    const int original = cfg.mode == kModeDrum ? cfg.note
                        : midiForDegree(noteRootMidi(cfg), cfg.scale,
                            cfg.degrees[static_cast<std::size_t>(melodySlot)]);
                    int pitch = original;
                    if (cfg.mode == kModeNote && cfg.harmonyMode != kHarmonyOff)
                    {
                        const auto sourceTrack = static_cast<std::size_t>(cfg.harmonySource);
                        const auto& source = currentTracks[sourceTrack];
                        const int baseChordIndex = theoreticalChordIndex(tickPpq, source);
                        if (baseChordIndex >= 0)
                        {
                            const int currentChordIndex = wrap(
                                static_cast<std::int64_t>(baseChordIndex)
                                    + ordinalOffset[sourceTrack], source.chordLength);
                            pitch = harmonyPitchForEvent(original, cfg, melodySlot,
                                soundingChord(source, source.chords[static_cast<std::size_t>(currentChordIndex)]),
                                tickPpq, source);
                        }
                    }
                    schedule (pitch, velocity, tickPpq, tickPpq + gatePpq);
                    continue;
                }
                const int chordIndex = wrap(ordinal, cfg.chordLength);
                const auto chord = soundingChord (cfg, cfg.chords[static_cast<std::size_t>(chordIndex)]);
                auto chordNotes = chordPitches (chordBaseMidi (cfg), chord);
                if (cfg.voiceVariation > 0 && chordNotes.size > 0
                    && stepVariationPercent(step,t,2) < cfg.voiceVariation)
                {
                    // Change at most one octave of one note, never its pitch class
                    // or chord quality. No extra chord notes are added/removed.
                    const int voice = stepVariationPercent(step,t,3) % chordNotes.size;
                    auto& pitch = chordNotes.pitches[static_cast<std::size_t> (voice)];
                    const bool preferUp = (stepVariationPercent(step,t,4) & 1) == 0;
                    const int firstShift = preferUp ? 12 : -12;
                    const int shift = pitch + firstShift >= 0 && pitch + firstShift <= 127
                                      ? firstShift : -firstShift;
                    if (pitch + shift >= 0 && pitch + shift <= 127)
                        pitch += shift;
                    std::sort (chordNotes.pitches.begin(),
                               chordNotes.pitches.begin() + chordNotes.size);
                }
                if (chord.play >= 3)
                {
                    beginArp(chord,chordNotes,velocity,tickPpq,step,ordinal);
                    continue;
                }
                const bool descending = chord.play == 2;
                const double totalStrumPpq = chord.play == 0 ? 0.0
                    : strumDurationMs(chordNotes.size,chord.spreadMs) * bpm / 60000.0;
                for (int n = 0; n < chordNotes.size; ++n)
                {
                    const int index = descending ? chordNotes.size - n - 1 : n;
                    const int pitch = chordNotes.pitches[static_cast<std::size_t>(index)];
                    // +/-0.35 ms timing nuances on interior voices, without
                    // changing the first/last attack or the global gesture.
                    const double microMs = chord.play==0 || n==0 || n==chordNotes.size-1
                        ? 0.0 : (static_cast<int>(nextArpRandom(t)%701ull)-350)*0.001;
                    const double on = tickPpq + totalStrumPpq
                                         * strumOffsetFraction(n,chordNotes.size)
                                         + microMs * bpm / 60000.0;
                    const int accent = chord.play==0 ? 0 : (n==0 ? 2 :
                                        (n==chordNotes.size-1 ? -2 : 0));
                    const int nuance = chord.play==0 ? 0 : static_cast<int>(nextArpRandom(t)%5ull)-2;
                    schedule (pitch,std::clamp(velocity+accent+nuance,1,127),on,on+gatePpq);
                }
            }
            if (cfg.mode==kModeChord) generateArpUntil(endPpq);

            // Drain scheduled notes in timestamp order: independent of block size.
            // A new note-on for an already active pitch explicitly ends the old note.
            for (;;)
            {
                Scheduled* next = nullptr;
                double nextTime = endPpq;
                bool nextIsOff = false;
                for (auto& v : voices)
                {
                    if (v.state == 0) continue;
                    const bool isOff = v.state == 2;
                    const double when = isOff ? v.offPpq : v.onPpq;
                    if (when >= endPpq - 1.0e-9) continue;
                    if (next == nullptr || when < nextTime - 1.0e-10 ||
                        (std::abs (when - nextTime) <= 1.0e-10 && isOff && !nextIsOff))
                    {
                        next = &v;
                        nextTime = when;
                        nextIsOff = isOff;
                    }
                }
                if (next == nullptr) break;
                const int offset = offsetOf (nextTime);
                if (nextIsOff)
                {
                    send (MidiEvent { MidiEvent::Type::noteOff, offset,
                                      next->channel, next->note, 0, t });
                    next->state = 0;
                }
                else
                {
                    for (auto& other : voices)
                    {
                        if (&other != next && other.state == 2 && other.note == next->note &&
                            other.channel == next->channel)
                        {
                            send (MidiEvent { MidiEvent::Type::noteOff, offset,
                                              other.channel, other.note, 0, t });
                            other.state = 0;
                        }
                    }
                    send (MidiEvent { MidiEvent::Type::noteOn, offset,
                                      next->channel, next->note, next->velocity, t });
                    next->state = 2;
                }
            }
        }
    }
private:
    int nextRandomPercent(int track) noexcept
    {
        auto& state=randomState[static_cast<std::size_t>(track)];
        state += 0x9e3779b97f4a7c15ull;
        return static_cast<int>(mix64(state) % 100ull);
    }
    std::uint64_t nextArpRandom(int track) noexcept
    {
        auto& state=arpRandomState[static_cast<std::size_t>(track)];
        state += 0x9e3779b97f4a7c15ull;
        return mix64(state);
    }
    std::array<std::uint64_t,kTrackCount> randomState {};
    std::array<std::uint64_t,kTrackCount> arpRandomState {};
    struct ArpState
    {
        bool active=false;
        int play=3, noteCount=0, anchorNote=0, anchor=0, velocity=100, gate=75;
        int groove=0, grooveIntensity=55;
        std::uint64_t occurrence=0;
        std::array<int,35> notes {};
        std::uint64_t index=0;
        int lastRandom=-1;
        double nextPpq=0, ratePpq=0.25, nextHitPpq=0;
    };
    std::array<ArpState,kTrackCount> arpStates {};
    std::array<int,kTrackCount> currentTheoreticalChordSlots {{-1,-1,-1,-1}};
    std::array<std::int64_t,kTrackCount> nextSequenceOrdinal {};
    std::array<bool,kTrackCount> haveSequenceOrdinal {};
    std::array<int,kTrackCount> lastSequenceSteps {};
    std::array<int,kTrackCount> lastSequenceHits {};
    std::array<int,kTrackCount> lastSequenceRotation {};
    std::array<int,kTrackCount> lastSequenceDivision {};
    struct Scheduled
    {
        int state = 0; // 0 free, 1 waiting on, 2 active
        int channel = 1, note = 36, velocity = 100;
        double onPpq = 0.0, offPpq = 0.0;
    };
    // Large enough for 7-note 13th chords with 160 ms strum/arp spacing
    // at fast 1/32T subdivisions and high tempos without silent note loss.
    static constexpr int kMaxVoices = 768;
    std::array<std::array<Scheduled, kMaxVoices>, kTrackCount> scheduled {};
    std::array<int, kTrackCount> lastMode {{ -1, -1, -1, -1 }};
    std::array<bool, kTrackCount> lastMute {};
    std::array<int, kTrackCount> lastChannel {};
    std::array<int, kTrackCount> lastDivision {};
    std::array<int, kTrackCount> lastDrumNote {};
    std::array<int, kTrackCount> lastNoteKey {};
    std::array<int, kTrackCount> lastNoteOctave {};
    std::array<int, kTrackCount> lastChordOctave {};
    std::array<int, kTrackCount> lastScale {};
    std::array<int, kTrackCount> lastMelodyLength {};
    std::array<int, kTrackCount> lastChordLength {};
    std::array<int, kTrackCount> lastHarmonyMode {};
    std::array<int, kTrackCount> lastHarmonySource {};
    void clearScheduled() noexcept
    {
        for (auto& track : scheduled)
            for (auto& voice : track) voice.state = 0;
        lastMode.fill (-1);
    }
    double expectedNextPpq = 0.0;
    bool haveExpected = false;
    bool wasPlaying = false;
};
} // namespace adl
