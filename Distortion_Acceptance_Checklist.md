# Distortion Acceptance Checklist (owner ear tests, VoiceOver + Rack)

Restart Rack after install. All tests with the module fresh from the browser unless noted.

## Default character (must match Swift module)

- [ ] Init preset / defaults: a drum hit or steady tone at Mix 100% sounds like the
      Swift Distortion at Drive 25% — gentle saturation, no level jump.
- [ ] Drive at 0% with Mix 100% passes the signal essentially unchanged (tanh at gain 1).
- [ ] Mix 0% is exact dry passthrough at any Drive setting.
- [ ] Output Level 0% is silent; 100% matches Swift output level.

## New enhancements

- [ ] Drive curve Hard clip: harder, more aggressive clipping than tanh at equal Drive.
- [ ] Drive curve Foldback: metallic folded harmonics, louder/harsher at high Drive.
- [ ] Asymmetry +: warmer, fatter low end; −: thinner/brighter; 0 returns to symmetric.
- [ ] Tone at 0%: noticeably dark/muffled; sweeping up brightens; 100% is fully bright.
- [ ] Bits 16 silent-change (off); 8 bits audible grit; 4 bits coarse crunch;
      2 bits square-ish steps. Bits CV sweeps the crunch live.
- [ ] Curve choice persists after saving/reloading the patch.

## CV behaviour (effective values must be spoken as CV moves)

- [ ] Drive CV (±5 V) sweeps saturation; the Drive knob speaks the effective % and gain.
- [ ] Mix CV sweeps dry/wet; Asymmetry/Tone CVs sweep their effects audibly.
- [ ] Polyphonic audio in (e.g. 4ch) processes each channel independently;
      a mono CV cable affects all channels.

## Spoken values

- [ ] Drive speaks percent and gain (×1.0 to ×21.0). Output speaks % and dB.
- [ ] Bits speaks integer bits, "16 bits (off)" at maximum.
- [ ] Tab order follows the panel rows; every control has a clear specific name.
