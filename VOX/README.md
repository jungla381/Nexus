# NEXUS STUDIO / VOX — developmental build 0.1.0

Original C++17/JUCE 8 vocal mixing plugin. This version is a testable early implementation, not a fully validated commercial release.

## Build
CMake 3.22+ and a C++17 toolchain. Configure with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, build with `cmake --build build --config Release`, test with `ctest --test-dir build -C Release --output-on-failure`. JUCE is fetched at tag 8.0.6. For universal macOS add `-DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"`. Standalone DSP-only tests can be built with `-DVOX_DSP_ONLY=ON`. Target outputs appear in `build/VOX_artefacts/Release`. The included GitHub Actions workflow builds macOS and Windows separately and packages the binaries if compilation succeeds.

JUCE is dual-licensed (AGPLv3/commercial terms); evaluate the license or obtain a suitable JUCE commercial license before closed-source commercial distribution. Neither this repository nor the signed development bundles are notarized.

## Installation
macOS: quit the DAW, extract the package, copy VOX.vst3 to ~/Library/Audio/Plug-Ins/VST3 or VOX.component to ~/Library/Audio/Plug-Ins/Components. If folders do not exist, create them. Ad hoc signing is not Apple notarization; Gatekeeper may block the downloaded package. Do not disable security globally. Windows: copy the complete VOX.vst3 bundle to C:\Program Files\Common Files\VST3. Open the DAW and scan your plugin folders; in FL Studio use Options > Manage plugins > Find installed plugins. No DAW compatibility is claimed until tested.

## User guide
- Choose one of 40 starter presets. These are original parameter configurations; the two names containing "Tune" and "Correction" are processing-effect templates, not pitch correction.
- Press AUTO MIX while playing an isolated vocal. It accumulates roughly ten seconds of active samples, waiting through quiet passages. It measures RMS, sample peak, crest factor, approximated frame range, background floor and broad frequency bands. The selected style is recalculated using these statistics; automated parameter values appear in their own controls. It does not identify a song key, perform AI/ML inference, or estimate pitch. Click CANCEL during collection to stop; allow the editor to stay open to apply the result.
- Each module has a tab, parameter knobs, and Lock checkboxes. Locks prevent AUTO MIX overwriting that individual parameter (but do not stop manual changes or loading another preset).
- GENERAL: input/output, wet mix, short-term RMS gain compensation and original bypass. The limiter, if active, also limits final output sample peaks. Gain matching is approximate, not LUFS normalization.
- CLEAN: downward noise-floor expander/reduction, gate with attack, hold, release and range. This is not a spectral denoiser.
- CORRECTIVE EQ: high-pass and three fully adjustable peaking filters. TONAL EQ: low shelf, presence peak, high shelf. All filters use minimum-phase RBJ-style biquads.
- DE-ESSER: high-band envelope controls attenuation, with gain reduction indication.
- COMPRESSOR: stereo-linked detector, sidechain high-pass, soft knee, attack/release, threshold/ratio and dry mix, input/output/makeup. Mode 0 clean, 1 FET-inspired faster attack, 2 optical-inspired slower attack/release. These are original time-constant variants, not hardware models.
- SATURATION: 0 soft tanh, 1 asymmetric, 2 rational soft clipping, 3 hard clipping, 4 atan; drive, tone, blend, output.
- PARALLEL: linked compressed branch with fixed timing and preset-controlled blend, threshold, ratio.
- EXCITER: frequency-selective nonlinear harmonics.
- DOUBLER: stereo decorrelation from unequal delay taps; added sides cancel in mono. No operation on mono tracks.
- REVERB: four parallel feedback comb filters per channel with decay/size/damping/mix. Simple ambience, not a plate or high-end room simulator.
- DELAY: filtered feedback delay, stereo cross-feedback option.
- LIMITER: sample-peak limiter, not true-peak or lookahead. Final saturation of transients is possible; lower input gain when excessive.
- A/B swaps current controls and the stored alternate slot. Host-project recall stores parameters, selected preset, parameter locks and the alternate slot. Undo/redo use JUCE's parameter-state undo manager.

## Verified locally
- Standalone optimized C++17 DSP tests (see tests/DspTests.cpp) passed: mono/stereo and 44.1/48/96/192 kHz, finite output, exact original bypass, compressor transfer calculations, limiter ceiling, active-signal analysis and silent waiting, synthetic sine RMS estimate, preset range validation.
- Processor and editor syntax checked against official JUCE 8.0.6 headers.
- Full JUCE linking, platform builds, loading in FL Studio, pluginval, real vocal subjective tests, GUI render/reopening and extensive performance tests are pending until corresponding build/test tools run.

## Scope not implemented in 0.1
Pitch tracking/correction, musical key/scale, formants/transposition, fully flexible eight-band dynamic EQ/FFT and adding/deleting bands, basic macro panel, de-esser audition, compressor auto release/true lookahead/external sidechain, anti-aliasing oversampling, doubler detune, detailed reverb/delay filters/ducking/BPM sync, true-peak limiting, spectral denoising and full pitch/spectral AI analysis. Control/preset smoothing beyond module bypass fades remains limited; abrupt parameter automation can create artifacts. Ad hoc code signing should not be confused with Apple notarization. No fake controls are included for unimplemented DSP.
