# AncientFx

A creative delay, reverb and glitch effect plugin (VST3, AU, and standalone) built with JUCE.

## Sections

- **Intensity:** Feedback, Echo, Pitch, Reverb, Cloud, Drift and Grain Size. Each scales its part of the selected preset.
- **Main:** Intensity and Glitch macros, plus Mix (dry/wet).
- **Glitch:** Stutter, Gate, Crush and Stutter Length.
- **Stereo:** Width, Spread, Bounce and Auto-Pan.

Pick a preset from the dropdown at the top. Twenty-two presets are included: eleven bright, eleven dark. The last six are calm presets with slow echoes and soft, warm rooms.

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

## Layout

- `CMakeLists.txt`: build setup, fetches JUCE 8.0.4
- `Source/PluginProcessor.*`: delay, pitch shifter, granular cloud, glitch engine, stereo processing and parameters
- `Source/PluginEditor.*`: the window and its sections
