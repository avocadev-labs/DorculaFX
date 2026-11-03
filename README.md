# DorculaFX

Stereo saturator plug-in (VST3 + AU + Standalone) built with JUCE 9 and CMake, Apple Silicon native.

Signal path: Input gain -> 2x oversampled tanh drive -> Output gain, blended with the dry signal (latency compensated).

## Build

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release        # JUCE expected at ~/Developer/JUCE (override with -DJUCE_DIR=...)
    cmake --build build --config Release -j

Plug-ins are copied after build to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`.

## Validate

    auval -v aufx Dfx1 Dorc

## Requirements

- macOS on Apple Silicon, Command Line Tools, CMake, Ninja.
- JUCE 9 at `~/Developer/JUCE` (override with `-DJUCE_DIR=`).

## Status

Working and installed; `auval` passes. IDs: manufacturer `Dorc`, plugin `Dfx1`. See `CLAUDE.md` for project notes.
