# Ancient FX

A JUCE (version 9) plugin in the Ancient family, sister to ancient-synth. See `README.md`.

## Build

```sh
cmake -S . -B build
cmake --build build
```

The VST3 lands in `build/AncientFx_artefacts/Release/VST3/`.

## Working rules

- One branch per step. Merge into `main` (with `--no-ff`) only when asked. Push only when asked.
- Build only into this repo's `build/` folder, and never copy the plugin into `~/Library/Audio/Plug-Ins/`: the user tests the binaries in `build/`.
- Rebuild the VST3 and Standalone targets after a UI fix.
- The user judges sound and look by eye and ear at the end. Say plainly what was measured or seen and what was not (for example "not listened to", "not opened in a window").
- macOS shell: there is no `timeout` or `stdbuf`; `sed -i` needs a backup argument (`sed -i ''`). Use Python for multi-line edits and send long test output to a file.
- Licence: AGPLv3, JUCE used under AGPLv3. A closed-source or sold version needs a commercial JUCE licence: remind the user if selling comes up.

## Tests

`Tests/RenderTests.cpp` (build target `AncientFxTests`) runs the checks. `--snapshot=file.png [--skin=N]` draws the editor offscreen: look at the PNG before committing a layout change. `--render=in.wav --out=dir` renders a recording through four presets for the website.

## Shared code (three repos)

`Source/Theme.h` (skins, look and feel, fonts) and `Source/Header.h` (top row, Settings pop-up; fx and glitch only) are copies kept in step across ancient-synth, ancient-fx and ancient-glitch. A change to the theme in one repo is ported to the other two. The only intended differences are the `#include` line at the top and the settings folder name in `skinFile()`. Diff the files against a sibling repo after porting.

User preferences (skin, font size) are small files in the user's application-data folder, shared by every instance of a plugin.

## Releases

- Push an annotated tag `vX.Y.Z`; the Release workflow builds macOS arm64, macOS Intel, Windows and Linux. The GitHub Release is published only when all four pass. MSVC (Windows) is the one that catches portability bugs, for example a generic lambda using a local `constexpr` needs it `static`.
- Keep `VERSION` in `CMakeLists.txt` equal to the tag, and keep the three plugins on the same number.
- Check the runs with `../ancient-audio-site/deploy/release-status.sh [--wait] [fx|glitch|synth]`.
- Moving a published tag needs a force push: ask first.

The longer working notes (JUCE gotchas, test habits, loudness workflow) are in `../ancient-synth/CLAUDE.md`.
