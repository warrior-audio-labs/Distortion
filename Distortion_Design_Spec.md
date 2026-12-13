# Distortion Design Spec (Warrior Audio Labs)

Status: designed 2026-12-13, awaiting owner go-ahead to build.
Provisional name: **Distortion** (owner choice, Swift name kept). Slug `Distortion`, no spaces.
Separate plugin/module package (owner choice). Companion port: Sample Rate Reducer.

## Source of truth

Swift module in the music software session (read-only reference, not modified):
- `/Users/studiomac/Documents/open code projects/music software modular/Sources/MusicSoftwareModularCore/Distortion.swift`
  - `DistortionDSP.process`: `tanh(x*(1+d*20))*(1/(1+d*0.5))`, clamped −1..1, drive 0..1.
  - Module: Drive (default 0.25), Mix (1.0), Output Level (1.0); Audio In, Drive CV In, Mix CV In, Audio Out.
- Processing: `AudioProcessor+Modules.swift` `processDistortion` — polyphonic per channel;
  effective drive/mix = clamp01(knob + CV/10); output clamp ±1 in the normalised domain.

The same DSP already lives inside the VCV Tri Voice Drums module (`tvdDrive` in
`TriVoiceDSP.hpp`) as an internal voice effect. This project ports the **standalone**
module; it does not exist as a standalone VCV module yet (verified 2026-12-13).

## Owner decisions (2026-12-13)

- Separate package per module, Swift names kept.
- Polyphonic audio in/out (up to 16 channels), per-channel state, per-channel CV with
  channel-0 fallback when a CV cable has fewer channels (Swift behaviour).
- Enhanced beyond Swift (owner selected all): bit-depth crush, drive curve choice,
  tone control, asymmetry. Real-unit spoken displays (effective values incl. CV).

## Signal chain (per channel, normalised domain x = volts/5, sanitised)

1. Drive: `d = clamp01(Drive% + DriveCV/10)`; gain `g = 1 + d*20`; post scale `s = 1/(1+d*0.5)`.
2. Asymmetry: `a = clamp(Asym + AsymCV/5, −1, 1)` (−1..1 knob, default 0); pre-offset `o = a*0.5`;
   shaping computed on `x+o`, offset curve value subtracted so silence stays silent.
3. Curve (context menu, persisted, default Swift tanh):
   - 0 Swift tanh: `(tanh((x+o)*g) − tanh(o*g)) * s` — at a=0 exactly the Swift formula.
   - 1 Hard clip: `(clamp((x+o)*g,−1,1) − clamp(o*g,−1,1)) * s`.
   - 2 Foldback: `(fold((x+o)*k) − fold(o*k))`, `k = g*s`, `fold(z) = (2/π)·asin(sin(z·π/2))`.
   Result clamped ±1.
4. Tone: one-pole lowpass after the curve. `t = clamp01(Tone% + ToneCV/10)`;
   coeff `c = 1` at t≥0.999 (default 1.0 = fully bright/bypass), else `c = 0.03 + 0.97·t²`.
5. Bits: `b = clamp(round(Bits + BitsCV), 2, 16)` (1 V = 1 bit). Below 16, quantise:
   `y = round(y·2^(b−1)) / 2^(b−1)`. Default 16 = off (exact bypass).
6. Mix: `m = clamp01(Mix% + MixCV/10)`; `mixed = x·(1−m) + y·m`.
7. Output: `volts = clamp(mixed · Output · 5, −10, 10)`. Output knob 0..1, default 1.

With defaults (curve tanh, tone 100%, bits 16, asym 0) the module is the Swift
module exactly, with VCV voltage scaling (÷5 in, ×5 out, the Tri Voice Drums convention).
Hot ±10 V dry signal passes at low mix; the wet path saturates in the normalised domain.

## Controls

Params (panel order = creation order, top-to-bottom):
1. `Drive` 0..1 default 0.25 — custom quantity speaks effective `%` and gain (×1.0–×21).
2. `Asymmetry` −1..1 default 0 — speaks signed %.
3. `Tone` 0..1 default 1 — speaks effective %.
4. `Bits` 2..16 default 16, snapped — speaks "N bits" / "16 bits (off)", effective with CV.
5. `Mix` 0..1 default 1 — speaks effective %.
6. `Output Level` 0..1 default 1 — speaks % and dB.

Inputs: `Audio Input` (poly), `Drive CV Input`, `Mix CV Input`, `Asymmetry CV Input`,
`Tone CV Input`, `Bits CV Input`. Output: `Audio Output` (poly, channel count follows input).

Context menu: `Drive curve` submenu (Swift tanh / Hard clip / Foldback, checkmarks,
 persisted in module JSON). No other menu items needed for v1.

## Panel

60 mm wide × 128.5 mm (177 × 379 px), SVG generated from final coordinates with a
label above every control (Supercolour pattern). Knob rows at y=44 (Drive, Asymmetry),
92 (Tone, Bits), 140 (Mix, Output); columns x=44 and x=133. Jack rows y=196
(Audio In, Drive CV, Mix CV), y=244 (Asymmetry CV, Tone CV, Bits CV), Audio Out y=292 x=89.
Minimum centre distance ≥45 px horizontally, 48 px vertically — no overlap risk.
Widget creation order strictly top-to-bottom, left-to-right in each row.

## Factory presets (params only; curve differs where noted)

- Init — Swift defaults (Drive 25%, Mix 100%, Output 100%, Tone 100%, Bits 16, Asym 0, tanh).
- Gentle Drive — Drive 12%, Tone 85%.
- Heavy Crunch — Drive 70%, Asymmetry +25%, Tone 70%.
- Bitcrush — Drive 40%, Bits 6, Mix 80%.
- Foldback Scream — Drive 85%, curve Foldback, Tone 60%.

## Accessibility / RackAccess requirements

- Standard VCV widgets/params/ports/menus only; clear specific spoken names (`... CV Input`).
- Custom ParamQuantity displays speak effective values including CV while CV moves them.
- Curve choice in a named context submenu with checkmarks — no hidden gestures.
- Contiguous groups: drive/asymmetry, tone/bits, mix/output; CV jacks grouped under params.
- Sanitise every input; clamp every effective value; no NaN/Inf can reach outputs.

## Open items for ear testing (owner)

- Curve loudness matching between tanh/hard/fold across the drive range.
- Asymmetry offset scaling (o = a·0.5) feel at high drive.
- Tone coefficient curve (0.03 + 0.97t²) darkness at low settings.
