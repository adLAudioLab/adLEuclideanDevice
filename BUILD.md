# Build / Compilation

Requirements: CMake 3.22+, C++17 compiler, Git, and platform development libraries. On Windows, install Visual Studio with Desktop development with C++.

From the repository root, in a shell with Git and CMake:

```sh
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git deps/JUCE
git clone https://github.com/free-audio/clap-juce-extensions.git deps/clap-juce-extensions
git -C deps/clap-juce-extensions checkout 54b3c3268ab6721a7afeef813c9e1ce43a3d0fcd
git -C deps/clap-juce-extensions submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DADL_BUILD_CLAP=ON -DADL_BUILD_LV2=ON
cmake --build build --config Release --parallel 8
```

Verify dependency revisions against [THIRD_PARTY.md](THIRD_PARTY.md). Existing dependency directories may be selected with `-DJUCE_PATH=...` and `-DCLAP_JUCE_EXTENSIONS_PATH=...`.

AU is enabled by default on macOS. Linux system dependencies are listed in `.github/workflows/build.yml`. Install complete plugin bundles in a directory scanned by your host. No automatic installation is performed.

Les commandes ci-dessus fonctionnent depuis la racine du dépôt. Les chemins des dépendances sont configurables. Copier les bundles complets dans les dossiers reconnus par le DAW. Aucun dossier personnel ni script de deploiement local n'est requis.

Linux and macOS builds have not been verified.

## LV2 transport synchronization

The build automatically applies a PPQ transport correction to the
JUCE 9.0.7 LV2 wrapper when ADL_BUILD_LV2 is enabled.

The corrected wrapper is generated in the build directory.
The original JUCE source tree remains unchanged.
