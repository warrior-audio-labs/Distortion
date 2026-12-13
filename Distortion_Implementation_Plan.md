# Distortion Implementation Plan

Single-file C++ module (`src/Distortion.cpp`), scaffold copied from a recent suite
module (plugin.hpp/plugin.cpp/Makefile pattern as Supercolour). Slug `Distortion`.

## Steps

1. Scaffold: project folder `Distortion/` with `src/`, `res/`, `presets/Distortion/`,
   Makefile, plugin.json (name Distortion, brand Warrior Audio Labs, GPL-3.0-or-later,
   one module slug `Distortion`).
2. Module struct:
   - ParamId order = panel creation order: DRIVE, ASYMMETRY, TONE, BITS, MIX, OUTPUT_LEVEL.
   - InputId: AUDIO_IN (poly), DRIVE_CV, MIX_CV, ASYMMETRY_CV, TONE_CV, BITS_CV.
     OutputId: AUDIO_OUT. LightId: none.
   - Custom ParamQuantity subclasses (parseFirstFloat helper as Supercolour):
     DriveQuantity (% + gain ×, effective incl. CV), AsymmetryQuantity (signed %),
     ToneQuantity (%), BitsQuantity (int bits/(off), effective incl. CV),
     MixQuantity (%), OutputQuantity (% + dB, −inf at 0).
   - Defaults: Drive .25, Asym 0, Tone 1, Bits 16 (snap), Mix 1, Output 1.
   - Helpers: sanitize, clamp01/clampf/clampi, connected, polyCh, cvVolts(port,ch)
     with channel-0 fallback (Swift rule: ch<n ? ch : 0).
   - Effective-value functions per knob incl. CV (Drive /10, Asym /5, Tone /10,
     Bits +volts rounded, Mix /10).
3. DSP per channel (state: tone LP float[16], reset in onReset):
   x=volts/5 sanitised → drive/asym/curve (menu int curveMode 0/1/2, default 0,
   persisted "curve") → tone one-pole → bits quantise → mix with dry x →
   ×Output×5, clamp ±10. Output channels = input channels.
4. Widget: 60×128.5 mm panel (177×379 px). Rows: y44 Drive x44 / Asym x133;
   y92 Tone / Bits; y140 Mix / Output. Jacks y196 Audio In x44, Drive CV x89, Mix CV x133;
   y244 Asym CV x44, Tone CV x89, Bits CV x133; Audio Out y292 x89.
   Creation order params → inputs → output, monotonic. Screws at box corners.
   RoundBlackSnapKnob for Bits, RoundBlackKnob otherwise, PJ301MPort jacks.
5. Context menu: `Drive curve` submenu with checkmarks (Swift tanh default).
   dataToJson/dataFromJson persist curveMode (validate 0..2).
6. SVG generated from final coordinates: dark panel, "Distortion" title, short label
   above every control matching spoken names.
7. Presets (JSON params order = ParamId order): Init, Gentle Drive, Heavy Crunch,
   Bitcrush, Foldback Scream (curve=2 in data).
8. Build clean (`make RACK_DIR="$HOME/Rack-SDK"`), panel audit script (bounds/dups/
   min-distance/order), Rack Scanner source mode (expect no findings on new controls).
   Standalone DSP spot-checks: default settings reproduce Swift formula values at
   sample points (tanh path), bits quantise levels, tone bypass at 100%.
9. Package plain-named `Distortion-mac-arm64.vcvplugin` to
   `Desktop/test builds/mac/vcv rack plugins/Distortion/`, clean-install to
   `plugins-mac-arm64/Distortion`, hash-verify dylib dist==installed.
10. Completion sweeps (bug/accessibility/reliability/stability/cleanup) over the new
    module, fix all findings, update MemoryWrites (project + suite), plain-English report.
    Owner ear tests pending per Acceptance Checklist.

## Risks

- RackAccess tab order follows panel position; creation order must stay monotonic.
- Custom quantities must never throw on empty/garbage text input (parse guard).
- Foldback `asin(sin())` domain safety: clamp sin argument result to [−1,1] before asin.
