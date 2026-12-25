# adLEuclideanDevice — adLAudioLab

**[Releases / Téléchargements](https://github.com/adLAudioLab/adLEuclideanDevice/releases)**

Sources **V0.4.64** · [Build / Compilation](#build)

*Capture / Screenshot · V0.4.61*

![adLEuclideanDevice V0.4.61](docs/images/Main.png)

## Français
Séquenceur MIDI euclidien à quatre pistes indépendantes : DRUM, NOTE et CHORD. Chaque piste combine un cycle rythmique de 32 pas maximum et, selon son mode, une séquence de 16 notes ou accords. Harmonisation NOTE, propositions harmoniques, accords BLOCK, STRUM et ARP. Aucun moteur sonore interne : placer un instrument MIDI en aval et démarrer le transport du DAW.

La V0.4.64 propose les façades White et Black par clic droit. La fenêtre CHORD reprend le thème choisi et masque SCALE en mode FREE. Le trait sous chaque numéro de piste signale les départs de notes.

Formats prévus pour Windows et Linux — VST3, CLAP et LV2. Le Standalone expérimental permet d’ouvrir l’interface. Sans horloge interne ni transport autonome, il ne permet pas de lancer seul la séquence. AU est également configurable sous macOS.

[Manuel français](docs/User_manual_FR.md)

## English
Four independent Euclidean MIDI tracks: DRUM, NOTE and CHORD. Up to 32 rhythmic steps and 16 melodic or chord positions per track. NOTE harmonisation, contextual chord suggestions, BLOCK, STRUM and ARP playback. No internal sound generator: route MIDI to an instrument and start the DAW transport.

In V0.4.64, right-click to switch between White and Black. The CHORD window follows the selected theme and hides SCALE in FREE mode. The bar under each track number indicates note-on events.

Windows and Linux targets include VST3, CLAP and LV2. The experimental Standalone opens the interface but lacks an internal clock and transport for independent playback. AU is also configurable on macOS.

[English reference manual](docs/User_manual_EN.md).

<a id="build"></a>

## Build / Compilation

JUCE 9.0.7 and clap-juce-extensions are external dependencies.

Requirements: CMake 3.22+, C++17 compiler, Git, and platform development libraries. On Windows, install Visual Studio with Desktop development with C++.

From the repository root, in a shell with Git and CMake:

```sh
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git deps/JUCE
git clone https://github.com/free-audio/clap-juce-extensions.git deps/clap-juce-extensions
git -C deps/clap-juce-extensions checkout 54b3c3268ab6721a7afeef813c9e1ce43a3d0fcd
git -C deps/clap-juce-extensions submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DADL_BUILD_CLAP=ON -DADL_BUILD_LV2=ON -DADL_BUILD_STANDALONE=ON
cmake --build build --config Release --parallel 8
```

Verify dependency revisions against [dependency list](#dependencies). Existing dependency directories may be selected with `-DJUCE_PATH=...` and `-DCLAP_JUCE_EXTENSIONS_PATH=...`.

AU is enabled by default on macOS. Linux system dependencies are listed in `.github/workflows/build.yml`. Install complete plugin bundles in a directory scanned by your host. No automatic installation is performed.

Les commandes ci-dessus fonctionnent depuis la racine du dépôt. Les chemins des dépendances sont configurables. Copier les bundles complets dans les dossiers reconnus par le DAW. Aucun dossier personnel ni script de déploiement local n'est requis.

Linux and macOS builds have not been verified.

### LV2 transport synchronization

The build automatically applies a PPQ transport correction to the
JUCE 9.0.7 LV2 wrapper when ADL_BUILD_LV2 is enabled.

The corrected wrapper is generated in the build directory.
The original JUCE source tree remains unchanged.

On Windows x64, LV2 V0.4.53 was functionally tested in REAPER: 4/4 and 6/8 playback, starting at bar 5, stop/restart, looping, tempo changes and a 4/4 to 6/8 transition. These tests do not establish exact MIDI event timing equivalence across formats or compatibility with all hosts.

Sous Windows x64, le LV2 V0.4.53 a été testé dans REAPER : lecture en 4/4 et 6/8, démarrage à la mesure 5, arrêt et reprise, boucle, changement de tempo et transition 4/4 vers 6/8. Ces essais fonctionnels ne certifient pas l’identité temporelle des événements MIDI entre formats ni la compatibilité avec tous les hôtes.

Le correctif PPQ du wrapper LV2 de JUCE 9.0.7 est appliqué automatiquement à la compilation lorsque `ADL_BUILD_LV2` est activé. Le fichier corrigé est généré dans le dossier de compilation ; les sources originales de JUCE restent inchangées.

### Windows

Windows PowerShell (shared dependency tree):

```powershell
cmake -S . -B build -DJUCE_PATH="C:/AudioDev/Frameworks/JUCE" -DCLAP_JUCE_EXTENSIONS_PATH="C:/AudioDev/Frameworks/clap-juce-extensions" -DADL_BUILD_CLAP=ON -DADL_BUILD_LV2=ON -DADL_BUILD_STANDALONE=ON
cmake --build build --config Release --parallel 8
```

Standalone is experimental: internal clock, transport and MIDI output routing are not yet implemented or validated. Do not treat it as a functional standalone sequencer.

### GitHub Actions

Run **Plugin builds** manually, open a pull request or push a tag matching `v*`. Each successful job uploads an archive containing VST3, CLAP, LV2 and Standalone, plus AU on macOS. Extract the archive and keep each bundle intact. A successful build does not verify playback in a host.

Lancer **Plugin builds** manuellement, ouvrir une demande de fusion ou pousser un tag commençant par `v`. Chaque tâche réussie fournit une archive par système. Conserver les dossiers VST3 et LV2 complets. La publication d’une release reste manuelle.

## License / Licence

GNU AGPL v3 · [LICENSE](LICENSE)

<a id="dependencies"></a>

## Third-party dependencies / Dépendances tierces

The project uses GNU AGPL version 3 (see LICENSE).
JUCE 9.0.7 and clap-juce-extensions are external build dependencies, not included in this source archive.

- JUCE: https://github.com/juce-framework/JUCE (tag 9.0.7, remote tag reference `ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`).
- clap-juce-extensions: https://github.com/free-audio/clap-juce-extensions (commit 54b3c3268ab6721a7afeef813c9e1ce43a3d0fcd, including recursive submodules).

Upstream license terms and notices apply to these dependencies and their bundled libraries.

GNU AGPL v3 reference: https://www.gnu.org/licenses/agpl-3.0.txt.

CLAP submodules: `clap` `29ffcc273be7c7c651f6c9953b99e69700e2387a`; `clap-helpers` `a61bcdf0ecc2c8db1e80bfe8bf9cb7e8d9fd2bbc`.

When distributing binaries, include the applicable upstream copyright and license notices and provide the corresponding source as required by the applicable licenses. The dependency repositories and their recursive submodules are the authoritative sources for their license texts.

The LV2 build generates a locally corrected JUCE wrapper using `CMakeLists.txt`. The upstream JUCE source remains unchanged; the generated wrapper retains upstream licensing. License notices are provided in [docs/licenses/](docs/licenses/).
