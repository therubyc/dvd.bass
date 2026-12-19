# DVD / BASS — Circuit Lab 001
A monophonic virtual-analog research instrument. Two oscillators, phase-stable DCO pulse with PWM, biased nonlinear mixer, implicit zero-delay nonlinear four-pole ladder, envelopes, arpeggiator, tempo sample-and-hold, joystick, ribbon and punch pad. Fourteen factory starting points. **Raw Circuit** is the startup patch and uses the new analog-inspired core. The first five presets retain their IDs but sound different under the new engine.

## Quickstart
Clone this repository and install Git, CMake 3.22+ and a C++ compiler. JUCE 8.0.6 is fetched by CMake on first configure. Review JUCE licensing before distribution.
- Mac Apple Silicon: install Xcode command line tools (`xcode-select --install`). Run `cmake --preset mac` then `cmake --build --preset mac -j 4` and `ctest --preset mac --output-on-failure`.
- Windows x64: install Visual Studio 2022 with Desktop development with C++ and Windows SDK. From a developer terminal run `cmake --preset windows`, `cmake --build --preset windows --parallel 4`, `ctest --preset windows --output-on-failure`.
- DSP only, no JUCE download: `cmake --preset core && cmake --build --preset core && ctest --preset core --output-on-failure`.

Find the Standalone executable and VST3 (plus AU on macOS) under `build/<preset>/DVDBass_artefacts/Release/`. Open the standalone, choose an audio device if needed, click its keyboard or use MIDI. In a DAW install the appropriate bundle in the usual system or user plug-in folder and rescan. See the [macOS installation guide](docs/MACOS_INSTALL.md) for installing and verifying local builds.

VCO 1 GAIN and VCO 2 GAIN independently control pre-mixer levels; VCO BLEND retains the original crossfade. PURE has more headroom, IRON retains the original analog sound, FAULT adds asymmetric overload and sag. Electro Wire is a clocked oldschool electro starting preset; Electro Square is a reference-fitted single DCO pulse with clocked cutoff S&H and manual MIDI articulation.

Set oscillator 1 to DCO for stable pitch; PWM or joystick X changes width. Joystick Y opens the filter; ribbon bends by an octave; hold PUNCH for extra mixer drive. ARP UP walks held pitches and octaves; swing alternates step length; gate controls note length. FREE follows BPM, LOCK aligns S&H with host PPQ while playing, NOTE refreshes on note events. Standalone falls back to 120 BPM. Preset Riot Bass is a general aggressive rave bass, not a reconstruction of another instrument.
See [DSP notes](docs/DSP.md) and [status / roadmap](docs/STATUS.md).

0.3 adds VCO octave/tune, directional hard sync and exponential FM, legato/always glide, independent S&H clock, slew and seeded repeats. The Signal Field shows the live output, cutoff and S&H. New presets: Sync Stab, Glide Circuit, Clockwork, FM Grit. Existing preset IDs remain unchanged.

0.4 brings the Round 6 front panel: a pixel-drawn device with one compartment per module (OSC, MIX, CIRCUIT, LADDER, VCA, MOD, ENV, PLAY). Each compartment has its own glass window to edit in (drag the coloured handles) and its hardware controls underneath; double-click resets. The panel runs in the system web view (WebView2 on Windows, WebKit on macOS) and is resizable at 4:3; 1280x960 is pixel-exact. **EXTRA** opens the full 0.3 panel with effects, gesture loop and every parameter; **< PANEL** returns. New sound parameters: sub oscillator (`sub`, `subOct` -1/-2), white noise (`noise`), filter key tracking (`keyTrack`), VCA mode ENV/GATE (`vcaMode`) and PITCH as a fourth mod target. Existing parameter IDs are unchanged. Fonts: Inter and JetBrains Mono (SIL OFL 1.1, licences in `ui/fonts/`).

See [Performance FX](docs/PERFORMANCE_FX.md) for the playable surfaces, Note Echo and DSP references.
