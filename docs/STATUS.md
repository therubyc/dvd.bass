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

## 0.4 Round 6 panel — 2026-12-18
Web front panel (ui/index.html, served from BinaryData through the JUCE resource provider) with the Round 6 compartment layout; the 0.3 JUCE panel stays reachable as EXTRA. DSP additions: sub oscillator -1/-2, noise, filter key tracking, VCA GATE mode, PITCH mod target. Core tests pass locally (GCC) including new sub/noise energy, VCA gate, key tracking and pitch-target checks. Linux GCC build of the Standalone and VST3 binary compiled with webkit2gtk; the Standalone panel loaded under Xvfb and received parameters and preset name from the processor. (The Linux VST3 moduleinfo helper fails on dlopen; Linux is not a shipped target.) Page bridge tested in Chromium with a mocked JUCE backend (drag gestures, choice switches, punch, preset, EXTRA). macOS and Windows builds come from CI; DAW loading, automation and listening still to be checked by hand.
