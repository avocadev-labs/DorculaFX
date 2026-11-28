# CLAUDE.md — DorculaFX

DorculaFX is a stereo saturator audio plug-in (AU, VST3 and Standalone) for Apple Silicon Macs, built with JUCE and CMake.
Signal path: input gain -> 2x oversampled tanh drive -> output gain, blended with the latency-compensated dry signal.

## Commands

| Task | Command |
|---|---|
| Configure | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` (JUCE from `~/Developer/JUCE`; override with `-DJUCE_DIR=<path>`) |
| Build + install | `cmake --build build --config Release -j 2>&1 \| tail -n 40` (copies AU and VST3 into `~/Library/Audio/Plug-Ins/{Components,VST3}`) |
| Run standalone | `open build/DorculaFX_artefacts/Release/Standalone/DorculaFX.app` |
| Test (AU validation) | `auval -v aufx Dfx1 Dorc 2>&1 \| tail -n 5` (expects `AU VALIDATION SUCCEEDED.`) |

There are no unit tests, no formatter config and no CI yet. The first configure takes about two minutes (builds `juceaide`).

## Structure

```
CMakeLists.txt            arm64 only, macOS 12.0+, C++20; juce_add_plugin (codes Dorc/Dfx1, bundle com.dorcula.dorculafx)
Source/PluginProcessor.*  ParamIDs, APVTS parameter layout, DSP in prepareToPlay/processBlock, state save/load
Source/PluginEditor.*     DorculaLookAndFeel (colours, arc knob) and the editor with four knobs
build/                    CMake output, gitignored
```

Parameters (all float, version hint 1): `inputGain` and `outputGain` -24..24 dB, `drive` 0..100 % (maps to 0..36 dB
pre-gain), `mix` 0..100 %. The editor is 560x300, resizable 420x220 to 1260x660 with a fixed aspect ratio.

## Conventions seen in the code

- JUCE style: `ClassName::method (args)` with a space before the parenthesis, 4-space indents, `//====` section
  dividers, `final` classes, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` at the end of each class.
- Parameter IDs live only in `namespace ParamIDs` as `inline constexpr`; keep the IDs and version hints stable so saved
  sessions still load.
- Audio thread: read parameters through cached `std::atomic<float>*` with `memory_order_relaxed`, never by string
  lookup; allocate everything in `prepareToPlay()`, never in `processBlock()`; use `juce::ScopedNoDenormals`.
- Smooth parameter changes (`dsp::Gain` ramps, `SmoothedValue`, 20 ms) to avoid zipper noise.
- If the oversampling or any latency changes, update both `dryWet.setWetLatency` and `setLatencySamples`.
- UI colours are static members of `DorculaLookAndFeel`; add new ones there instead of inline literals.
- Fonts use `juce::FontOptions` (JUCE 9 API).
- Comments explain why (e.g. the 1/sqrt(pre) level compensation), not what.
