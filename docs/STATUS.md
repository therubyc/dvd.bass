# Prototype 0.1
Core automated test passed locally at 44.1/48/96 kHz in all circuit modes with high resonance, drive and modulation; checks finite bounded output, signal energy, release, arp octave traversal and panic. No hardware listening or calibrated alias rejection measurement yet. Windows and DAW host validation pending.
## Next
Measure aliasing with spectral sweeps, improve oversampling decimator and filter tuning, test transport changes and DAW automation, subjective listening and performance ergonomics. Evaluate delay-free ladder research; no hardware comparison in this phase.

Local Apple Silicon Release build: Standalone, AU and VST3 all compiled and linked with JUCE 8.0.6 (existing local source). A single folded saw harmonic is reduced by the PolyBLEP test relative to a naive saw; this is not a full spectral or nonlinear aliasing test. Audio-device and DAW loading/listening have not been verified.

CI run #1: Windows MSVC rejected unsigned initialization of the negative note sentinel (C2397); macOS was cancelled by matrix fail-fast. Fix separates the unsigned note-order counter from the signed MIDI note and adds a last-note regression test; matrix jobs now finish independently.

## Circuit Engine 0.2 — 2026-12-01
Implemented implicit nonlinear zero-delay feedback, VCO curvature and independent pitch drift, biased mixer, nonlinear VCA, capacitor-style attack and 95-tap oversampling decimator. Raw Circuit is the startup preset. Local Windows GCC core tests pass at 44.1/48/96 kHz across modes, plus filter selectivity, resonant boost, rejection of a 30 kHz internal tone (>50 dB relative to 1 kHz energy), stable DCO phase, PolyBLEP, note priority, release, arp and panic. No calibrated hardware or listening comparison yet. Full JUCE/plugin build and CPU profiling pending; GitHub CI should build Windows and macOS.

## Circuit contrast 0.2.1
Added individual smoothed VCO gains, explicit choice-index reads, differentiated PURE/IRON/FAULT profiles, Electro Wire factory patch. Windows GCC core tests pass including normalized waveform/circuit difference, oscillator gain mute and held-note waveform switching. Full host/plugin UI testing pending.

## 0.3 sprint
Core tests pass locally (GCC): fractional hard sync, audible change with sync enabled, FM stability, legato glide, seeded repeat and host-aligned repetition, all prior regressions. New presets Sync Stab, Glide Circuit, Clockwork, FM Grit. Functional panel prototype with grouped controls, large scope and XY. Full JUCE build and listening pending; modulation matrix, step lane editing, gesture recording and detailed procedural interference visual remain roadmap items.
