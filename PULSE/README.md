# NEXUS STUDIO — PULSE 0.1.0 (development preview)
Original JUCE 8/C++17 volume shaper. Supports VST3 (Mac/Windows) and AU (Mac), host tempo/PPQ sync, MIDI note filtering, audio sidechain detection, three band modes, smoothing, 20 distinct factory curves, 16 draggable custom nodes, inversion, A/B snapshots, DAW automation/state and real input/output traces.

Build at project root: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`. On macOS add `-DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"`. JUCE is fetched from the official repository at tag 8.0.6 (review JUCE's commercial license before distributing closed-source binaries).

## Installation
After CI succeeds, extract the platform ZIP. Copy the .vst3 bundle to ~/Library/Audio/Plug-Ins/VST3 or C:\Program Files\Common Files\VST3. On macOS, optionally copy .component to ~/Library/Audio/Plug-Ins/Components. Rescan in the DAW. macOS ad-hoc signing is not Apple notarization. If the host rejects an unnotarized plugin, don't disable global macOS security; obtain a signed/notarized build.

## Use
Select SYNC (quarter note by default), choose a shape, adjust Mix and Depth. Choose MIDI to trigger from a routed MIDI note; choose AUDIO when your DAW exposes a real auxiliary sidechain input. If external bus is unavailable, choose SYNC or MIDI. LOW BAND modifies only the low crossover response, CUSTOM MULTIBAND applies separate relative depths. Click/drag the graph to switch to a custom 16-point curve, Reset returns to factory curve. Use A/B to swap snapshots (first click stores the A state). Invert flips the active envelope. Host saves curve values with plugin state.

## Validation and limitations
The standalone C++ math test covers curve ranges, interpolation, dry gain and complementary split reconstruction across four sample rates. Full JUCE/plugin build and host tests are pending until CI and manual DAW testing; no FL Studio validation claimed. Fixed 16 nodes, no add/delete or freehand point density editing; crossover is complementary first-order (not steep Linkwitz-Riley); time divisions assume 4/4. MIDI gate/trigger and detector need host integration tests. No separate curve-file library, undo/redo, measured latency or CPU benchmarks; parameter ramping on gain only. UI visual check requires host.

C++ syntax verification of Plugin.cpp against the actual JUCE 8.0.6 headers also passed with GCC; this is not a linked native build.
