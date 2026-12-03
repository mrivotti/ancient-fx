# Ancient FX

**Ancient plugins:** [Ancient Synth](https://github.com/mrivotti/ancient-synth) · [Ancient FX](https://github.com/mrivotti/ancient-fx) · [Ancient Glitch](https://github.com/mrivotti/ancient-glitch)

Improvements and new presets are more than welcome: open an issue or a pull request.

A creative delay, reverb and glitch effect plugin (VST3, AU, and standalone) built with JUCE.

![The Ancient FX window](docs/screenshot.png)

## Sections

- **Intensity:** Feedback, Echo, Pitch, Reverb, Cloud, Drift, Grain Size and Reverse. Each scales its part of the selected preset. Reverse plays the echoes backwards.
- **Main:** Intensity and Glitch macros, Stereo, Sync on/off, plus Mix (dry/wet). Mix at 0 is a clean bypass.
- **Glitch:** Stutter, Gate, Crush, Stutter Length, Rhythm, Pattern and Freeze.
  - Gate mutes the output in bursts without erasing the loop.
  - Rhythm is a gate that follows a step pattern (Pump, Offbeat, Stutter or Syncop). Its depth sets how deep the gaps go. It follows the host tempo and keeps running when the host is stopped.
  - Freeze holds what is in the delay and cloud as a lossless loop and stops new input. Turn it off to resume.
- **Stereo:** Width, Spread, Bounce (ping-pong) and Auto-Pan.
- **Sync:** when Sync is on, the delay time follows the host tempo. Division sets the note length: 1/16, dotted 1/8, 1/8, 1/4, 1/2 or 1 bar. Notes that are too long for the delay buffer are halved, and the pitch shifter's latency is compensated.

Pick a preset from the dropdown at the top. Twenty-two presets are included: eleven bright, eleven dark. The last six are calm presets with slow echoes and soft, warm rooms.

## License

Copyright (C) 2026 Ancient Bug.

Ancient FX is free software, licensed under the **GNU Affero General Public License, version 3** (AGPLv3). The full text is in [`LICENSE`](LICENSE).

In short: you may use, study, change and share it, including commercially, as long as anything you distribute that is based on it is also released under the AGPLv3, with its complete source code available to the people who receive it. If you run a modified version as a network service, the same applies to the people who use that service.

It is built with the [JUCE](https://juce.com) framework, which is itself dual-licensed under the AGPLv3 and a commercial licence. Ancient FX uses JUCE under the AGPLv3, which is why it is released under it. Other software that JUCE bundles has its own licences, which JUCE lists in its repository.

VST is a registered trademark of Steinberg Media Technologies GmbH.

## Build (macOS)

Requirements: CMake 3.22+, Xcode command line tools, network access on the first build (JUCE is fetched from GitHub).

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Build outputs are in `build/AncientFx_artefacts/Release/`:
- `VST3/AncientFx.vst3`
- `AU/AncientFx.component`
- `Standalone/AncientFx.app`

To install the plugins, copy the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/` and the AU bundle to `~/Library/Audio/Plug-Ins/Components/`, then rescan plugins in your DAW.

## Tests

Offline render tests (no host needed) check level, stability, ping-pong and grain loudness:

```sh
cmake -B build -DAF_TESTS=ON
cmake --build build --target AncientFxTests
./build/AncientFxTests_artefacts/Release/AncientFxTests
```

## Layout

- `CMakeLists.txt`: build setup, fetches JUCE 8.0.4
- `Source/PluginProcessor.*`: parameters, presets and the processing stages (echo loop, glitch, reverb, crush, stereo and rhythm)
- `Source/PitchShifter.h`: the pitch shifter used in the feedback loop
- `Source/GrainCloud.*`: the rolling input recording and the grains read from it
- `Source/PluginEditor.*`: the window and its sections
- `Source/AncientUI.h`: look and feel, title, scanline overlay, and the knob cell and page components
- `Tests/RenderTests.cpp`: offline render tests (build with `-DAF_TESTS=ON`)
