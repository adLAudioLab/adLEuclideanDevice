# adLEuclideanDevice — User manual
adLAudioLab · V0.4.64

## 1. Musical principle
Four independent Euclidean MIDI tracks operate in DRUM, NOTE or CHORD mode. STEPS, TRIGS, ROTATE and DIVISION determine rhythmic trigger positions; the musical sequence determines the note or chord associated with each theoretical trigger. DRUM uses a fixed pitch, NOTE uses scale degrees and CHORD uses chord positions. Rhythmic and musical sequence lengths are independent. PROB and MUTE suppress MIDI output without stopping theoretical sequence progression. NOTE tracks can follow the theoretical harmony of a CHORD track.

## 2. Installation and host operation
Build targets include VST3, CLAP and LV2. Insert the sequencer before a MIDI instrument or route its MIDI output to an instrument. It has no internal sound generator. Stereo audio passes through unchanged; incoming MIDI is replaced by generated events. Start the DAW transport. HOST SYNC / PLAYING and HOST SYNC / STOP indicate valid host synchronisation; WAITING FOR HOST indicates unavailable or invalid musical position. CH selects MIDI channel 1–16. Configure the receiving instrument accordingly. Install the .clap file or complete .vst3 and .lv2 bundles in the corresponding host scan paths, then rescan. MIDI output support depends on the host. The experimental Standalone opens the interface and lacks an internal clock and independent transport.

On Windows x64, LV2 V0.4.53 was functionally tested in REAPER: 4/4 and 6/8 playback, starting at bar 5, stop/restart, looping, tempo changes and a 4/4 to 6/8 transition. These tests do not establish exact MIDI event timing equivalence across formats or compatibility with all hosts.

## 3. Interface
Each of the four tracks has a VFD, up to 32 rhythmic steps and 16 musical cells. Right-click the background to choose White or Black. The chord editor follows the selected theme. Each instance stores its theme. The bar under each track number lights on MIDI note-on events. The version appears under the host status. CHORD hides SCALE in FREE mode. Common controls remain in place across modes; unavailable controls are hidden. Active CHORD cells open the chord editor. The window retains its aspect ratio (1280 × 926 reference size), with 90% initial scale and 70–150% limits. The chord editor follows the scale; window size is stored in plugin state.

## 4. Common controls
| Control | Range / behaviour |
|---|---|
| STEPS | 1–32 |
| TRIGS | 0–STEPS; evenly distributed triggers |
| ROTATE | 0–STEPS minus 1; rotates the pattern |
| DIVISION | 1/4, 1/8, 1/16, 1/32, 1/4T, 1/8T, 1/16T, 1/32T |
| VEL | 1–127 |
| GATE | 5–95% of step duration; ARP has its own gate |
| CH | 1–16 |
| PROB | 0–100%; fresh draw at each eligible trigger |
| VEL VAR | 0–63 MIDI velocity units, bounded to 1–127 |
| MUTE | Suppresses output without stopping theoretical progression |

The rhythmic cycle duration is STEPS × DIVISION. The grid is calculated, not freely editable. Velocity variation has a PPQ-dependent component.

## 5. DRUM
Each emitted trigger plays one fixed MIDI NOTE (0–127). Sound assignment depends on the receiving instrument.

## 6. NOTE
KEY selects one of twelve pitch classes; SCALE selects Chromatic, Major, Natural minor, Harmonic minor, Dorian, Phrygian, Mixolydian, Major pentatonic, Minor pentatonic or Blues. OCTAVE ranges from −1 to 8 (C4 = MIDI 60). MELODY LENGTH is 1–16. Each cell stores a degree from 1–15; degrees beyond the scale length continue into higher octaves. Tooltips can show programmed and harmonised notes; PASSING previews may vary with playback context.

The twelve KEY values are C, C#, D, Eb, E, F, F#, G, Ab, A, Bb and B. Chromatic contains all twelve semitones; Major has seven notes; Harmonic minor raises the seventh degree of Natural minor. The pentatonic scales have five notes and Blues has six. NOTE KEY is independent of the source CHORD KEY. Cells beyond MELODY LENGTH are not traversed. Tooltips may also identify the source track and theoretical chord.

## 7. NOTE harmonisation
SOURCE selects T1–T4. OFF plays the programmed melody. TONES selects the nearest pitch belonging to the theoretical chord, preferring the lower pitch in a tie. PASSING can retain a non-chord tone if the sequence has at least three positions, both neighbours are chord tones and motion is consistently ascending or descending by one or two semitones on each side. During playback the trigger must lie between two theoretical NOTE triggers, outside multiples of two quarter notes in PPQ and outside a new CHORD trigger. Duration must not exceed an eighth note, the next trigger must be within one quarter note, and the note must end before it. No CHORD trigger may occur after the preceding NOTE trigger through the following one inclusive. Otherwise TONES applies. This metric rule is independent of time signature. If SOURCE is not a CHORD track with at least one trigger, or no theoretical chord is available yet, the original melody is used. Source MUTE and PROB do not remove theoretical harmony. Chord inversions do not affect the pitch classes used by TONES.

## 8. CHORD
KEY transposes the progression, including FREE mode, preserving chord qualities and relative roots. SCALE provides the context for TONAL and HARMONIC without rewriting stored chords. Track OCTAVE is −1 to 8; CHORD LENGTH is 1–16. VOICE VAR (0–100%) controls the probability of shifting one voice by an octave, with a PPQ-dependent component. Theoretical triggers advance the sequence even when muted or suppressed by probability.

## 9. Chord catalogue
| QUALITY | Intervals |
|---|---|
| maj | 1–3–5 |
| m | 1–♭3–5 |
| dim | 1–♭3–♭5 |
| aug | 1–3–♯5 |
| 7 | 1–3–5–♭7 |
| maj7 | 1–3–5–7 |
| m7 | 1–♭3–5–♭7 |
| m7b5 | 1–♭3–♭5–♭7 |
| dim7 | 1–♭3–♭5–♭♭7 |
| mMaj7 | 1–♭3–5–7 |
| 9 | 1–3–5–♭7–9 |
| maj9 | 1–3–5–7–9 |
| m9 | 1–♭3–5–♭7–9 |
| 7b9 | 1–3–5–♭7–♭9 |
| 7#9 | 1–3–5–♭7–♯9 |
| 11 | 1–3–5–♭7–9–11 |
| m11 | 1–♭3–5–♭7–9–11 |
| 13 | 1–3–5–♭7–9–11–13 |
| m13 | 1–♭3–5–♭7–9–11–13 |
| sus2 | 1–2–5 |
| sus4 | 1–4–5 |
| 7sus4 | 1–4–5–♭7 |
| add9 | 1–3–5–9 |

The 13 and m13 structures contain all seven listed notes. If the base voicing exceeds MIDI pitches 0–127, the entire voicing is shifted by octaves to preserve its pitch classes.

## 10. Chord editor
ROOT selects the sounding root; QUALITY selects the structure. INV. (0–6) cycles inversions modulo the voice count. OCT. (−2 to +3) shifts the whole chord. An inversion of zero retains the base voicing. For a triad, 0, 3 and 6 are equivalent. OCT. transposes the whole chord, unlike the ARP octave extensions. Playback settings are stored per cell in the JEU group; harmonic settings are in HARMONIE. ORIGINAL restores the original harmonic settings without resetting edited playback settings. APPLY commits both groups; CANCEL or closing without APPLY discards changes.

## 11. HARMONY CHORD
FREE allows direct root and quality selection. TONAL offers seven degrees of the reference scale, favouring seventh chords where available, otherwise triads. The first suggestion depends on the edited position; others follow degree order without duplicate roots, across two pages. Chromatic and Major pentatonic use Major; Minor pentatonic and Blues use Natural minor. Seven-note scales are used directly. Suggestions may therefore contain notes outside the selected pentatonic or blues scale. The aids do not automatically rewrite chords during playback.

HARMONIC ranks 23 qualities across 12 roots using neighbouring chords, the cyclic progression, KEY and SCALE. Intentions: COULEUR (colour), TENSION, RÉSOLUTION (resolution), TRANSITION and SURPRISE. COULEUR families: ÉPURÉ (simple), ENVELOPPANT (rich), FLOTTANT (floating), TROUBLE (unstable). These are ranking preferences, not exclusions. Suggestions appear six per page, in CLASSIQUE, CRÉATIF and AUDACIEUX columns, over two to four pages. Selection remains manual and requires APPLY.

| Intention | Meaning |
|---|---|
| COULEUR | Harmonic identity or texture without imposing a tonal function |
| TENSION | Creates expectation, often directed towards the next chord |
| RÉSOLUTION | Response or resting point after the preceding chord |
| TRANSITION | Connects neighbouring chords through common notes and voice movement |
| SURPRISE | Less expected suggestions retaining identifiable harmonic links |

COULEUR is initially selected for the first position and TENSION for the others; all intentions are available at every position. ÉPURÉ favours simple, sparse or suspended structures; ENVELOPPANT favours sevenths, ninths and richer extensions; FLOTTANT favours open, suspended or ambiguous chords; TROUBLE favours friction, alterations and unstable diminished or augmented relationships. A quality can belong to several families. CLASSIQUE, CRÉATIF and AUDACIEUX describe contextual rankings rather than fixed properties of chord qualities.

## 12. BLOCK and STRUM
BLOCK plays all chord notes simultaneously, with duration determined by track GATE. STRUM UP/DOWN sweeps from low to high or high to low. GESTE ORGANIQUE (0–100) controls sweep duration, with BREF, NATUREL and LONG reference durations of approximately 23, 50 and 120 ms for four voices. For N notes, the reference durations are multiplied by (N − 1)/3. Each trigger initiates one sweep; notes may overlap. Intervals progressively shorten, with small timing and velocity variations. A new theoretical CHORD trigger cancels pending attacks and stops active notes.

## 13. ARP paths
UP ascends; DOWN descends; UP/DOWN alternates without repeating endpoints; RANDOM avoids immediate repetition when possible; DUAL plays adjacent cyclic pairs. BASS+UP and BASS+RANDOM reserve the lowest pitch as an anchor; TOP+UP reserves the highest. The remaining pitches follow the selected path. The first attack occurs at the trigger; subsequent attacks follow RATE. The path repeats until the next theoretical CHORD trigger.

## 14. ARP controls
RATE: 1/8, 1/16, 1/32 and triplet variants. ARP GATE: 10–100% of RATE. OCT LOW: −2 to 0; OCT HIGH: 0 to +2. These extend the pitch collection rather than transpose the chord; out-of-range MIDI pitches are ignored and duplicates removed. The anchor is selected from the extended, potentially voice-varied collection. NOTE D’ANCRAGE offers HOLD (until next theoretical trigger), 8, 4, 2 or PULSE (every subdivision). Intermediate positions release at approximately 90% of the reattack interval. The setting is retained but hidden in paths without an anchor. Every new theoretical CHORD trigger terminates the previous arp, even if PROB suppresses the new chord.

## 15. GROOVE ARP
DROIT adds no variation. ACCENTS varies velocity and duration across eight subdivisions. AÉRÉ adds two rests per eight subdivisions from intensity 40, three from 85. ÉVOLUTIF adds one moving rest from 45, two from 85; phase evolves with repetitions and groups of eight subdivisions. INTENSITÉ ranges 0–100, is hidden in DROIT, and at zero adds no variation. Groove does not alter RATE or pitch traversal order. Anchor cadence is independent of groove rests.

## 16. Independent cycles and variation
The rhythmic cycle, NOTE/CHORD sequence length and ARP rate are independent. PROB is redrawn at each eligible trigger, whereas VEL VAR and VOICE VAR have a PPQ-dependent component. Recognised host loops can preserve sequence progression; stopping, seeking or changing rhythmic parameters can re-anchor it. Active notes receive Note Off when transport or an arp phrase is interrupted.

## 17. Preview and state
Chord edits can be previewed before APPLY; a suggestion can be heard at the next trigger of its cell. Changing pages alone does not commit a chord. Host plugin state stores track settings, sequence cells, chord playback parameters and editor size. ORIGINAL restores only the saved harmonic settings, not the current JEU edits. Cross-format preset compatibility is not guaranteed. There is no separate internal preset browser or dedicated MIDI export; use host facilities.

## 18. Troubleshooting
No sound: check MIDI routing, channels and transport. WAITING FOR HOST: check host musical position and tempo. Missing triggers: check TRIGS, MUTE and PROB. NOTE not following CHORD: check HARMONY, SOURCE and source mode. Unexpected PASSING: check metric position, duration and theoretical harmony. After a loop, compare CHORD LENGTH with TRIGS if the progression changes position. If the anchor control is unavailable, select BASS+UP, BASS+RANDOM or TOP+UP. ARP stopping at a suppressed trigger is intentional. Shared channel/pitch pairs across tracks can interact when Note Off is emitted.

## 19. Reference terminology
STEP: rhythmic time unit. Trigger: active Euclidean position. PPQ: musical position in quarter notes. Theoretical chord: current chord even without MIDI output. Voicing: arrangement of chord pitches. INV.: inversion. GATE: MIDI note duration. RATE: arp subdivision. SOURCE: reference CHORD track. Anchor: independent low or high arp voice.

### Parameter reference

| Parameter | Range / values |
|---|---|
| Tracks | 4; DRUM / NOTE / CHORD |
| STEPS | 1–32 |
| TRIGS | 0–STEPS |
| ROTATE | 0–STEPS − 1 |
| DIVISION | 1/4, 1/8, 1/16, 1/32 and four triplet variants |
| VEL | 1–127 |
| GATE | 5–95% |
| CH | 1–16 |
| PROB | 0–100% |
| VEL VAR | 0–63 MIDI units |
| VOICE VAR | 0–100% (CHORD) |
| DRUM MIDI NOTE | 0–127 |
| Track OCTAVE | −1 to 8 (NOTE / CHORD) |
| SCALE | 10 scales |
| MELODY LENGTH | 1–16 |
| Melody degree | 1–15 |
| HARMONY NOTE | OFF / TONES / PASSING |
| SOURCE | T1 / T2 / T3 / T4 |
| CHORD LENGTH | 1–16 |
| HARMONY CHORD | FREE / TONAL / HARMONIC |
| QUALITY | 23 chord structures |
| INV. | 0–6 per chord |
| OCT. | −2 to +3 per chord |
| PLAY | BLOCK, STRUM UP/DOWN, eight ARP paths |
| GESTE ORGANIQUE | 0–100: BREF / NATUREL / LONG |
| RATE | 1/8, 1/16, 1/32, 1/8T, 1/16T, 1/32T |
| OCT LOW / HIGH | −2 to 0 / 0 to +2 |
| ARP GATE | 10–100% |
| NOTE D’ANCRAGE | HOLD, 8, 4, 2, PULSE (three applicable paths) |
| GROOVE ARP | DROIT / ACCENTS / AÉRÉ / ÉVOLUTIF |
| INTENSITÉ | 0–100 |
| HARMONIC intention | COULEUR / TENSION / RÉSOLUTION / TRANSITION / SURPRISE |
| COULEUR family | ÉPURÉ / ENVELOPPANT / FLOTTANT / TROUBLE |
| HARMONIC suggestions | Six per page, two to four pages; CLASSIQUE / CRÉATIF / AUDACIEUX |

French interface labels are retained where relevant.
