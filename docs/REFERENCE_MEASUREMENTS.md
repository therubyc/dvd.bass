# Hardware reference measurements — 2026-12-01

## Sources
- Behringer Model D: Mr. Card's free [Model D sample pack](https://mrcardsynths.com/product/behringer-model-d-sample-pack/), archive `behringer-model-d-samples.zip`, 175 waveform WAVs and 29 noise WAVs. Stereo 44.1 kHz 32-bit float; waveform examples are 1.486 s. The author states no EQ, compression or external effects. Do not redistribute original samples.
- Moog Prodigy: [3bagbrew's Freesound pack](https://freesound.org/people/3bagbrew/packs/6148/), archive `6148__3bagbrew__moog-prodigy-sounds.zip`, 16 CC0 MP3 recordings of filter modulation. Not suitable for controlled isolated oscillator fitting; use for qualitative modulation references only.
- Private local source archives: E:\E-Downloads\2026-12. Neither audio archive is included in this repository.

## First measurement
16384-sample Hann-window FFT centered within each clip, first channel for Model D, fundamental estimated by interpolating log magnitude at an isolated spectral peak, harmonic magnitudes measured as local maxima within two bins of the predicted multiple; normalized to fundamental. Approximate, not metrological. Patch parameters on hardware are unknown; waveform identification is spectral inference.

Waveform 16.wav is a plausible saw reference (near 65.21 Hz; its octave neighbors 15–21 show the same harmonic pattern). The current 0.2 engine was rendered at MIDI note 36, 44.1 kHz, saw alone, cutoff 16000, resonance and filter contour zero, sustain 1, volume .8.

| Signal | H2 dBc | H3 dBc | H4 dBc | H5 dBc |
|---|---:|---:|---:|---:|
| Model D Waveform 16 | -6.2 | -9.9 | -12.4 | -14.4 |
| DVD PURE, drive .5 | -10.0 | -12.0 | -14.8 | -17.8 |
| DVD IRON, drive .5 | -11.5 | -12.9 | -15.6 | -18.6 |
| DVD PURE, drive 2.4 | -22.5 | -10.7 | -21.5 | -18.2 |
| DVD IRON, drive 2.4 | -15.6 | -11.1 | -16.4 | -20.2 |

The selected hardware saw has near 1/n harmonic amplitudes. DVD's minimum drive is already nonlinear; at higher drive the even harmonics in this comparison are strongly suppressed rather than simply enriched. These observations do not establish which individual hardware stage causes differences. The current core's cascaded tanh stages and VCA are plausible contributors. Do not increase global distortion indiscriminately.

## Next calibration
1. Establish a low-level operating point, including mixer and VCA small-signal gain and headroom.
2. Compare isolated VCO waveforms with the 25 apparent octave groups, identifying shape families and pitch before fitting.
3. Sweep mixer level (one and two oscillators), then fit filter and VCA independently with known settings when hardware captures become available.
4. For direct Prodigy oscillator reference, obtain clean stationary raw recordings (e.g. Starsky Carr's commercial six-wave pack, or owned hardware), rather than treating MP3 modulation effects as calibrated waveforms.
