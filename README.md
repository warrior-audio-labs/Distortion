# Distortion

This is a README for the distortion module for VCV Rack which I vibe coded. It is meant to be a companion to the Tri voice and Tri-Drums drum machine port. This README explains to you how to use the module if you are a totally blind screen reader user. Enjoy. It was fully vibe coded and I am not a software developer And I don't claim to be one.

A polyphonic waveshaping distortion for VCV Rack, designed for RackAccess and
VoiceOver: every control is a standard Rack widget with a clear spoken name, and
every knob speaks real-world effective values, including CV modulation.

## Using Distortion with VoiceOver and RackAccess

Tab order follows the panel, top to bottom:

1. **Drive** — saturation amount. Spoken as percent plus the applied gain
   (for example “25.0% (gain x6.0)”); the range is ×1.0 to ×21.0. With Drive CV
   patched, the spoken value is the effective combined value while CV moves.
2. **Asymmetry** — offsets the waveshaper for even-harmonic warmth. Spoken as a
   signed percent (−100% to +100%; 0% is symmetric).
3. **Tone** — one-pole lowpass after the drive. Spoken as percent; 100% is fully
   bright (bypass), 0% is darkest.
4. **Bits** — bit-depth crush after the tone stage, 2 to 16 bits. Spoken as
   “8 bits”, or “16 bits (off)” at maximum. Bits CV adds or subtracts bits
   (1 volt = 1 bit).
5. **Mix** — dry/wet mix. Spoken as effective percent including Mix CV.
6. **Output Level** — spoken as percent and decibels.

Then the ports, in panel order: **Audio Input** (polyphonic, up to 16 channels),
**Drive CV Input**, **Mix CV Input**, **Asymmetry CV Input**, **Tone CV Input**,
**Bits CV Input**, and **Audio Output** (polyphonic; channel count follows the
audio input).

CV behaviour: each CV input can be mono (one cable drives every audio channel) or
polyphonic (per-channel values, with channel 1 used for channels beyond the CV
cable’s count). Drive, Mix, and Tone CVs sum at ±5 V = ±50% of range; Asymmetry
CV sums at ±5 V = full ±100%; Bits CV is 1 volt per bit.

The **Drive curve** is chosen from the module’s context menu (right-click the
module, or use the RackAccess context menu key): **Drive curve → Swift tanh**
(default), **Hard clip**, or **Foldback**. The current curve is shown in the menu
and persists in saved patches. At the defaults (Swift tanh, Tone 100%, Bits off,
Asymmetry 0%) the sound is the original Swift module this port is based on.

Five factory presets are included: Init, Gentle Drive, Heavy Crunch, Bitcrush,
and Foldback Scream.

## Controls reference

| Control | Range | Default | Spoken value |
|---|---|---|---|
| Drive | 0–100% | 25% | percent and gain (×1.0–×21.0), effective with CV |
| Asymmetry | −100% to +100% | 0% | signed percent, effective with CV |
| Tone | 0–100% | 100% | percent, effective with CV (100% = fully bright) |
| Bits | 2–16 bits | 16 bits (off) | integer bits, effective with CV |
| Mix | 0–100% | 100% | percent, effective with CV |
| Output Level | 0–100% | 100% | percent and dB |

## Ports

| Port | Type | Notes |
|---|---|---|
| Audio Input | polyphonic audio in | up to 16 channels, nominal ±5 V |
| Drive CV Input | CV in | ±5 V adds ±50% drive |
| Mix CV Input | CV in | ±5 V adds ±50% mix |
| Asymmetry CV Input | CV in | ±5 V sweeps the full asymmetry range |
| Tone CV Input | CV in | ±5 V adds ±50% tone |
| Bits CV Input | CV in | 1 volt = 1 bit |
| Audio Output | polyphonic audio out | channel count follows Audio Input |

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/Distortion-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

Distortion is free software under the **GNU General Public License v3.0 or later**
(see the `LICENSE` file). It is an original C++ implementation, ported from the
author’s own Swift `Distortion` module (same tanh drive character at the default
curve). No third-party code or content is included.
