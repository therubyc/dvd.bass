# Prototype 0.1
Core automated test passed locally at 44.1/48/96 kHz in all circuit modes with high resonance, drive and modulation; checks finite bounded output, signal energy, release, arp octave traversal and panic. No hardware listening or calibrated alias rejection measurement yet. Windows and DAW host validation pending.
## Next
Measure aliasing with spectral sweeps, improve oversampling decimator and filter tuning, test transport changes and DAW automation, subjective listening and performance ergonomics. Evaluate delay-free ladder research; no hardware comparison in this phase.

Local Apple Silicon Release build: Standalone, AU and VST3 all compiled and linked with JUCE 8.0.6 (existing local source). A single folded saw harmonic is reduced by the PolyBLEP test relative to a naive saw; this is not a full spectral or nonlinear aliasing test. Audio-device and DAW loading/listening have not been verified.

CI run #1: Windows MSVC rejected unsigned initialization of the negative note sentinel (C2397); macOS was cancelled by matrix fail-fast. Fix separates the unsigned note-order counter from the signed MIDI note and adds a last-note regression test; matrix jobs now finish independently.
