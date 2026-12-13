# Third-party dependencies / Dépendances tierces

The project uses GNU AGPL version 3 (see LICENSE).
JUCE 9.0.7 and clap-juce-extensions are external build dependencies, not included in this source archive.

- JUCE: https://github.com/juce-framework/JUCE (tag 9.0.7, remote tag reference `ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`).
- clap-juce-extensions: https://github.com/free-audio/clap-juce-extensions (commit 54b3c3268ab6721a7afeef813c9e1ce43a3d0fcd, including recursive submodules).

Upstream license terms and notices apply to these dependencies and their bundled libraries.

GNU AGPL v3 reference: https://www.gnu.org/licenses/agpl-3.0.txt.

CLAP submodules: `clap` `29ffcc273be7c7c651f6c9953b99e69700e2387a`; `clap-helpers` `a61bcdf0ecc2c8db1e80bfe8bf9cb7e8d9fd2bbc`.

When distributing binaries, include the applicable upstream copyright and license notices and provide the corresponding source as required by the applicable licenses. The dependency repositories and their recursive submodules are the authoritative sources for their license texts.

The LV2 build generates a locally corrected JUCE wrapper using `cmake/adLLV2Fix.cmake`. The upstream JUCE source remains unchanged; the generated wrapper retains upstream licensing. See [BUILD.md](BUILD.md). License notices are provided in [licenses/](licenses/).
