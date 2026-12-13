# Distortion MemoryWrites

- DESIGN 2026-12-13: Standalone VCV port of the Swift Distortion module from the music
  software session (Distortion.swift + processDistortion). Verified not already ported:
  Tri Voice Drums VCV contains tvdDrive internally only; no standalone module installed.
  Owner decisions: separate package, name "Distortion" (slug Distortion), polyphonic
  audio in/out, enhanced beyond Swift (bit-depth crush, drive curve menu
  tanh/hard/foldback, tone LP, asymmetry) with real-unit effective-value speech.
  Defaults reproduce Swift exactly (Drive 25%, Mix/Output 100%, Tone 100%, Bits 16 off,
  Asym 0, tanh). Docs: Distortion_Design_Spec.md, Distortion_Implementation_Plan.md,
  Distortion_Acceptance_Checklist.md. Awaiting owner go-ahead to build.
- BUILD COMPLETE 2026-12-13 (owner go-ahead, built by subagent, centrally verified/installed): single-file src/Distortion.cpp per spec. Poly audio in/out (ch follows input, per-channel CV with ch0 fallback), Swift tanh default reproduced exactly at defaults (verified vs Swift formula numerically), Hard clip/Foldback curves + Asymmetry (o=a*0.5, offset-subtracted) + Tone one-pole (bypass at 100%) + Bits 2-16 quantise (16=off). Curve menu persisted "curve". Custom quantities speak effective values incl CV (Drive % + gain x, Output % + dB). Panel 60x128.5mm, audit clean (13 widgets, min centre 44px, monotonic), Rack Scanner source mode 0 findings. 5 presets. Packaged plain-named to test builds/vcv rack plugins/Distortion, clean-installed HASH-OK SHA-256 2d1c5561f621269270976b1227fcd0e709e37fff04a4681e602d5b77b5461949. RESTART RACK. Owner ear tests pending per checklist (curve loudness match, asymmetry feel, tone darkness).
