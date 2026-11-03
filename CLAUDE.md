# CLAUDE.md — DorculaFX

Coding guidelines: @~/private-projects/claude-infra/global/guidelines/juce.md

Stereo saturator plug-in (VST3 + AU + Standalone, Apple Silicon): input gain, 2x oversampled tanh drive, output gain,
blended with the dry signal (latency compensated). Own project, IDs manufacturer `Dorc`, plugin `Dfx1`, bundle
com.dorcula.dorculafx. Stack: C++ (JUCE 9.0.4), CMake + Ninja.

Team rules come from the global `CLAUDE.md`; this file only adds what is specific to this project.

## Branches

Single branch `master` (default, installed). No remote branches in flight.

## Commands (quiet variants)

| Task | Command |
|---|---|
| Configure | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` (JUCE from `~/Developer/JUCE`, override `-DJUCE_DIR=`) |
| Build + install | `cmake --build build 2>&1 \| tail -n 40` (post-build copies VST3 and AU to `~/Library/Audio/Plug-Ins`) |
| Validate AU | `auval -v aufx Dfx1 Dorc 2>&1 \| tail -n 40` |

There are no unit tests yet.

## Architecture (one line)

APVTS parameters (input/output gain ±24 dB, drive 0-100 % -> 0-36 dB pre-gain, mix 0-100 %) feed a tanh stage with 2x
polyphase IIR oversampling and 1/sqrt(pre) makeup; the editor has four arc knobs on a custom LookAndFeel.

## Where things live

```
CMakeLists.txt   JUCE_DIR default, juce_add_plugin, COPY_PLUGIN_AFTER_BUILD
Source/          PluginProcessor.* (DSP, parameters), PluginEditor.* (UI, 560x300 resizable, fixed aspect)
```

## Conventions specific to this project

- Parameters carry versionHint 1; keep ids stable so saved sessions load.
- Arm64 only, ad-hoc signed, user-level install.

## Workflow

- Plan/decisions: docs/PLAN.md and docs/DECISIONS.md once created by /plan-project.

## Gotchas

- JUCE 9: `Font::getStringWidthFloat` is gone (use AttributedString/GlyphArrangement); `JUCE_DISPLAY_SPLASH_SCREEN` is
  ignored.
- Toolchain is Command Line Tools clang (no Xcode.app); CMake and ninja come from Homebrew.
