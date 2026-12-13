# adLEuclideanDevice — adLAudioLab

**[Download / Télécharger V0.4.54 — Windows x64](https://github.com/adLAudioLab/adLEuclideanDevice/releases/tag/v0.4.54)**

![adLEuclideanDevice V0.4.54](docs/images/Main.png)

## Français
Séquenceur MIDI euclidien à quatre pistes indépendantes : DRUM, NOTE et CHORD. Chaque piste combine un cycle rythmique de 32 pas maximum et, selon son mode, une séquence de 16 notes ou accords. Harmonisation NOTE, propositions harmoniques, accords BLOCK, STRUM et ARP. Aucun moteur sonore interne : placer un instrument MIDI en aval et démarrer le transport du DAW.

Windows x64 : VST3, CLAP et LV2. Compilation vérifiée ; tests fonctionnels LV2 V0.4.53 réussis dans REAPER (voir manuel). Linux et macOS non validés. AU configurable sur macOS ; AUv3 et Standalone non inclus.

[Manuel français](docs/User_manual_FR.md)

## English
Four independent Euclidean MIDI tracks: DRUM, NOTE and CHORD. Up to 32 rhythmic steps and 16 melodic or chord positions per track. NOTE harmonisation, contextual chord suggestions, BLOCK, STRUM and ARP playback. No internal sound generator: route MIDI to an instrument and start the DAW transport.

Windows x64: VST3, CLAP and LV2 builds verified with local dependencies. LV2 V0.4.53 functional tests passed in REAPER (see manual). Linux and macOS builds are unverified. AU is configurable on macOS; AUv3 and Standalone are not included.

[English reference manual](docs/User_manual_EN.md).

## Build / Compilation
CMake 3.22+, C++17, JUCE 9.0.7 and a recursive checkout of clap-juce-extensions. See [build instructions](BUILD.md).

## License / Licence
GNU AGPL v3: [LICENSE](LICENSE). See [third-party dependencies](THIRD_PARTY.md).
